/** @file client_login_status_test.cpp
 *  @brief The login response state machine must keep the session a forced password change needs.
 *  @ingroup Tests
 */

#include "abstract_client.h"
#include "libcockatrice/interfaces/interface_network_settings_provider.h"
#include "libcockatrice/protocol/pb/response.pb.h"
#include "libcockatrice/protocol/pb/response_login.pb.h"
#include "remote_client.h"
#include "support/category_warning_capture.h"

#include <QCoreApplication>
#include <QMetaObject>
#include <QString>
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
 * @brief Feeds a login response to RemoteClient without a socket.
 *
 * `loginResponse` is the slot the socket thread runs for the login command's answer, so
 * invoking it directly exercises the status transition that decides whether `readData()`
 * tears the connection down right after it.
 */
class ClientLoginStatusTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        client = new RemoteClient(nullptr, &provider);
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
    RemoteClient *client = nullptr;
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
 * maxTimeout == 0 puts the first ping tick past the limit, which is the same branch a real
 * connection takes after the configured number of missed keepalives. The connection must end
 * and the diagnostic warning must name the cause, so support can tell a timeout from a
 * socket error in the log.
 */
class ClientPingTimeoutTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        provider.timeOut = 0;
        provider.keepAlive = 1;
        client = new RemoteClient(nullptr, &provider);
    }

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
    bool timedOut = false;
    QObject::connect(client, &RemoteClient::serverTimeout, client, [&timedOut] { timedOut = true; });

    CategoryWarningCapture capture("remote_client");
    ASSERT_TRUE(QMetaObject::invokeMethod(client, "ping", Qt::DirectConnection));

    EXPECT_TRUE(timedOut);
    EXPECT_EQ(client->getStatus(), StatusDisconnected);
    ASSERT_EQ(capture.warnings().size(), 1);
    EXPECT_TRUE(capture.warnings().first().contains(QStringLiteral("Liveness timeout")))
        << capture.warnings().first().toStdString();
}

} // namespace

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
