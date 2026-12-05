/** @file client_login_status_test.cpp
 *  @brief The login response state machine must keep the session a forced password change needs.
 *  @ingroup Tests
 */

#include "abstract_client.h"
#include "libcockatrice/interfaces/interface_network_settings_provider.h"
#include "libcockatrice/protocol/pb/commands.pb.h"
#include "libcockatrice/protocol/pb/response.pb.h"
#include "libcockatrice/protocol/pb/response_login.pb.h"
#include "libcockatrice/protocol/pending_command.h"
#include "remote_client.h"
#include "support/category_warning_capture.h"

#include <QCoreApplication>
#include <QMetaObject>
#include <QString>
#include <QThread>
#include <gtest/gtest.h>
#include <libcockatrice/rng/rng_abstract.h>

// Referenced by other translation units in the server_remote library.
RNG_Abstract *rng = nullptr;

namespace
{

class StubNetworkSettingsProvider : public INetworkSettingsProvider
{
public:
    int timeOut = 1000;
    int keepAlive = 60;
    int livenessTimeout = 60;
    int commandTimeout = 30;

    QString getClientID() override
    {
        return {};
    }
    [[nodiscard]] int getTimeOut() const override
    {
        return timeOut;
    }
    [[nodiscard]] int getKeepAlive() const override
    {
        return keepAlive;
    }
    [[nodiscard]] int getLivenessTimeout() const override
    {
        return livenessTimeout;
    }
    [[nodiscard]] int getCommandTimeout() const override
    {
        return commandTimeout;
    }
    [[nodiscard]] bool getNotifyAboutUpdates() const override
    {
        return false;
    }
    void setKnownMissingFeatures(const QString &) override
    {
    }
    QString getKnownMissingFeatures() override
    {
        return {};
    }
};

/**
 * @brief The loading wait is derived, not stored: the provider supplies the ping cadence
 * and tick count, and the interface owns the formula every caller used to inline.
 */
TEST(NetworkSettingsProviderTest, LoadingTimeoutFollowsTimeOutAndKeepAlive)
{
    StubNetworkSettingsProvider provider;
    provider.timeOut = 5;
    provider.keepAlive = 3;
    EXPECT_EQ(provider.getLoadingTimeoutMs(), 18'000);

    provider.timeOut = 1;
    provider.keepAlive = 2;
    EXPECT_EQ(provider.getLoadingTimeoutMs(), 4'000);
}

/**
 * @brief Feeds a login response to RemoteClient without a socket.
 *
 * `loginResponse` is the slot the socket thread runs for the login command's answer, so
 * invoking it directly exercises the status transition that decides whether `readData()`
 * tears the connection down right after it. A real client reaches it from `LoggingIn`,
 * and `setStatus()` asserts the transition table, so the fixture walks that edge first.
 */
class TestableRemoteClient : public RemoteClient
{
public:
    using RemoteClient::RemoteClient;

    void enterLoggingIn()
    {
        setStatus(StatusConnecting);
        setStatus(StatusLoggingIn);
    }
};

class ClientLoginStatusTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        client = new TestableRemoteClient(nullptr, &provider);
        client->enterLoggingIn();
    }

    void TearDown() override
    {
        delete client;
        client = nullptr;
    }

    void deliverLoginResponse(Response::ResponseCode code)
    {
        Response response;
        response.set_response_code(code);
        response.MutableExtension(Response_Login::ext);
        ASSERT_TRUE(
            QMetaObject::invokeMethod(client, "loginResponse", Qt::DirectConnection, Q_ARG(Response, response)));
    }

    StubNetworkSettingsProvider provider;
    TestableRemoteClient *client = nullptr;
};

/**
 * @brief A required password change is not a failed login.
 *
 * The server keeps the session open and accepts only ping and Command_AccountPassword until
 * the password is replaced. StatusDisconnecting would make readData() close the socket right
 * after this slot returns - before the dialog that collects the new password (queued to the
 * UI thread) can send anything - and the pending command would never be answered because the
 * ping timer that times it out dies with the connection. StatusLoggedIn would start the
 * normal post-login flow for a session that cannot serve it.
 */
TEST_F(ClientLoginStatusTest, PasswordChangeRequiredKeepsTheSessionOpen)
{
    deliverLoginResponse(Response::RespPasswordChangeRequired);

    EXPECT_EQ(client->getStatus(), StatusPasswordChangeRequired);
    EXPECT_NE(client->getStatus(), StatusDisconnecting);
    EXPECT_NE(client->getStatus(), StatusLoggedIn);
}

/** @brief Every other login error still ends the connection, as it did before. */
TEST_F(ClientLoginStatusTest, OtherLoginErrorsDisconnect)
{
    deliverLoginResponse(Response::RespWrongPassword);

    EXPECT_EQ(client->getStatus(), StatusDisconnecting);
}

/**
 * @brief A client with no socket still runs the liveness decision.
 *
 * livenessTimeout == 0 puts the first ping tick past the limit, which is the same branch a real
 * connection takes after missing data for the configured number of seconds. The connection must
 * end and the diagnostic warning must name the liveness cause and its seconds, so support can
 * tell a timeout from a socket error in the log.
 */
class ClientPingTimeoutTest : public ::testing::Test
{
protected:
    void TearDown() override
    {
        delete client;
        client = nullptr;
    }

    StubNetworkSettingsProvider provider;
    RemoteClient *client = nullptr;
};

TEST_F(ClientPingTimeoutTest, LivenessTimeoutDisconnectsAndLogsTheReason)
{
    provider.livenessTimeout = 0;
    provider.keepAlive = 1;
    client = new RemoteClient(nullptr, &provider);
    bool timedOut = false;
    QObject::connect(client, &RemoteClient::serverTimeout, client, [&timedOut] { timedOut = true; });

    CategoryWarningCapture capture("remote_client");
    ASSERT_TRUE(QMetaObject::invokeMethod(client, "ping", Qt::DirectConnection));

    EXPECT_TRUE(timedOut);
    EXPECT_EQ(client->getStatus(), StatusDisconnected);
    ASSERT_EQ(capture.warnings().size(), 1);
    const QString warning = capture.warnings().first();
    EXPECT_TRUE(warning.contains(QStringLiteral("Liveness timeout"))) << warning.toStdString();
    // Liveness and the per-command limit are separate settings; the report must not
    // attribute this to the command timeout, nor count in keepalive ticks.
    EXPECT_FALSE(warning.contains(QStringLiteral("Command timed out"))) << warning.toStdString();
    EXPECT_FALSE(warning.contains(QStringLiteral("ticks"))) << warning.toStdString();
}

/**
 * @brief A command past the command timeout is dropped without ending the connection.
 *
 * The liveness clock is fresh (no transport was ever up, so the client reports zero idle
 * seconds), so only the per-command limit can fire here. The command must be answered with
 * RespNotConnected and removed, exactly as a stalled command on a still-healthy connection is.
 */
TEST_F(ClientPingTimeoutTest, StalledCommandIsDroppedWithoutDisconnecting)
{
    provider.livenessTimeout = 60;
    provider.commandTimeout = 0;
    client = new RemoteClient(nullptr, &provider);

    bool timedOut = false;
    QObject::connect(client, &RemoteClient::serverTimeout, client, [&timedOut] { timedOut = true; });

    bool finished = false;
    auto *pend = new PendingCommand(CommandContainer());
    QObject::connect(pend, &PendingCommand::finished, pend, [&finished] { finished = true; });
    client->sendCommand(pend);
    // commandTimeout is 0 s, so any measurable elapsed time puts the command past the limit.
    QThread::msleep(20);

    CategoryWarningCapture capture("remote_client");
    ASSERT_TRUE(QMetaObject::invokeMethod(client, "ping", Qt::DirectConnection));

    EXPECT_TRUE(finished);
    EXPECT_FALSE(timedOut);
    ASSERT_EQ(capture.warnings().size(), 1);
    const QString warning = capture.warnings().first();
    EXPECT_TRUE(warning.contains(QStringLiteral("Command timed out"))) << warning.toStdString();
    EXPECT_TRUE(warning.contains(QStringLiteral("command timeout"))) << warning.toStdString();
    EXPECT_FALSE(warning.contains(QStringLiteral("ticks"))) << warning.toStdString();

    QCoreApplication::processEvents(); // runs the deleteLater() of the dropped command
}

} // namespace

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
