#ifndef DISCORD_PRESENCE_CLIENT_H
#define DISCORD_PRESENCE_CLIENT_H

#include "discord_activity.h"
#include "discord_frame.h"

#include <QByteArray>
#include <QList>
#include <QLoggingCategory>
#include <QObject>
#include <QString>
#include <QStringList>
#include <qtmetamacros.h>

inline Q_LOGGING_CATEGORY(DiscordPresenceLog, "discord_presence");

class DiscordPresenceSettings;
class QJsonObject;
class QLocalSocket;
class QTimer;

/**
 * @brief A fail-silent Discord Rich Presence IPC client.
 *
 * Every socket error, timeout, malformed frame and ERROR reply is logged and
 * ends the client quietly; nothing is thrown, shown or retried. The client only
 * connects when the settings are enabled and an application ID resolves to a
 * non-empty value.
 */
class DiscordPresenceClient : public QObject
{
    Q_OBJECT
public:
    enum class State
    {
        Idle,
        Connecting,
        Handshaking,
        Ready,
    };

    explicit DiscordPresenceClient(DiscordPresenceSettings *settings, QObject *parent = nullptr);
    DiscordPresenceClient(DiscordPresenceSettings *settings,
                          const QString &compiledApplicationId,
                          QObject *parent = nullptr);
    ~DiscordPresenceClient() override;

    void start();
    void start(const QString &endpoint);
    void stop();

    void setActivity(const DiscordActivity &activity);
    void clearActivity();

    [[nodiscard]] bool isReady() const
    {
        return m_state == State::Ready;
    }
    [[nodiscard]] bool isActive() const
    {
        return m_state != State::Idle;
    }
    [[nodiscard]] QString applicationId() const
    {
        return m_applicationId;
    }
    [[nodiscard]] State state() const
    {
        return m_state;
    }

signals:
    void ready();
    void stopped();

private:
    void tryNextCandidate();
    void onConnected();
    void onReadyRead();
    void onSocketError();
    void onDisconnected();
    void onAttemptTimeout();
    void onHandshakeTimeout();
    void handleFrame(const DiscordIpcFrame &frame);
    void sendJson(DiscordIpcFrame::Opcode opcode, const QJsonObject &json);
    void sendPayload(DiscordIpcFrame::Opcode opcode, const QByteArray &payload);

    DiscordPresenceSettings *m_settings = nullptr;
    QString m_compiledApplicationId;
    QLocalSocket *m_socket = nullptr;
    QTimer *m_attemptTimer = nullptr;
    QTimer *m_handshakeTimer = nullptr;
    DiscordIpcFrameDecoder m_decoder;
    QString m_applicationId;
    QStringList m_candidates;
    int m_candidateIndex = 0;
    State m_state = State::Idle;
};

#endif // DISCORD_PRESENCE_CLIENT_H
