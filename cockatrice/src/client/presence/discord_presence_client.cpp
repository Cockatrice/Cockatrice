#include "discord_presence_client.h"

#include "discord_presence_identity.h"

#include <QCoreApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QLocalSocket>
#include <QSignalBlocker>
#include <QTimer>
#include <QUuid>
#include <QtGlobal>
#include <libcockatrice/settings/discord_presence_settings.h>

namespace
{
constexpr int CONNECT_ATTEMPT_TIMEOUT_MS = 150;
constexpr int HANDSHAKE_TIMEOUT_MS = 5000;
constexpr int MAX_IPC_ENDPOINTS = 10;

QStringList discoveryEndpoints()
{
    QStringList endpoints;

#ifdef Q_OS_WIN
    for (int index = 0; index < MAX_IPC_ENDPOINTS; ++index) {
        endpoints << QStringLiteral("discord-ipc-%1").arg(index);
    }
#else
    QStringList bases;
    for (const char *variable : {"XDG_RUNTIME_DIR", "TMPDIR"}) {
        const QString value = QString::fromLocal8Bit(qgetenv(variable));
        if (!value.isEmpty()) {
            bases << value;
        }
    }
    bases << QStringLiteral("/tmp");
    bases.removeDuplicates();

    for (const QString &base : bases) {
        for (int index = 0; index < MAX_IPC_ENDPOINTS; ++index) {
            endpoints << base + QStringLiteral("/discord-ipc-") + QString::number(index);
        }
    }
#endif

    return endpoints;
}
} // namespace

DiscordPresenceClient::DiscordPresenceClient(DiscordPresenceSettings *settings, QObject *parent)
    : DiscordPresenceClient(settings, compiledDiscordApplicationId(), parent)
{
}

DiscordPresenceClient::DiscordPresenceClient(DiscordPresenceSettings *settings,
                                             const QString &compiledApplicationId,
                                             QObject *parent)
    : QObject(parent), m_settings(settings), m_compiledApplicationId(compiledApplicationId.trimmed())
{
    m_socket = new QLocalSocket(this);
    m_attemptTimer = new QTimer(this);
    m_attemptTimer->setSingleShot(true);
    m_handshakeTimer = new QTimer(this);
    m_handshakeTimer->setSingleShot(true);

    connect(m_socket, &QLocalSocket::connected, this, &DiscordPresenceClient::onConnected);
    connect(m_socket, &QLocalSocket::readyRead, this, &DiscordPresenceClient::onReadyRead);
    connect(m_socket, &QLocalSocket::errorOccurred, this, &DiscordPresenceClient::onSocketError);
    connect(m_socket, &QLocalSocket::disconnected, this, &DiscordPresenceClient::onDisconnected);
    connect(m_attemptTimer, &QTimer::timeout, this, &DiscordPresenceClient::onAttemptTimeout);
    connect(m_handshakeTimer, &QTimer::timeout, this, &DiscordPresenceClient::onHandshakeTimeout);
}

DiscordPresenceClient::~DiscordPresenceClient()
{
    stop();
}

void DiscordPresenceClient::start()
{
    start(QString());
}

void DiscordPresenceClient::start(const QString &endpoint)
{
    stop();

    m_applicationId = resolveDiscordApplicationId(m_settings != nullptr ? m_settings->getApplicationId() : QString(),
                                                  m_compiledApplicationId);

    if (m_settings == nullptr || !m_settings->getEnabled() || m_applicationId.isEmpty()) {
        return;
    }

    m_candidates = endpoint.isEmpty() ? discoveryEndpoints() : QStringList{endpoint};
    m_candidateIndex = 0;
    tryNextCandidate();
}

void DiscordPresenceClient::stop()
{
    const bool wasActive = m_state != State::Idle;
    m_state = State::Idle;

    m_attemptTimer->stop();
    m_handshakeTimer->stop();
    m_decoder.reset();
    m_candidates.clear();
    m_candidateIndex = 0;
    m_applicationId.clear();

    if (m_socket->state() != QLocalSocket::UnconnectedState) {
        m_socket->abort();
    }

    if (wasActive) {
        emit stopped();
    }
}

void DiscordPresenceClient::setActivity(const DiscordActivity &activity)
{
    if (m_state != State::Ready) {
        return;
    }

    const QJsonObject args{{"pid", QJsonValue(static_cast<qint64>(QCoreApplication::applicationPid()))},
                           {"activity", activity.toJson()}};
    const QJsonObject payload{{"cmd", QStringLiteral("SET_ACTIVITY")},
                              {"args", args},
                              {"nonce", QUuid::createUuid().toString(QUuid::WithoutBraces)}};
    sendJson(DiscordIpcFrame::Opcode::Frame, payload);
}

void DiscordPresenceClient::clearActivity()
{
    if (m_state != State::Ready) {
        return;
    }

    const QJsonObject args{{"pid", QJsonValue(static_cast<qint64>(QCoreApplication::applicationPid()))},
                           {"activity", QJsonValue(QJsonValue::Null)}};
    const QJsonObject payload{{"cmd", QStringLiteral("SET_ACTIVITY")},
                              {"args", args},
                              {"nonce", QUuid::createUuid().toString(QUuid::WithoutBraces)}};
    sendJson(DiscordIpcFrame::Opcode::Frame, payload);
}

void DiscordPresenceClient::tryNextCandidate()
{
    if (m_candidateIndex >= m_candidates.size()) {
        stop();
        return;
    }

    const QString candidate = m_candidates.at(m_candidateIndex++);

    if (m_socket->state() != QLocalSocket::UnconnectedState) {
        const QSignalBlocker blocker(m_socket);
        m_socket->abort();
    }

    m_state = State::Connecting;
    m_decoder.reset();
    m_socket->connectToServer(candidate);
    m_attemptTimer->start(CONNECT_ATTEMPT_TIMEOUT_MS);
}

void DiscordPresenceClient::onConnected()
{
    if (m_state != State::Connecting) {
        return;
    }

    m_attemptTimer->stop();
    m_state = State::Handshaking;
    m_decoder.reset();

    sendJson(DiscordIpcFrame::Opcode::Handshake, QJsonObject{{"v", 1}, {"client_id", m_applicationId}});
    m_handshakeTimer->start(HANDSHAKE_TIMEOUT_MS);
}

void DiscordPresenceClient::onReadyRead()
{
    if (m_state == State::Idle) {
        return;
    }

    m_decoder.append(m_socket->readAll());
    if (m_decoder.hasError()) {
        qCWarning(DiscordPresenceLog) << "malformed Discord IPC frame";
        stop();
        return;
    }

    for (const DiscordIpcFrame &frame : m_decoder.takeFrames()) {
        handleFrame(frame);
        if (m_state == State::Idle) {
            break;
        }
    }
}

void DiscordPresenceClient::onSocketError()
{
    if (m_state == State::Idle) {
        return;
    }

    qCDebug(DiscordPresenceLog) << "Discord IPC socket error:" << m_socket->errorString();

    if (m_state == State::Connecting) {
        m_attemptTimer->stop();
        if (m_candidateIndex < m_candidates.size()) {
            tryNextCandidate();
        } else {
            stop();
        }
        return;
    }

    stop();
}

void DiscordPresenceClient::onDisconnected()
{
    if (m_state == State::Idle) {
        return;
    }
    stop();
}

void DiscordPresenceClient::onAttemptTimeout()
{
    if (m_state != State::Connecting) {
        return;
    }

    qCDebug(DiscordPresenceLog) << "Discord IPC connect attempt timed out";
    if (m_candidateIndex < m_candidates.size()) {
        tryNextCandidate();
    } else {
        stop();
    }
}

void DiscordPresenceClient::onHandshakeTimeout()
{
    if (m_state != State::Handshaking) {
        return;
    }

    qCDebug(DiscordPresenceLog) << "Discord IPC handshake timed out";
    stop();
}

void DiscordPresenceClient::handleFrame(const DiscordIpcFrame &frame)
{
    switch (frame.opcode()) {
        case DiscordIpcFrame::Opcode::Ping:
            sendPayload(DiscordIpcFrame::Opcode::Pong, frame.payload());
            break;
        case DiscordIpcFrame::Opcode::Close:
            stop();
            break;
        case DiscordIpcFrame::Opcode::Frame: {
            const QJsonObject json = frame.json();
            const QString event = json.value("evt").toString();
            if (event == QStringLiteral("ERROR")) {
                stop();
                break;
            }
            if (m_state == State::Handshaking && event == QStringLiteral("READY")) {
                m_handshakeTimer->stop();
                m_state = State::Ready;
                emit ready();
            }
            break;
        }
        default:
            break;
    }
}

void DiscordPresenceClient::sendJson(DiscordIpcFrame::Opcode opcode, const QJsonObject &json)
{
    sendPayload(opcode, QJsonDocument(json).toJson(QJsonDocument::Compact));
}

void DiscordPresenceClient::sendPayload(DiscordIpcFrame::Opcode opcode, const QByteArray &payload)
{
    if (m_socket->state() != QLocalSocket::ConnectedState) {
        return;
    }

    const DiscordIpcFrame frame(opcode, payload);
    if (m_socket->write(frame.encode()) < 0) {
        qCDebug(DiscordPresenceLog) << "Discord IPC write failed:" << m_socket->errorString();
        stop();
        return;
    }
    m_socket->flush();
}
