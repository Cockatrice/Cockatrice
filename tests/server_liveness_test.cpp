/** @file server_liveness_test.cpp
 *  @brief Tests for the server's monotonic session liveness decisions.
 *  @ingroup Tests
 */

#include "server.h"
#include "server_protocolhandler.h"

#include <QCoreApplication>
#include <QEvent>
#include <QMetaObject>
#include <QString>
#include <gtest/gtest.h>
#include <libcockatrice/protocol/get_pb_extension.h>
#include <libcockatrice/protocol/pb/commands.pb.h>
#include <libcockatrice/protocol/pb/server_message.pb.h>
#include <libcockatrice/protocol/pb/session_commands.pb.h>
#include <libcockatrice/protocol/pb/session_event.pb.h>
#include <libcockatrice/rng/rng_abstract.h>
#include <libcockatrice/utility/monotonic_clock.h>
#include <memory>

RNG_Abstract *rng = nullptr; // referenced by the server_remote library

namespace
{

/** @brief Monotonic clock the test advances by hand, so no case has to sleep. */
class FakeClock : public MonotonicClock
{
public:
    qint64 elapsedMs() const override
    {
        return nowMs;
    }

    void advanceSeconds(qint64 seconds)
    {
        nowMs += seconds * 1000;
    }

    void advanceMs(qint64 ms)
    {
        nowMs += ms;
    }

private:
    qint64 nowMs = 0;
};

class FakeServer : public Server
{
public:
    int getMaxPlayerInactivityTime() const override
    {
        return maxPlayerInactivitySeconds;
    }

    int getIdleClientTimeout() const override
    {
        return idleClientTimeoutSeconds;
    }

    int getClientKeepAlive() const override
    {
        return clientKeepAliveSeconds;
    }

    int maxPlayerInactivitySeconds = 60;
    int idleClientTimeoutSeconds = 0;
    int clientKeepAliveSeconds = 1;
};

class TestHandler : public Server_ProtocolHandler
{
public:
    TestHandler(Server *_server, MonotonicClock *_clock) : Server_ProtocolHandler(_server, nullptr, nullptr, _clock)
    {
    }

    QString getAddress() const override
    {
        return {};
    }

    QString getConnectionType() const override
    {
        return {};
    }

    int idleWarnings = 0;

protected:
    void transmitProtocolItem(const ServerMessage &item) override
    {
        if (item.message_type() == ServerMessage::SESSION_EVENT &&
            getPbExtension(item.session_event()) == SessionEvent::NOTIFY_USER) {
            ++idleWarnings;
        }
    }
};

class ServerLivenessTest : public ::testing::Test
{
protected:
    // GTest's main() creates no QCoreApplication, which prepareDestroy()'s
    // deleteLater() and the deferred-delete flush below need.
    static const QCoreApplication &application()
    {
        static int argc = 1;
        static char executable[] = "server_liveness_test";
        static char *argv[] = {executable, nullptr};
        static const QCoreApplication app(argc, argv);
        return app;
    }

    void SetUp() override
    {
        (void)application();

        server = std::make_unique<FakeServer>();
        clock = std::make_unique<FakeClock>();
        handler = new TestHandler(server.get(), clock.get());
        server->addClient(handler);
    }

    void TearDown() override
    {
        if (!handler) {
            return;
        }
        if (handler->isDeleted()) {
            QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        } else {
            server->removeClient(handler);
            delete handler;
        }
        handler = nullptr;
    }

    void tick()
    {
        ASSERT_TRUE(QMetaObject::invokeMethod(handler, "pingClockTimeout", Qt::DirectConnection));
    }

    void sendPing()
    {
        CommandContainer cont;
        cont.set_cmd_id(1);
        cont.add_session_command()->MutableExtension(Command_Ping::ext);
        handler->processCommandContainer(cont);
    }

    std::unique_ptr<FakeServer> server;
    std::unique_ptr<FakeClock> clock;
    TestHandler *handler = nullptr;
};

TEST_F(ServerLivenessTest, InactivityUsesSecondsNotPingTicks)
{
    server->clientKeepAliveSeconds = 5;
    server->maxPlayerInactivitySeconds = 60;

    clock->advanceSeconds(61);

    // The old tick counter would have seen one tick against a limit of 60 and kept the session.
    tick();
    EXPECT_TRUE(handler->isDeleted());
}

TEST_F(ServerLivenessTest, ContainerRefreshesTheInactivityWindow)
{
    server->maxPlayerInactivitySeconds = 60;

    clock->advanceSeconds(59);
    sendPing();

    clock->advanceSeconds(59);
    tick();
    EXPECT_FALSE(handler->isDeleted());

    clock->advanceSeconds(2);
    tick();
    EXPECT_TRUE(handler->isDeleted());
}

TEST_F(ServerLivenessTest, IdleTimeoutUsesSeconds)
{
    server->maxPlayerInactivitySeconds = 600;
    server->idleClientTimeoutSeconds = 10;

    clock->advanceSeconds(9);
    tick();
    EXPECT_FALSE(handler->isDeleted());
    EXPECT_EQ(handler->idleWarnings, 1);

    clock->advanceSeconds(3);
    tick();
    EXPECT_TRUE(handler->isDeleted());
}

TEST_F(ServerLivenessTest, LastCommandTimeReportsRealSeconds)
{
    server->clientKeepAliveSeconds = 5;

    clock->advanceMs(52500);
    EXPECT_EQ(handler->getLastCommandTime(), 52);

    sendPing();
    clock->advanceSeconds(3);
    EXPECT_EQ(handler->getLastCommandTime(), 3);
}

} // namespace
