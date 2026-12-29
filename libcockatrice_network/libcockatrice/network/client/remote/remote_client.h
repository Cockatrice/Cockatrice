/**
 * @file remote_client.h
 * @ingroup Client
 */
//! \todo Document this file.

#ifndef REMOTECLIENT_H
#define REMOTECLIENT_H

#include "../abstract/abstract_client.h"
#include "libcockatrice/protocol/pb/response.pb.h"
#include "libcockatrice/protocol/pb/session_commands.pb.h"

#include <QAbstractSocket>
#include <QByteArray>
#include <QElapsedTimer>
#include <QLoggingCategory>
#include <QString>
#include <QTcpSocket>
#include <QWebSocket>
#include <QtGlobal>
#include <libcockatrice/utility/socket_frame_decoder.h>
#include <qtmetamacros.h>

class Event_ConnectionClosed;
class Event_ServerIdentification;
class INetworkSettingsProvider;
class QObject;
template <typename T> class QList;

inline Q_LOGGING_CATEGORY(RemoteClientLog, "remote_client");

class QTimer;

class RemoteClient : public AbstractClient
{
    Q_OBJECT
signals:
    void serverTimeout();
    /** @brief Emitted for every connect request, including the owner's own retries. */
    void connectRequested();
    /** @brief Emitted for every disconnect request, including the owner's own teardown. */
    void disconnectRequested();
    void loginError(Response::ResponseCode resp, QString reasonStr, quint32 endTime, QList<QString> missingFeatures);
    void registerError(Response::ResponseCode resp, QString reasonStr, quint32 endTime);
    void activateError();
    void socketError(const QString &errorString, QAbstractSocket::SocketError errorCode);
    void protocolVersionMismatch(int clientVersion, int serverVersion);
    void
    sigConnectToServer(const QString &hostname, unsigned int port, const QString &_userName, const QString &_password);
    void sigRegisterToServer(const QString &hostname,
                             unsigned int port,
                             const QString &_userName,
                             const QString &_password,
                             const QString &_email,
                             const QString &_country,
                             const QString &_realname);
    void sigActivateToServer(const QString &_token);
    void sigDisconnectFromServer();
    void notifyUserAboutUpdate();
    void sigRequestForgotPasswordToServer(const QString &hostname, unsigned int port, const QString &_userName);
    void sigForgotPasswordSuccess();
    void sigForgotPasswordError(int responseCode);
    void sigPromptForForgotPasswordReset();
    void sigSubmitForgotPasswordResetToServer(const QString &hostname,
                                              unsigned int port,
                                              const QString &_userName,
                                              const QString &_token,
                                              const QString &_newpassword);
    void sigPromptForForgotPasswordChallenge();
    void sigSubmitForgotPasswordChallengeToServer(const QString &hostname,
                                                  unsigned int port,
                                                  const QString &_userName,
                                                  const QString &_email);
    //! \brief Emitted once a scrypt verifier for the given account is known and
    //! can be persisted instead of the plaintext password. The receiving side
    //! should only store it for the connection it is currently negotiating, so
    //! the hostname and user name are intentionally not part of the signal.
    void sigPasswordVerifierReady(const QString &verifier);
    //! \brief Outcome of the password change the server demanded at login.
    void sigPasswordChangeSuccess();
    void sigPasswordChangeError(int responseCode);
    //! \brief Request a password change; queued to the client thread like the other requests.
    void sigChangePasswordToServer(const QString &oldPassword, const QString &newPassword);
private slots:
    void slotConnected();
    void readData();
    void websocketMessageReceived(const QByteArray &message);
    void slotSocketError(QAbstractSocket::SocketError error);
    void slotWebSocketError(QAbstractSocket::SocketError error);
    void ping();
    void processServerIdentificationEvent(const Event_ServerIdentification &event);
    void processConnectionClosedEvent(const Event_ConnectionClosed &event);
    void passwordSaltResponse(const Response &response);
    void loginResponse(const Response &response);
    void registerResponse(const Response &response);
    void activateResponse(const Response &response);
    void
    doConnectToServer(const QString &hostname, unsigned int port, const QString &_userName, const QString &_password);
    void doRegisterToServer(const QString &hostname,
                            unsigned int port,
                            const QString &_userName,
                            const QString &_password,
                            const QString &_email,
                            const QString &_country,
                            const QString &_realname);
    void doRequestPasswordSalt();
    void doLogin();
    void doHashedLogin();
    Command_Login generateCommandLogin();
    void doSubmitPasswordVerifier();
    void submitPasswordVerifierResponse(const Response &response);
    void accountPasswordResponse(const Response &response);
    void doChangePasswordToServer(const QString &oldPassword, const QString &newPassword);
    void doDisconnectFromServer();
    void doActivateToServer(const QString &_token);
    void doRequestForgotPasswordToServer(const QString &hostname, unsigned int port, const QString &_userName);
    void requestForgotPasswordResponse(const Response &response);
    void doSubmitForgotPasswordResetToServer(const QString &hostname,
                                             unsigned int port,
                                             const QString &_userName,
                                             const QString &_token,
                                             const QString &_newpassword);
    void submitForgotPasswordResetResponse(const Response &response);
    void doSubmitForgotPasswordChallengeToServer(const QString &hostname,
                                                 unsigned int port,
                                                 const QString &_userName,
                                                 const QString &_email);
    void submitForgotPasswordChallengeResponse(const Response &response);

private:
    INetworkSettingsProvider *networkSettingsProvider;
    /** @brief Liveness and per-command limits in milliseconds, fixed at construction. */
    int livenessTimeoutMs;
    int commandTimeoutMs;
    /** @brief Monotonic time of the last inbound data; invalid until the transport connects. */
    QElapsedTimer sinceLastData;
    QByteArray inputBuffer;
    SocketFrameDecoder frameDecoder;
    bool handshakeStarted;
    bool usingWebSocket;
    QTimer *timer;
    QTcpSocket *socket;
    QWebSocket *websocket;
    QString lastHostname;
    unsigned int lastPort;
    QString hashedPassword;
    bool passwordNeedsMigration;
    //! \brief A previously stored "$scrypt$..." verifier used to authenticate
    //! without the plaintext password.
    QString storedVerifier;
    //! \brief Verifier derived during the current login, persisted after success.
    QString derivedVerifier;
    //! \brief Verifier sent for migration, persisted once the server accepts it.
    QString pendingVerifier;

    QString getSrvClientID(const QString &_hostname);
    bool newMissingFeatureFound(const QString &_serversMissingFeatures);
    void clearNewClientFeatures();
    void connectToHost(const QString &hostname, unsigned int port);
    /** @brief Milliseconds since the last inbound data, 0 while no transport is up. */
    [[nodiscard]] qint64 msSinceLastData() const
    {
        return sinceLastData.isValid() ? sinceLastData.elapsed() : 0;
    }

protected slots:
    void sendCommandContainer(const CommandContainer &cont) override;

public:
    explicit RemoteClient(QObject *parent = nullptr, INetworkSettingsProvider *networkSettingsProvider = nullptr);
    ~RemoteClient() override;
    QString peerName() const
    {
        if (usingWebSocket) {
            return websocket->peerName();
        } else {
            return socket->peerName();
        }
    }
    quint16 peerPort() const
    {
        if (usingWebSocket) {
            return websocket->peerPort();
        } else {
            return socket->peerPort();
        }
    }
    QString serverName() const override
    {
        return lastHostname;
    }
    quint16 serverPort() const override
    {
        return static_cast<quint16>(lastPort);
    }
    void
    connectToServer(const QString &hostname, unsigned int port, const QString &_userName, const QString &_password);
    //! \brief Provide a stored "$scrypt$..." verifier so the client can
    //! authenticate without the plaintext password.
    void setStoredVerifier(const QString &verifier)
    {
        storedVerifier = verifier;
    }
    void registerToServer(const QString &hostname,
                          unsigned int port,
                          const QString &_userName,
                          const QString &_password,
                          const QString &_email,
                          const QString &_country,
                          const QString &_realname);
    void activateToServer(const QString &_token);
    void disconnectFromServer();
    void requestForgotPasswordToServer(const QString &hostname, unsigned int port, const QString &_userName);
    void submitForgotPasswordResetToServer(const QString &hostname,
                                           unsigned int port,
                                           const QString &_userName,
                                           const QString &_token,
                                           const QString &_newpassword);
    void submitForgotPasswordChallengeToServer(const QString &hostname,
                                               unsigned int port,
                                               const QString &_userName,
                                               const QString &_email);
    //! \brief Change the password of the account that just logged in, following the
    //! server's forced-password-change reply. Emits sigPasswordChangeSuccess or
    //! sigPasswordChangeError when the server answers.
    void changePasswordToServer(const QString &oldPassword, const QString &newPassword);
};

#endif
