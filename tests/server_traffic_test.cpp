/** @file server_traffic_test.cpp
 *  @brief Checks the traffic counters the periodic status update records.
 *  @ingroup Tests
 */

#include "libcockatrice/server/dev/servatrice_in_memory_database_interface.h"
#include "main.h"
#include "servatrice.h"
#include "server_logger.h"
#include "settingscache.h"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QString>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <gtest/gtest.h>

namespace
{

constexpr int kTimeoutMs = 5000;

/** @brief Sums the traffic of every uptime row the server records. */
class UptimeRecordingDatabase : public Servatrice_InMemoryDatabaseInterface
{
public:
    using Servatrice_InMemoryDatabaseInterface::Servatrice_InMemoryDatabaseInterface;

    void recordUptime(const UptimeRecord &record) override
    {
        txBytes += record.txBytes;
        rxBytes += record.rxBytes;
    }

    quint64 txBytes = 0;
    quint64 rxBytes = 0;
};

class TestServatrice : public Servatrice
{
public:
    UptimeRecordingDatabase *database = nullptr;

protected:
    Server_DatabaseInterface *createMainDatabaseInterface() override
    {
        database = new UptimeRecordingDatabase(this);
        return database;
    }
};

TEST(ServerTrafficTest, StatusUpdateRecordsSentAndReceivedBytes)
{
    QTemporaryDir tempDir;
    ASSERT_TRUE(tempDir.isValid());
    SettingsCache settings(tempDir.filePath(QStringLiteral("servatrice.ini")));
    settings.setValue("server/host", "127.0.0.1");
    settings.setValue("server/port", 0);
    settings.setValue("server/number_pools", 1);
    settings.setValue("server/websocket_number_pools", 0);
    settings.setValue("server/statusupdate", 50);
    settings.setValue("database/type", "none");
    settings.setValue("authentication/method", "none");
    settingsCache = &settings;
    ServerLogger serverLogger(false, false, QString());
    logger = &serverLogger;

    TestServatrice server;
    ASSERT_TRUE(server.initServer());

    QTcpSocket socket;
    socket.connectToHost(QStringLiteral("127.0.0.1"), static_cast<quint16>(server.getGameServerPort()));
    // An empty command container starts the handshake, which the server answers with its identification.
    socket.write(QByteArray(4, '\0'));

    QElapsedTimer elapsed;
    elapsed.start();
    while ((server.database->txBytes == 0 || server.database->rxBytes == 0) && elapsed.elapsed() < kTimeoutMs) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
    }

    EXPECT_GT(server.database->txBytes, 0u);
    EXPECT_GT(server.database->rxBytes, 0u);
}

} // namespace

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
