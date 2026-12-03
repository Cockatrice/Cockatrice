/**
 * @file local_client_lifetime_test.cpp
 * @brief Tests that a LocalClient survives the death of the LocalServer it talks to.
 * @ingroup Tests
 */

#include "support/category_warning_capture.h"

#include <QCoreApplication>
#include <QDebug>
#include <QString>
#include <gtest/gtest.h>
#include <libcockatrice/network/client/local/local_client.h>
#include <libcockatrice/network/server/local/local_server.h>
#include <libcockatrice/network/server/local/local_server_interface.h>
#include <libcockatrice/protocol/pb/commands.pb.h>
#include <libcockatrice/rng/rng_abstract.h>
#include <memory>

// The server library refers to this global; the real applications define it in main.cpp.
RNG_Abstract *rng = nullptr;

namespace
{

// GTest's main() creates no QCoreApplication, which QObject::deleteLater() needs.
const QCoreApplication &application()
{
    static int argc = 1;
    static char executable[] = "local_client_lifetime_test";
    static char *argv[] = {executable, nullptr};
    static const QCoreApplication app(argc, argv);
    return app;
}

class LocalClientLifetimeTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        (void)application();

        server = std::make_unique<LocalServer>();
        LocalServerInterface *lsi = server->newConnection();
        ASSERT_NE(lsi, nullptr);
        // Building the client logs in and joins room 0 through that interface, exactly as
        // MainWindow::startLocalGame() does.
        client = std::make_unique<LocalClient>(lsi, QStringLiteral("lifetime-test-player"),
                                               QStringLiteral("lifetime-test-client-id"));
    }

    void TearDown() override
    {
        // Either case may already have deleted one of these.
        client.reset();
        server.reset();
    }

    std::unique_ptr<LocalServer> server;
    std::unique_ptr<LocalClient> client;
};

TEST_F(LocalClientLifetimeTest, SendAfterServerDeletedIsDropped)
{
    server.reset(); // also destroys the LocalServerInterface the client was built on

    CategoryWarningCapture capture("local_client");
    // A default container stands in for a command still queued when the local game ended.
    client->sendCommandContainer(CommandContainer());

    ASSERT_EQ(capture.warnings().size(), 1);
    EXPECT_TRUE(capture.warnings().first().contains(QStringLiteral("dropping command")))
        << capture.warnings().first().toStdString();

    // The surviving client is intact: reading its state must not touch the deleted interface.
    EXPECT_EQ(client->getUserName(), QStringLiteral("lifetime-test-player"));
}

TEST_F(LocalClientLifetimeTest, DestroyingClientAfterServerIsSafe)
{
    server.reset();

    CategoryWarningCapture capture("local_client");
    client.reset(); // must neither crash nor touch the destroyed interface

    // The destructor itself must have been silent.
    EXPECT_TRUE(capture.warnings().isEmpty());

    // A working capture proves the emptiness above is real rather than a broken handler.
    qCWarning(LocalClientLog) << "local_client_lifetime_test capture self-check";
    EXPECT_EQ(capture.warnings().size(), 1);
}

} // namespace
