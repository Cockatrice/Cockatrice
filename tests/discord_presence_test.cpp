#include "client/presence/discord_activity.h"
#include "client/presence/discord_frame.h"
#include "client/presence/discord_presence_client.h"
#include "client/presence/discord_presence_coordinator.h"
#include "client/presence/discord_presence_identity.h"

#include <QByteArray>
#include <QCoreApplication>
#include <QDateTime>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QLocalServer>
#include <QLocalSocket>
#include <QString>
#include <QTemporaryDir>
#include <QtEndian>
#include <functional>
#include <gtest/gtest.h>
#include <libcockatrice/settings/discord_presence_settings.h>
#include <memory>

namespace
{
constexpr int WAIT_TIMEOUT_MS = 3000;
constexpr int IDLE_SETTLE_MS = 150;
constexpr char APPLICATION_ID[] = "123456789012345678";

bool spinUntil(const std::function<bool()> &predicate, int timeoutMs = WAIT_TIMEOUT_MS)
{
    QElapsedTimer timer;
    timer.start();
    while (!predicate() && timer.elapsed() < timeoutMs) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    }
    return predicate();
}

QList<DiscordIpcFrame> readFrames(QLocalSocket *socket, int count, int timeoutMs = WAIT_TIMEOUT_MS)
{
    DiscordIpcFrameDecoder decoder;
    QList<DiscordIpcFrame> frames;
    QElapsedTimer timer;
    timer.start();

    while (frames.size() < count && timer.elapsed() < timeoutMs) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 5);
        if (socket->bytesAvailable() == 0) {
            socket->waitForReadyRead(5);
        }
        decoder.append(socket->readAll());
        frames.append(decoder.takeFrames());
    }

    return frames;
}

QString uniqueServerName()
{
    static int counter = 0;
    return QStringLiteral("dp-%1-%2").arg(QCoreApplication::applicationPid()).arg(++counter);
}

QByteArray frameHeader(quint32 opcode, quint32 length)
{
    QByteArray header(DiscordIpcFrame::HeaderSize, '\0');
    qToLittleEndian<quint32>(opcode, reinterpret_cast<uchar *>(header.data()));
    qToLittleEndian<quint32>(length, reinterpret_cast<uchar *>(header.data() + 4));
    return header;
}

void sendPayload(QLocalSocket *socket, DiscordIpcFrame::Opcode opcode, const QByteArray &payload)
{
    socket->write(DiscordIpcFrame(opcode, payload).encode());
    socket->flush();
}

void sendJson(QLocalSocket *socket, DiscordIpcFrame::Opcode opcode, const QJsonObject &json)
{
    sendPayload(socket, opcode, QJsonDocument(json).toJson(QJsonDocument::Compact));
}

QJsonObject readyFrame()
{
    return QJsonObject{
        {"cmd", QStringLiteral("DISPATCH")}, {"evt", QStringLiteral("READY")}, {"data", QJsonObject{{"v", 1}}}};
}

class DiscordIpcFrameTest : public ::testing::Test
{
};

TEST_F(DiscordIpcFrameTest, RoundTripsLittleEndianOpcodeAndJson)
{
    const QJsonObject json{{"hello", QStringLiteral("world")}};
    const QByteArray payload = QJsonDocument(json).toJson(QJsonDocument::Compact);
    const DiscordIpcFrame encoded(DiscordIpcFrame::Opcode::Frame, payload);

    DiscordIpcFrameDecoder decoder;
    decoder.append(encoded.encode());
    const QList<DiscordIpcFrame> frames = decoder.takeFrames();

    ASSERT_EQ(frames.size(), 1);
    EXPECT_EQ(frames.first().opcode(), DiscordIpcFrame::Opcode::Frame);
    EXPECT_EQ(frames.first().payload(), payload);
    EXPECT_EQ(frames.first().json().value("hello").toString(), QStringLiteral("world"));
}

TEST_F(DiscordIpcFrameTest, ReassemblesSplitHeaderAndPayload)
{
    const QByteArray payload = QByteArrayLiteral("{\"split\":true}");
    const QByteArray encoded = DiscordIpcFrame(DiscordIpcFrame::Opcode::Handshake, payload).encode();

    DiscordIpcFrameDecoder decoder;
    decoder.append(encoded.left(3));
    EXPECT_TRUE(decoder.takeFrames().isEmpty());

    decoder.append(encoded.mid(3, 4));
    EXPECT_TRUE(decoder.takeFrames().isEmpty());

    decoder.append(encoded.mid(7));
    const QList<DiscordIpcFrame> frames = decoder.takeFrames();
    ASSERT_EQ(frames.size(), 1);
    EXPECT_EQ(frames.first().opcode(), DiscordIpcFrame::Opcode::Handshake);
    EXPECT_EQ(frames.first().payload(), payload);
}

TEST_F(DiscordIpcFrameTest, DecodesSeveralFramesFromOneRead)
{
    const QByteArray firstPayload = QByteArrayLiteral("{\"first\":1}");
    const QByteArray secondPayload = QByteArrayLiteral("{\"second\":2}");
    const QByteArray buffered = DiscordIpcFrame(DiscordIpcFrame::Opcode::Frame, firstPayload).encode() +
                                DiscordIpcFrame(DiscordIpcFrame::Opcode::Ping, secondPayload).encode();

    DiscordIpcFrameDecoder decoder;
    decoder.append(buffered);
    const QList<DiscordIpcFrame> frames = decoder.takeFrames();

    ASSERT_EQ(frames.size(), 2);
    EXPECT_EQ(frames.at(0).opcode(), DiscordIpcFrame::Opcode::Frame);
    EXPECT_EQ(frames.at(0).payload(), firstPayload);
    EXPECT_EQ(frames.at(1).opcode(), DiscordIpcFrame::Opcode::Ping);
    EXPECT_EQ(frames.at(1).payload(), secondPayload);
}

TEST_F(DiscordIpcFrameTest, RejectsPayloadOverOneMiB)
{
    DiscordIpcFrameDecoder decoder;
    decoder.append(frameHeader(static_cast<quint32>(DiscordIpcFrame::Opcode::Frame),
                               static_cast<quint32>(DiscordIpcFrame::MaxPayloadSize) + 1));

    EXPECT_TRUE(decoder.takeFrames().isEmpty());
    EXPECT_TRUE(decoder.hasError());
}

TEST(DiscordPresenceIdentityTest, RuntimeIdWinsOverCompiledId)
{
    EXPECT_EQ(resolveDiscordApplicationId(QStringLiteral(" runtime "), QStringLiteral("compiled")),
              QStringLiteral("runtime"));
}

TEST(DiscordPresenceIdentityTest, EmptyRuntimeIdFallsBackToCompiledId)
{
    EXPECT_EQ(resolveDiscordApplicationId(QStringLiteral("  "), QStringLiteral("compiled")),
              QStringLiteral("compiled"));
}

TEST(DiscordPresenceIdentityTest, TwoEmptyIdsStayEmpty)
{
    EXPECT_TRUE(resolveDiscordApplicationId(QString(), QStringLiteral("  ")).isEmpty());
}

TEST(DiscordPresenceActivityTest, LiveConnectionPublishesOnlyTheBrandAndStartTime)
{
    constexpr qint64 CONNECTED_AT = 1700000000;

    const DiscordActivity activity = makePresenceActivity(CONNECTED_AT);

    EXPECT_EQ(activity.getDetails(), QStringLiteral("Cockatrice"));
    EXPECT_EQ(activity.getStartTimestamp(), CONNECTED_AT);
    EXPECT_TRUE(activity.getState().isEmpty());
    EXPECT_TRUE(activity.getLargeImageKey().isEmpty());
    EXPECT_TRUE(activity.getSmallImageKey().isEmpty());

    const QJsonObject json = activity.toJson();
    EXPECT_EQ(json.value(QStringLiteral("details")).toString(), QStringLiteral("Cockatrice"));
    EXPECT_EQ(json.value(QStringLiteral("timestamps")).toObject().value(QStringLiteral("start")).toInteger(),
              CONNECTED_AT);
    EXPECT_FALSE(json.contains(QStringLiteral("state")));
    EXPECT_FALSE(json.contains(QStringLiteral("assets")));
}

class DiscordPresenceClientTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        settings = std::make_unique<DiscordPresenceSettings>(tempDir.path() + "/", nullptr);
        settings->setEnabled(true);
        settings->setApplicationId(QString::fromLatin1(APPLICATION_ID));
        client = std::make_unique<DiscordPresenceClient>(settings.get(), nullptr);
    }

    void TearDown() override
    {
        if (client) {
            client->stop();
        }
        if (peer != nullptr) {
            peer->disconnectFromServer();
            peer->deleteLater();
            peer = nullptr;
        }
        server.close();
        QLocalServer::removeServer(serverName);
    }

    bool startPipe()
    {
        serverName = uniqueServerName();
        QLocalServer::removeServer(serverName);
        if (!server.listen(serverName)) {
            return false;
        }
        client->start(server.fullServerName());
        if (!spinUntil([this] { return server.hasPendingConnections(); })) {
            return false;
        }
        peer = server.nextPendingConnection();
        return peer != nullptr;
    }

    bool performHandshake()
    {
        if (!startPipe()) {
            return false;
        }
        const QList<DiscordIpcFrame> frames = readFrames(peer, 1);
        if (frames.size() != 1 || frames.first().opcode() != DiscordIpcFrame::Opcode::Handshake) {
            return false;
        }
        sendJson(peer, DiscordIpcFrame::Opcode::Frame, readyFrame());
        return spinUntil([this] { return client->isReady(); });
    }

    QTemporaryDir tempDir;
    QLocalServer server;
    QString serverName;
    std::unique_ptr<DiscordPresenceSettings> settings;
    std::unique_ptr<DiscordPresenceClient> client;
    QLocalSocket *peer = nullptr;
};

TEST_F(DiscordPresenceClientTest, HandshakeCarriesVersionAndClientId)
{
    ASSERT_TRUE(startPipe());

    const QList<DiscordIpcFrame> frames = readFrames(peer, 1);
    ASSERT_EQ(frames.size(), 1);
    EXPECT_EQ(frames.first().opcode(), DiscordIpcFrame::Opcode::Handshake);
    const QJsonObject handshake = frames.first().json();
    EXPECT_EQ(handshake.value("v").toInt(), 1);
    EXPECT_EQ(handshake.value("client_id").toString(), QString::fromLatin1(APPLICATION_ID));
    EXPECT_FALSE(client->isReady());

    sendJson(peer, DiscordIpcFrame::Opcode::Frame, readyFrame());
    EXPECT_TRUE(spinUntil([this] { return client->isReady(); }));
}

TEST_F(DiscordPresenceClientTest, SetActivityPublishesFieldsAndClearPublishesNull)
{
    ASSERT_TRUE(performHandshake());

    DiscordActivity activity;
    activity.setDetails(QStringLiteral("Deck editor"));
    activity.setState(QStringLiteral("Brewing"));
    activity.setLargeImageKey(QStringLiteral("cockatrice"));
    activity.setLargeImageText(QStringLiteral("Cockatrice"));
    activity.setSmallImageKey(QStringLiteral("online"));
    activity.setSmallImageText(QStringLiteral("Online"));
    activity.setStartTimestamp(1700000000);
    client->setActivity(activity);

    QList<DiscordIpcFrame> frames = readFrames(peer, 1);
    ASSERT_EQ(frames.size(), 1);
    EXPECT_EQ(frames.first().opcode(), DiscordIpcFrame::Opcode::Frame);
    QJsonObject payload = frames.first().json();
    EXPECT_EQ(payload.value("cmd").toString(), QStringLiteral("SET_ACTIVITY"));
    EXPECT_FALSE(payload.value("nonce").toString().isEmpty());

    QJsonObject args = payload.value("args").toObject();
    EXPECT_EQ(args.value("pid").toInteger(), QCoreApplication::applicationPid());
    QJsonObject presence = args.value("activity").toObject();
    EXPECT_EQ(presence.value("details").toString(), QStringLiteral("Deck editor"));
    EXPECT_EQ(presence.value("state").toString(), QStringLiteral("Brewing"));
    EXPECT_EQ(presence.value("assets").toObject().value("large_image").toString(), QStringLiteral("cockatrice"));
    EXPECT_EQ(presence.value("assets").toObject().value("large_text").toString(), QStringLiteral("Cockatrice"));
    EXPECT_EQ(presence.value("assets").toObject().value("small_image").toString(), QStringLiteral("online"));
    EXPECT_EQ(presence.value("assets").toObject().value("small_text").toString(), QStringLiteral("Online"));
    EXPECT_EQ(presence.value("timestamps").toObject().value("start").toInteger(), 1700000000);

    client->clearActivity();
    frames = readFrames(peer, 1);
    ASSERT_EQ(frames.size(), 1);
    EXPECT_EQ(frames.first().opcode(), DiscordIpcFrame::Opcode::Frame);
    payload = frames.first().json();
    EXPECT_EQ(payload.value("cmd").toString(), QStringLiteral("SET_ACTIVITY"));
    EXPECT_TRUE(payload.value("args").toObject().value("activity").isNull());
}

TEST_F(DiscordPresenceClientTest, PingIsAnsweredWithPong)
{
    ASSERT_TRUE(performHandshake());

    const QByteArray pingPayload = QByteArrayLiteral("{\"nonce\":\"ping\"}");
    sendPayload(peer, DiscordIpcFrame::Opcode::Ping, pingPayload);

    const QList<DiscordIpcFrame> frames = readFrames(peer, 1);
    ASSERT_EQ(frames.size(), 1);
    EXPECT_EQ(frames.first().opcode(), DiscordIpcFrame::Opcode::Pong);
    EXPECT_EQ(frames.first().payload(), pingPayload);
}

TEST_F(DiscordPresenceClientTest, DisabledClientDoesNotConnect)
{
    settings->setEnabled(false);
    serverName = uniqueServerName();
    QLocalServer::removeServer(serverName);
    ASSERT_TRUE(server.listen(serverName));

    client->start(server.fullServerName());
    spinUntil([] { return false; }, IDLE_SETTLE_MS);

    EXPECT_FALSE(client->isActive());
    EXPECT_FALSE(server.hasPendingConnections());
}

TEST_F(DiscordPresenceClientTest, MissingEndpointStopsWithoutReady)
{
    client->start(tempDir.path() + QStringLiteral("/missing-discord-ipc.sock"));

    EXPECT_TRUE(spinUntil([this] { return !client->isActive(); }));
    EXPECT_FALSE(client->isReady());
}

TEST_F(DiscordPresenceClientTest, EmptyResolvedIdMakesNoConnectionAttempt)
{
    client->stop();
    client = std::make_unique<DiscordPresenceClient>(settings.get(), QString(), nullptr);
    settings->setApplicationId(QString());
    serverName = uniqueServerName();
    QLocalServer::removeServer(serverName);
    ASSERT_TRUE(server.listen(serverName));

    client->start(server.fullServerName());
    spinUntil([] { return false; }, IDLE_SETTLE_MS);

    EXPECT_FALSE(client->isActive());
    EXPECT_FALSE(server.hasPendingConnections());
}

TEST_F(DiscordPresenceClientTest, EmptyRuntimeIdUsesInjectedCompiledId)
{
    client->stop();
    client = std::make_unique<DiscordPresenceClient>(settings.get(), QStringLiteral("compiled-id"), nullptr);
    settings->setApplicationId(QString());

    ASSERT_TRUE(startPipe());
    const QList<DiscordIpcFrame> frames = readFrames(peer, 1);
    ASSERT_EQ(frames.size(), 1);
    EXPECT_EQ(frames.first().opcode(), DiscordIpcFrame::Opcode::Handshake);
    EXPECT_EQ(frames.first().json().value("client_id").toString(), QStringLiteral("compiled-id"));
}

/**
 * Drives the connection policy through a fake Discord pipe: every assertion reads the
 * frames the client sent, so a flag that disagrees with the wire is a failure.
 */
class DiscordPresenceCoordinatorTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        settings = std::make_unique<DiscordPresenceSettings>(tempDir.path() + "/", nullptr);
        settings->setEnabled(true);
        settings->setApplicationId(QString::fromLatin1(APPLICATION_ID));

        serverName = uniqueServerName();
        QLocalServer::removeServer(serverName);
        ASSERT_TRUE(server.listen(serverName));

        client = std::make_unique<DiscordPresenceClient>(settings.get(), nullptr);
        coordinator = std::make_unique<DiscordPresenceCoordinator>(client.get(), server.fullServerName());
    }

    void TearDown() override
    {
        coordinator.reset();
        client->stop();
        releasePeer();
        server.close();
        QLocalServer::removeServer(serverName);
    }

    /// Accepts the pending connection, answers its handshake with READY and waits for it.
    bool connectAndHandshake()
    {
        releasePeer();
        if (!spinUntil([this] { return server.hasPendingConnections(); })) {
            return false;
        }
        peer = server.nextPendingConnection();
        if (peer == nullptr) {
            return false;
        }
        const QList<DiscordIpcFrame> frames = readFrames(peer, 1);
        if (frames.size() != 1 || frames.first().opcode() != DiscordIpcFrame::Opcode::Handshake) {
            return false;
        }
        sendJson(peer, DiscordIpcFrame::Opcode::Frame, readyFrame());
        return spinUntil([this] { return client->isReady(); });
    }

    void releasePeer()
    {
        if (peer == nullptr) {
            return;
        }
        peer->disconnectFromServer();
        peer->deleteLater();
        peer = nullptr;
    }

    static QJsonObject publishedActivity(const DiscordIpcFrame &frame)
    {
        EXPECT_EQ(frame.json().value("cmd").toString(), QStringLiteral("SET_ACTIVITY"));
        return frame.json().value("args").toObject().value("activity").toObject();
    }

    QTemporaryDir tempDir;
    QLocalServer server;
    QString serverName;
    std::unique_ptr<DiscordPresenceSettings> settings;
    std::unique_ptr<DiscordPresenceClient> client;
    std::unique_ptr<DiscordPresenceCoordinator> coordinator;
    QLocalSocket *peer = nullptr;
};

TEST_F(DiscordPresenceCoordinatorTest, PublishesNothingBeforeTheServerConnects)
{
    spinUntil([] { return false; }, IDLE_SETTLE_MS);

    EXPECT_FALSE(server.hasPendingConnections());
}

TEST_F(DiscordPresenceCoordinatorTest, ReadyPublishesTheBrandAndTheConnectTimestamp)
{
    const qint64 before = QDateTime::currentSecsSinceEpoch();
    coordinator->serverConnected();
    ASSERT_TRUE(connectAndHandshake());
    const qint64 after = QDateTime::currentSecsSinceEpoch();

    const QList<DiscordIpcFrame> frames = readFrames(peer, 1);
    ASSERT_EQ(frames.size(), 1);
    const QJsonObject activity = publishedActivity(frames.first());
    EXPECT_EQ(activity.value("details").toString(), QStringLiteral("Cockatrice"));
    const qint64 start = activity.value("timestamps").toObject().value("start").toInteger();
    EXPECT_GE(start, before);
    EXPECT_LE(start, after);

    // One publish per READY.
    EXPECT_TRUE(readFrames(peer, 1, IDLE_SETTLE_MS).isEmpty());
}

TEST_F(DiscordPresenceCoordinatorTest, SettingsChangeRestartsOnceWhileLive)
{
    coordinator->serverConnected();
    ASSERT_TRUE(connectAndHandshake());
    ASSERT_EQ(readFrames(peer, 1).size(), 1);

    coordinator->settingsChanged();
    ASSERT_TRUE(connectAndHandshake());
    const QList<DiscordIpcFrame> frames = readFrames(peer, 1);
    ASSERT_EQ(frames.size(), 1);
    EXPECT_EQ(publishedActivity(frames.first()).value("details").toString(), QStringLiteral("Cockatrice"));

    // Exactly one restart: no second connection appears behind it.
    spinUntil([] { return false; }, IDLE_SETTLE_MS);
    EXPECT_FALSE(server.hasPendingConnections());
}

TEST_F(DiscordPresenceCoordinatorTest, SettingsChangeWithoutALiveSessionDoesNotConnect)
{
    coordinator->settingsChanged();
    spinUntil([] { return false; }, IDLE_SETTLE_MS);

    EXPECT_FALSE(server.hasPendingConnections());
}

TEST_F(DiscordPresenceCoordinatorTest, DisconnectClearsThenStopsWithoutReconnecting)
{
    coordinator->serverConnected();
    ASSERT_TRUE(connectAndHandshake());
    ASSERT_EQ(readFrames(peer, 1).size(), 1);

    coordinator->serverDisconnected();

    const QList<DiscordIpcFrame> frames = readFrames(peer, 1);
    ASSERT_EQ(frames.size(), 1);
    const QJsonObject payload = frames.first().json();
    EXPECT_EQ(payload.value("cmd").toString(), QStringLiteral("SET_ACTIVITY"));
    EXPECT_TRUE(payload.value("args").toObject().value("activity").isNull());

    spinUntil([] { return false; }, IDLE_SETTLE_MS);
    EXPECT_FALSE(server.hasPendingConnections());
    // stop() closes the socket: the peer sees the disconnect and nothing reconnects.
    EXPECT_TRUE(spinUntil([this] { return peer->state() == QLocalSocket::UnconnectedState; }));
}
} // namespace

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
