#ifndef COCKATRICE_REMOTE_CONNECTION_CONTROLLER_H
#define COCKATRICE_REMOTE_CONNECTION_CONTROLLER_H

#include "abstract_client.h"
#include "latency_tracker.h"

#include <QAbstractSocket>
#include <QMessageBox>
#include <QObject>
#include <QString>
#include <QtGlobal>
#include <libcockatrice/network/client/abstract/reconnect_policy.h>
#include <libcockatrice/utility/monotonic_clock.h>
#include <qtmetamacros.h>

class RemoteClient;
class ServerInfo_User;
class DlgConnect;
class Event_ConnectionClosed;
class Event_ServerShutdown;
class QThread;
class QTimer;
class QWidget;
template <typename T> class QList;

/**
 * Owns the RemoteClient and its worker thread.
 * Encapsulates all connection, authentication, and registration logic so that
 * MainWindow only needs to react to high-level signals.
 */
class ConnectionController : public QObject
{
    Q_OBJECT

public:
    /** @brief Where the reconnect run is: silent retry, recovered, or given up. */
    enum class ReconnectState
    {
        Idle,
        Reconnecting,
        Recovered,
        Exhausted,
        Cancelled,
    };
    Q_ENUM(ReconnectState)

    explicit ConnectionController(QWidget *dialogParent, QObject *parent = nullptr);
    ~ConnectionController() override;

    RemoteClient *client() const
    {
        return remoteClient;
    }

    void registerToServer();
    void forgotPasswordRequest();
    void connectToServer();
    void connectToServerDirect(const QString &host,
                               unsigned int port,
                               const QString &playerName,
                               const QString &password,
                               const QString &storedVerifier = QString(),
                               const QString &saveName = QString(),
                               bool savePassword = false);
    void disconnectFromServer();

    /** @brief Abandon an active retry run and tear the session down once. */
    void cancelReconnect();

    /** @brief "host:port" of the last target, for the reconnect banner's in-flight line. */
    [[nodiscard]] QString reconnectTargetLabel() const;

#ifdef WITH_GUI_TEST
    /**
     * @brief Test-only: seed a target and enter the real reconnect run.
     *
     * The GUI playback uses it to render the banner without a server; it dials
     * @p host : @p port like any attempt. Compiled only into the test harness.
     */
    void startReconnectForTest(const QString &host, quint16 port);
#endif

    void refreshWindowTitle()
    {
        updateWindowTitle();
    }

signals:
    void windowTitleChanged(const QString &title);

    void tabSupervisorStartRequested(const ServerInfo_User &info);
    void tabSupervisorStopRequested();

    // Passes the raw ClientStatus through so MainWindow can drive its own
    // action enable/disable logic
    void statusChanged(ClientStatus status);

    // Forwarded from AbstractClient::pingStatsUpdated. See that signal for the
    // meaning of the parameters.
    void pingStatsUpdated(const LatencyTracker::Stats &stats, const QList<int> &samplesMs);

    // Emitted on entry, after every attempt and on every terminal transition, so
    // the reconnect banner can render without polling the controller.
    void reconnectStateChanged(ReconnectState state, int attempt, int nextDelayMs);

    // A retry run re-authenticated; tabs were never torn down and need a refresh,
    // not a restart.
    void reconnected();

private slots:
    // Slots wired directly to RemoteClient signals
    void onStatusChanged(ClientStatus status);
    void onUserInfoReceived(const ServerInfo_User &info);
    void onLoginError(int r, QString reasonStr, quint32 endTime, const QList<QString> &missingFeatures);
    void onRegisterAccepted();
    void onRegisterAcceptedNeedsActivate();
    void onRegisterError(int r, QString reasonStr, quint32 endTime);
    void onActivateAccepted();
    void onActivateError();
    void onProtocolVersionMismatch(int localVersion, int remoteVersion);
    void onNotifyUserAboutUpdate();
    void onConnectionClosedEvent(const Event_ConnectionClosed &event);
    void onServerShutdownEvent(const Event_ServerShutdown &event);
    void onSocketError(const QString &errorStr, QAbstractSocket::SocketError errorCode);
    void onServerTimeout();

    // Fires either at the next retry attempt or at the run's wall-clock deadline.
    void onRetryTimer();

    // A connect or disconnect the run did not initiate (URL chain, intent): the
    // user's request wins over the retry, so the run must yield instead of
    // reconnecting over it.
    void onTransportConnectRequested();
    void onTransportDisconnectRequested();

    // Forgot-password flow
    void onForgotPasswordSuccess();
    void onForgotPasswordError(int responseCode);
    void onPromptForgotPasswordReset();
    void onPromptForgotPasswordChallenge();

    // Persists the derived scrypt verifier after a successful challenge-response login
    void onPasswordVerifierReady(const QString &verifier);

    // Completes the forced password change the server demanded at login
    void onPasswordChangeSuccess();
    void onPasswordChangeError(int responseCode);

private:
    /** @brief In-memory last target; never persisted and never the plaintext password. */
    struct ReconnectTarget
    {
        QString host;
        quint16 port{0};
        QString userName;
        QString storedVerifier;
    };

    void wireClientSignals();
    void updateWindowTitle();

    // Reconnect state machine, owner of retryTimer and the single policy clock.
    void startReconnect();
    void attemptReconnect();
    void scheduleRetry();
    void exhaustReconnect();
    void abortReconnect();
    void onReconnectSucceeded();
    void finalizeDisconnect();
    void finishDisconnect();
    void disconnectTransport();
    void resetReconnectRun();
    [[nodiscard]] bool canReconnect() const;

    /** Parse the server's pipe-delimited username-rule string into HTML. */
    static QString extractInvalidUsernameMessage(QString &in);

    RemoteClient *remoteClient{nullptr};
    QThread *clientThread{nullptr};
    QWidget *dialogParent{nullptr}; // used as parent for QMessageBox / dialog calls

    // Persistent so it can be updated in-place by onServerShutdownEvent
    QMessageBox serverShutdownMessageBox;

    // Kept as a member so the forgot-password signal can be wired to it
    DlgConnect *dlgConnect{nullptr};

    // Captured from the connect dialog when a connection is initiated
    QString pendingSaveName;
    bool pendingSavePassword{false};

    SystemMonotonicClock monotonicClock;
    ReconnectPolicy reconnectPolicy{monotonicClock};
    QTimer *retryTimer{nullptr};
    ReconnectTarget reconnectTarget;
    ReconnectState reconnectState{ReconnectState::Idle};
    int reconnectAttempts{0};
    bool attemptInFlight{false};
    bool tabsStarted{false};
    bool disconnectHandled{false};
    bool finalizePending{false};
    /** @brief Set around the controller's own transport calls so their signals are not read as user intent. */
    bool internalTransportRequest{false};
};

#endif // COCKATRICE_REMOTE_CONNECTION_CONTROLLER_H
