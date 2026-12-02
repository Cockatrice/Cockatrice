/** @file server_dev_deck_sync_test.cpp
 *  @brief End-to-end deck storage, history, sync and restore against a real `servatrice-dev`.
 *  @ingroup Tests
 */

#include "abstract_client.h"
#include "libcockatrice/interfaces/interface_network_settings_provider.h"
#include "libcockatrice/protocol/pb/command_deck_download.pb.h"
#include "libcockatrice/protocol/pb/command_deck_history_list.pb.h"
#include "libcockatrice/protocol/pb/command_deck_list.pb.h"
#include "libcockatrice/protocol/pb/command_deck_sync_check.pb.h"
#include "libcockatrice/protocol/pb/command_deck_upload.pb.h"
#include "libcockatrice/protocol/pb/response.pb.h"
#include "libcockatrice/protocol/pb/response_deck_download.pb.h"
#include "libcockatrice/protocol/pb/response_deck_history_list.pb.h"
#include "libcockatrice/protocol/pb/response_deck_list.pb.h"
#include "libcockatrice/protocol/pb/response_deck_sync_status.pb.h"
#include "libcockatrice/protocol/pb/response_deck_upload.pb.h"
#include "libcockatrice/protocol/pb/session_commands.pb.h"
#include "libcockatrice/protocol/pending_command.h"
#include "remote_client.h"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QList>
#include <QProcess>
#include <QProcessEnvironment>
#include <QString>
#include <QTemporaryDir>
#include <QThread>
#include <QVariant>
#include <functional>
#include <gtest/gtest.h>
#include <libcockatrice/deck_list/deck_list.h>
#include <libcockatrice/rng/rng_abstract.h>
#include <memory>

RNG_Abstract *rng = nullptr; // referenced by the server_remote library

namespace
{

constexpr int kStartupTimeoutMs = 15000;
constexpr int kProtocolTimeoutMs = 5000;

/** @brief The settings a real socket needs, with no client UI to read them from. */
class StubNetworkSettingsProvider : public INetworkSettingsProvider
{
public:
    QString getClientID() override
    {
        return QStringLiteral("servatrice-dev-deck-sync-test");
    }
    [[nodiscard]] int getTimeOut() const override
    {
        return 60;
    }
    [[nodiscard]] int getKeepAlive() const override
    {
        return 60;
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

bool waitFor(const std::function<bool()> &done, int timeoutMs)
{
    QElapsedTimer elapsed;
    elapsed.start();
    while (elapsed.elapsed() < timeoutMs) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
        if (done()) {
            return true;
        }
        QThread::msleep(5);
    }
    QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
    return done();
}

/** @brief The same native deck the dev server seeds, so the test can compare content. */
QString devDeckContent(const QString &name, int boltCount)
{
    return QStringLiteral(R"(<?xml version="1.0"?><cockatrice_deck version="1">)"
                          R"(<deckname>%1</deckname><comments></comments>)"
                          R"(<zone name="main"><card number="%2" name="Lightning Bolt"/></zone>)"
                          R"(</cockatrice_deck>)")
        .arg(name, QString::number(boltCount));
}

QString deckContentHash(const QString &content)
{
    DeckList deck;
    if (!deck.loadFromString_Native(content)) {
        return {};
    }
    return deck.getContentHash();
}

class ServerDevDeckSyncTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        ASSERT_TRUE(tempDir.isValid());
        portFilePath = tempDir.filePath(QStringLiteral("listening-port"));

        QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
        for (const QString &variable : {QStringLiteral("TMPDIR"), QStringLiteral("TMP"), QStringLiteral("TEMP")}) {
            environment.insert(variable, tempDir.path());
        }
        process.setProcessEnvironment(environment);
        process.setProcessChannelMode(QProcess::SeparateChannels);
        process.start(QStringLiteral(SERVATRICE_DEV_BINARY),
                      {QStringLiteral("--port"), QStringLiteral("0"), QStringLiteral("--seed"), QStringLiteral("42"),
                       QStringLiteral("--port-file"), portFilePath});
        ASSERT_TRUE(process.waitForStarted(kStartupTimeoutMs)) << process.errorString().toStdString();
        ASSERT_TRUE(readListeningPort()) << "servatrice-dev did not publish its listening port.\nstdout:\n"
                                         << stdoutText.toStdString() << "\nstderr:\n"
                                         << stderrText.toStdString();

        client = std::make_unique<RemoteClient>(nullptr, &provider);
    }

    void TearDown() override
    {
        if (client) {
            client->disconnectFromServer();
            waitFor([this] { return client->getStatus() == StatusDisconnected; }, 2000);
        }
        client.reset();

        if (process.state() != QProcess::NotRunning) {
            process.terminate();
            if (!process.waitForFinished(2000)) {
                process.kill();
                process.waitForFinished(2000);
            }
        }
    }

    bool readListeningPort()
    {
        QElapsedTimer elapsed;
        elapsed.start();
        while (elapsed.elapsed() < kStartupTimeoutMs) {
            drainProcessOutput();

            QFile portFile(portFilePath);
            if (portFile.open(QIODevice::ReadOnly)) {
                bool ok = false;
                const int port = QString::fromLatin1(portFile.readAll()).trimmed().toInt(&ok);
                if (ok && port > 0) {
                    listeningPort = port;
                    return true;
                }
            }

            if (process.state() == QProcess::NotRunning) {
                drainProcessOutput();
                return false;
            }
            QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
        }
        drainProcessOutput();
        return false;
    }

    void drainProcessOutput()
    {
        stdoutText.append(QString::fromLocal8Bit(process.readAllStandardOutput()));
        stderrText.append(QString::fromLocal8Bit(process.readAllStandardError()));
    }

    bool waitForClient(const std::function<bool()> &done, int timeoutMs)
    {
        return waitFor([&done, this] { return done() || process.state() == QProcess::NotRunning; }, timeoutMs);
    }

    bool login()
    {
        QObject::connect(client.get(), &RemoteClient::statusChanged, [this](ClientStatus status) {
            if (status == StatusLoggedIn) {
                loggedIn = true;
            }
        });
        QObject::connect(client.get(), &RemoteClient::loginError,
                         [this](Response::ResponseCode code, const QString &reason, quint32, const QList<QString> &) {
                             protocolFailure = QStringLiteral("login failed: %1 (code %2)").arg(reason).arg(code);
                         });
        QObject::connect(client.get(), &RemoteClient::socketError, [this](const QString &error) {
            protocolFailure = QStringLiteral("socket error: %1").arg(error);
        });

        client->connectToServer(QStringLiteral("127.0.0.1"), static_cast<unsigned int>(listeningPort),
                                QStringLiteral("deck-sync-guest"), QString());
        return waitForClient([this] { return loggedIn || !protocolFailure.isEmpty(); }, kProtocolTimeoutMs) && loggedIn;
    }

    Response::ResponseCode sendSessionCommand(const google::protobuf::Message &command)
    {
        return awaitResponse(AbstractClient::prepareSessionCommand(command));
    }

    Response::ResponseCode awaitResponse(PendingCommand *pending)
    {
        Response::ResponseCode code = Response::RespInvalidCommand;
        bool finished = false;
        lastResponse.Clear();
        const QMetaObject::Connection connection = QObject::connect(
            pending, &PendingCommand::finished,
            [this, &code, &finished](const Response &response, const CommandContainer &, const QVariant &) {
                lastResponse = response;
                code = response.response_code();
                finished = true;
            });
        client->sendCommand(pending);
        const bool answered = waitForClient([&finished] { return finished; }, kProtocolTimeoutMs);
        if (!answered) {
            QObject::disconnect(connection);
        }
        EXPECT_TRUE(answered) << "no response to " << pending->getCommandContainer().DebugString();
        drainProcessOutput();
        return code;
    }

    QProcess process;
    QTemporaryDir tempDir;
    QString portFilePath;
    StubNetworkSettingsProvider provider;
    std::unique_ptr<RemoteClient> client;
    Response lastResponse;
    int listeningPort = 0;
    QString stdoutText;
    QString stderrText;
    QString protocolFailure;
    bool loggedIn = false;
};

TEST_F(ServerDevDeckSyncTest, ListsSeededDeckWithTwoVersions)
{
    ASSERT_TRUE(login()) << protocolFailure.toStdString();

    EXPECT_EQ(Response::RespOk, sendSessionCommand(Command_DeckList()));
    const Response_DeckList &list = lastResponse.GetExtension(Response_DeckList::ext);
    ASSERT_EQ(1, list.root().items_size()) << "the seeded root deck is missing";
    const ServerInfo_DeckStorage_TreeItem &item = list.root().items(0);
    EXPECT_EQ(QStringLiteral("Dev Deck"), QString::fromStdString(item.name()));
    ASSERT_TRUE(item.has_file());
    const int deckId = static_cast<int>(item.id());
    ASSERT_GT(deckId, 0);
    EXPECT_FALSE(item.file().guid().empty());
    EXPECT_FALSE(item.file().hash().empty());

    Command_DeckHistoryList historyCommand;
    historyCommand.set_deck_id(deckId);
    historyCommand.set_limit(10);
    EXPECT_EQ(Response::RespOk, sendSessionCommand(historyCommand));

    const Response_DeckHistoryList &history = lastResponse.GetExtension(Response_DeckHistoryList::ext);
    ASSERT_EQ(2, history.versions_size());
    EXPECT_EQ(2, history.versions(0).version_no());
    EXPECT_EQ(1, history.versions(1).version_no());
    EXPECT_EQ(QStringLiteral("servatrice-dev"), QString::fromStdString(history.versions(0).created_by_clientid()));
    EXPECT_EQ(devDeckContent(QStringLiteral("Dev Deck"), 4), QString::fromStdString(history.versions(0).content()));
    EXPECT_EQ(devDeckContent(QStringLiteral("Dev Deck"), 2), QString::fromStdString(history.versions(1).content()));
    EXPECT_EQ(deckContentHash(devDeckContent(QStringLiteral("Dev Deck"), 4)),
              QString::fromStdString(history.versions(0).hash()));
}

TEST_F(ServerDevDeckSyncTest, SyncCheckSeesTheSeededDeck)
{
    ASSERT_TRUE(login()) << protocolFailure.toStdString();

    Command_DeckSyncCheck syncCommand;
    syncCommand.set_last_sync_time(0);
    EXPECT_EQ(Response::RespOk, sendSessionCommand(syncCommand));

    const Response_DeckSyncStatus &sync = lastResponse.GetExtension(Response_DeckSyncStatus::ext);
    ASSERT_EQ(1, sync.changed_files_size());
    EXPECT_FALSE(sync.changed_files(0).deleted());
    EXPECT_FALSE(sync.changed_files(0).guid().empty());
    EXPECT_FALSE(sync.changed_files(0).hash().empty());
    EXPECT_GT(sync.changed_files(0).last_modified(), 0U);
    EXPECT_GT(sync.server_time(), 0U);
}

TEST_F(ServerDevDeckSyncTest, UploadsVersionsRestoresAndDownloads)
{
    ASSERT_TRUE(login()) << protocolFailure.toStdString();

    // Baseline for the change feed.
    Command_DeckSyncCheck baselineCommand;
    baselineCommand.set_last_sync_time(0);
    ASSERT_EQ(Response::RespOk, sendSessionCommand(baselineCommand));
    const quint64 baseline = lastResponse.GetExtension(Response_DeckSyncStatus::ext).server_time();
    ASSERT_GT(baseline, 0U);

    // Upload a new deck: the server stores it and appends the first version.
    const QString uploadedContent = devDeckContent(QStringLiteral("Sync Test"), 3);
    Command_DeckUpload upload;
    upload.set_path("");
    upload.set_deck_list(uploadedContent.toStdString());
    upload.set_color_identity("R");
    ASSERT_EQ(Response::RespOk, sendSessionCommand(upload));

    const Response_DeckUpload &uploaded = lastResponse.GetExtension(Response_DeckUpload::ext);
    ASSERT_TRUE(uploaded.has_new_file());
    const int uploadedId = static_cast<int>(uploaded.new_file().id());
    ASSERT_GT(uploadedId, 0);
    EXPECT_EQ(QStringLiteral("Sync Test"), QString::fromStdString(uploaded.new_file().name()));
    EXPECT_EQ(deckContentHash(uploadedContent), QString::fromStdString(uploaded.new_file().file().hash()));

    // The change feed reports the new deck since the baseline.
    Command_DeckSyncCheck changedCommand;
    changedCommand.set_last_sync_time(baseline);
    ASSERT_EQ(Response::RespOk, sendSessionCommand(changedCommand));
    const Response_DeckSyncStatus &changed = lastResponse.GetExtension(Response_DeckSyncStatus::ext);
    bool sawUpload = false;
    for (int i = 0; i < changed.changed_files_size(); ++i) {
        if (static_cast<int>(changed.changed_files(i).deck_id()) == uploadedId) {
            sawUpload = true;
            EXPECT_FALSE(changed.changed_files(i).deleted());
            EXPECT_EQ(deckContentHash(uploadedContent), QString::fromStdString(changed.changed_files(i).hash()));
        }
    }
    EXPECT_TRUE(sawUpload) << "the sync feed did not report the uploaded deck";

    Command_DeckHistoryList uploadedHistory;
    uploadedHistory.set_deck_id(uploadedId);
    ASSERT_EQ(Response::RespOk, sendSessionCommand(uploadedHistory));
    const Response_DeckHistoryList &uploadedVersions = lastResponse.GetExtension(Response_DeckHistoryList::ext);
    ASSERT_EQ(1, uploadedVersions.versions_size());
    EXPECT_EQ(1, uploadedVersions.versions(0).version_no());
    EXPECT_EQ(uploadedContent, QString::fromStdString(uploadedVersions.versions(0).content()));

    // Restore the deck's first version through the update path.
    Command_DeckUpload restore;
    restore.set_deck_id(uploadedId);
    restore.set_deck_list(uploadedContent.toStdString());
    restore.set_color_identity("R");
    ASSERT_EQ(Response::RespOk, sendSessionCommand(restore));

    Command_DeckDownload download;
    download.set_deck_id(uploadedId);
    ASSERT_EQ(Response::RespOk, sendSessionCommand(download));
    const Response_DeckDownload &downloaded = lastResponse.GetExtension(Response_DeckDownload::ext);
    DeckList restored;
    ASSERT_TRUE(restored.loadFromString_Native(QString::fromStdString(downloaded.deck())));
    EXPECT_EQ(QStringLiteral("Sync Test"), restored.getName());
    EXPECT_EQ(deckContentHash(uploadedContent), DeckList::contentHash(restored.writeToString_Native(false)));
    EXPECT_FALSE(downloaded.guid().empty());
    EXPECT_TRUE(downloaded.has_last_modified());
}

} // namespace

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
