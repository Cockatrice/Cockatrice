#include "remote_connection_controller.h"

#include "../../../interface/pixel_map_generator.h"
#include "../../settings/cache_settings.h"
#include "../interface/widgets/dialogs/dlg_connect.h"
#include "../interface/widgets/dialogs/dlg_edit_password.h"
#include "../interface/widgets/dialogs/dlg_forgot_password_challenge.h"
#include "../interface/widgets/dialogs/dlg_forgot_password_request.h"
#include "../interface/widgets/dialogs/dlg_forgot_password_reset.h"
#include "../interface/widgets/dialogs/dlg_register.h"
#include "../interface/widgets/utility/get_text_with_max.h"
#include "libcockatrice/protocol/pb/event_connection_closed.pb.h"
#include "libcockatrice/protocol/pb/event_server_shutdown.pb.h"

#include <QChar>
#include <QDateTime>
#include <QDebug>
#include <QLineEdit>
#include <QList>
#include <QLoggingCategory>
#include <QMessageBox>
#include <QPixmap>
#include <QStringList>
#include <QStringLiteral>
#include <QThread>
#include <QTimer>
#include <algorithm>
#include <libcockatrice/network/client/remote/remote_client.h>
#include <libcockatrice/protocol/pb/response.pb.h>
#include <libcockatrice/settings/servers_settings.h>
#include <libcockatrice/utility/qt_utils.h>
#include <qnamespace.h>

class QWidget;

Q_LOGGING_CATEGORY(ConnectionControllerLog, "connection_controller")

ConnectionController::ConnectionController(QWidget *dialogParent, QObject *parent)
    : QObject(parent), dialogParent(dialogParent)
{
    remoteClient = new RemoteClient(nullptr, &SettingsCache::instance());

    retryTimer = new QTimer(this);
    retryTimer->setSingleShot(true);
    connect(retryTimer, &QTimer::timeout, this, &ConnectionController::onRetryTimer);

    clientThread = new QThread(this);
    remoteClient->moveToThread(clientThread);
    clientThread->start();

    wireClientSignals();
}

ConnectionController::~ConnectionController()
{
    remoteClient->deleteLater();
    clientThread->wait();
}

void ConnectionController::wireClientSignals()
{
    connect(remoteClient, &RemoteClient::connectionClosedEventReceived, this,
            &ConnectionController::onConnectionClosedEvent);

    connect(remoteClient, &RemoteClient::serverShutdownEventReceived, this,
            &ConnectionController::onServerShutdownEvent);

    connect(remoteClient, &RemoteClient::statusChanged, this, &ConnectionController::onStatusChanged);

    connect(remoteClient, &AbstractClient::pingStatsUpdated, this, &ConnectionController::pingStatsUpdated);

    connect(remoteClient, &RemoteClient::userInfoChanged, this, &ConnectionController::onUserInfoReceived,
            Qt::BlockingQueuedConnection);

    connect(remoteClient, &RemoteClient::loginError, this,
            [this](Response::ResponseCode r, QString rs, quint32 et, QList<QString> mf) {
                onLoginError(static_cast<int>(r), rs, et, mf);
            });

    connect(remoteClient, &RemoteClient::registerError, this,
            [this](Response::ResponseCode r, QString rs, quint32 et) { onRegisterError(static_cast<int>(r), rs, et); });

    connect(remoteClient, &RemoteClient::activateError, this, &ConnectionController::onActivateError);
    connect(remoteClient, &RemoteClient::socketError, this, &ConnectionController::onSocketError);
    connect(remoteClient, &RemoteClient::serverTimeout, this, &ConnectionController::onServerTimeout);
    connect(remoteClient, &RemoteClient::connectRequested, this, &ConnectionController::onTransportConnectRequested);
    connect(remoteClient, &RemoteClient::disconnectRequested, this,
            &ConnectionController::onTransportDisconnectRequested);

    connect(remoteClient, &RemoteClient::protocolVersionMismatch, this,
            &ConnectionController::onProtocolVersionMismatch);

    connect(remoteClient, &RemoteClient::registerAccepted, this, &ConnectionController::onRegisterAccepted);

    connect(remoteClient, &RemoteClient::registerAcceptedNeedsActivate, this,
            &ConnectionController::onRegisterAcceptedNeedsActivate);

    connect(remoteClient, &RemoteClient::activateAccepted, this, &ConnectionController::onActivateAccepted);

    connect(remoteClient, &RemoteClient::notifyUserAboutUpdate, this, &ConnectionController::onNotifyUserAboutUpdate);

    connect(remoteClient, &RemoteClient::sigForgotPasswordSuccess, this,
            &ConnectionController::onForgotPasswordSuccess);

    connect(remoteClient, &RemoteClient::sigForgotPasswordError, this, &ConnectionController::onForgotPasswordError);

    connect(remoteClient, &RemoteClient::sigPromptForForgotPasswordReset, this,
            &ConnectionController::onPromptForgotPasswordReset);

    connect(remoteClient, &RemoteClient::sigPromptForForgotPasswordChallenge, this,
            &ConnectionController::onPromptForgotPasswordChallenge);

    connect(remoteClient, &RemoteClient::sigPasswordVerifierReady, this,
            &ConnectionController::onPasswordVerifierReady);

    connect(remoteClient, &RemoteClient::sigPasswordChangeSuccess, this,
            &ConnectionController::onPasswordChangeSuccess);
    connect(remoteClient, &RemoteClient::sigPasswordChangeError, this, &ConnectionController::onPasswordChangeError);
}

void ConnectionController::connectToServer()
{
    dlgConnect = new DlgConnect(dialogParent);
    connect(dlgConnect, &DlgConnect::sigStartForgotPasswordRequest, this, &ConnectionController::forgotPasswordRequest);

    if (dlgConnect->exec()) {
        resetReconnectRun();
        pendingSaveName = dlgConnect->getSaveName();
        pendingSavePassword = dlgConnect->getSavePassword();
        reconnectTarget.host = dlgConnect->getHost();
        reconnectTarget.port = static_cast<quint16>(dlgConnect->getPort());
        reconnectTarget.userName = dlgConnect->getPlayerName();
        reconnectTarget.storedVerifier = dlgConnect->getStoredVerifier();
        remoteClient->setStoredVerifier(dlgConnect->getStoredVerifier());
        remoteClient->connectToServer(dlgConnect->getHost(), static_cast<unsigned int>(dlgConnect->getPort()),
                                      dlgConnect->getPlayerName(), dlgConnect->getPassword());
    }
}

void ConnectionController::onPasswordVerifierReady(const QString &verifier)
{
    if (pendingSavePassword) {
        SettingsCache::instance().servers().setServerPassword(pendingSaveName, verifier);
    }

    // The derived verifier is the only credential safe to replay; remember it so a
    // later drop can retry without the plaintext password.
    if (!verifier.isEmpty()) {
        reconnectTarget.storedVerifier = verifier;
    }
}

void ConnectionController::connectToServerDirect(const QString &host,
                                                 unsigned int port,
                                                 const QString &playerName,
                                                 const QString &password,
                                                 const QString &storedVerifier,
                                                 const QString &saveName,
                                                 bool savePassword)
{
    resetReconnectRun();
    pendingSaveName = saveName;
    pendingSavePassword = savePassword;
    reconnectTarget.host = host;
    reconnectTarget.port = static_cast<quint16>(port);
    reconnectTarget.userName = playerName;
    reconnectTarget.storedVerifier = storedVerifier;
    remoteClient->setStoredVerifier(storedVerifier);
    remoteClient->connectToServer(host, port, playerName, password);
}

void ConnectionController::disconnectFromServer()
{
    // A manual disconnect wins over an active retry run; finishDisconnect() tears
    // the session down exactly once.
    cancelReconnect();
    disconnectTransport();
}

bool ConnectionController::canReconnect() const
{
    return !reconnectTarget.host.isEmpty() && !reconnectTarget.userName.isEmpty() &&
           !reconnectTarget.storedVerifier.isEmpty();
}

QString ConnectionController::reconnectTargetLabel() const
{
    return QStringLiteral("%1:%2").arg(reconnectTarget.host).arg(reconnectTarget.port);
}

#ifdef WITH_GUI_TEST
void ConnectionController::startReconnectForTest(const QString &host, quint16 port)
{
    if (reconnectState != ReconnectState::Idle) {
        return;
    }

    reconnectTarget.host = host;
    reconnectTarget.port = port;
    reconnectTarget.userName = QStringLiteral("gui-test");
    reconnectTarget.storedVerifier = QStringLiteral("gui-test-verifier");
    startReconnect();
}
#endif

void ConnectionController::resetReconnectRun()
{
    retryTimer->stop();
    attemptInFlight = false;
    reconnectState = ReconnectState::Idle;
    reconnectAttempts = 0;
    disconnectHandled = false;
    finalizePending = false;
}

void ConnectionController::startReconnect()
{
    if (reconnectState == ReconnectState::Reconnecting) {
        return;
    }
    if (!canReconnect()) {
        finishDisconnect();
        return;
    }

    reconnectPolicy.begin();
    reconnectAttempts = 0;
    attemptInFlight = false;
    reconnectState = ReconnectState::Reconnecting;
    disconnectHandled = false;

    qCInfo(ConnectionControllerLog).noquote()
        << "Starting reconnect run to" << reconnectTarget.host << ":" << reconnectTarget.port;
    emit statusChanged(StatusConnecting);
    emit reconnectStateChanged(ReconnectState::Reconnecting, 0, 0);
    attemptReconnect();
}

void ConnectionController::attemptReconnect()
{
    if (reconnectPolicy.runExhausted(reconnectAttempts)) {
        exhaustReconnect();
        return;
    }

    ++reconnectAttempts;
    attemptInFlight = true;
    retryTimer->stop();

    qCInfo(ConnectionControllerLog).noquote()
        << "Reconnect attempt" << reconnectAttempts << "of" << ReconnectPolicy::MaxAttempts << "to"
        << reconnectTarget.host << ":" << reconnectTarget.port << "as" << reconnectTarget.userName;
    remoteClient->setStoredVerifier(reconnectTarget.storedVerifier);
    internalTransportRequest = true;
    remoteClient->connectToServer(reconnectTarget.host, reconnectTarget.port, reconnectTarget.userName, QString());
    internalTransportRequest = false;

    // The only timer armed during an attempt is the hard wall-clock deadline: an
    // attempt that hangs must not stretch the visible window past the budget.
    retryTimer->start(static_cast<int>(reconnectPolicy.remainingBudgetMs()));

    emit reconnectStateChanged(ReconnectState::Reconnecting, reconnectAttempts, 0);
}

void ConnectionController::scheduleRetry()
{
    attemptInFlight = false;

    if (reconnectPolicy.runExhausted(reconnectAttempts)) {
        exhaustReconnect();
        return;
    }

    const qint64 remaining = reconnectPolicy.remainingBudgetMs();
    if (remaining <= 0) {
        exhaustReconnect();
        return;
    }

    const int nextAttempt = reconnectAttempts + 1;
    const int delay = static_cast<int>(std::min<qint64>(reconnectPolicy.delayBeforeAttemptMs(nextAttempt), remaining));
    retryTimer->start(delay);
    emit reconnectStateChanged(ReconnectState::Reconnecting, reconnectAttempts, delay);
}

void ConnectionController::onRetryTimer()
{
    if (reconnectState != ReconnectState::Reconnecting) {
        return;
    }

    // A timer that fires while an attempt is in flight is the deadline timer.
    if (attemptInFlight) {
        exhaustReconnect();
        return;
    }

    if (reconnectPolicy.runExhausted(reconnectAttempts)) {
        exhaustReconnect();
        return;
    }

    attemptReconnect();
}

void ConnectionController::onReconnectSucceeded()
{
    retryTimer->stop();
    attemptInFlight = false;
    reconnectState = ReconnectState::Recovered;
    disconnectHandled = false;

    qCInfo(ConnectionControllerLog).noquote() << "Reconnected after" << reconnectAttempts << "attempt(s)";
    emit statusChanged(StatusLoggedIn);
    emit reconnectStateChanged(ReconnectState::Recovered, reconnectAttempts, 0);
    emit reconnected();
}

void ConnectionController::exhaustReconnect()
{
    retryTimer->stop();
    if (attemptInFlight) {
        attemptInFlight = false;
        disconnectTransport();
    }

    qCWarning(ConnectionControllerLog).noquote() << "Reconnect gave up after" << reconnectAttempts << "attempt(s)";
    reconnectState = ReconnectState::Exhausted;
    emit reconnectStateChanged(ReconnectState::Exhausted, reconnectAttempts, 0);
    finishDisconnect();

    // Today's fallback: the login dialog, now without a critical box for a drop
    // that was expected.
    connectToServer();
}

void ConnectionController::abortReconnect()
{
    if (reconnectState != ReconnectState::Reconnecting) {
        return;
    }

    retryTimer->stop();
    if (attemptInFlight) {
        attemptInFlight = false;
        disconnectTransport();
    }

    qCInfo(ConnectionControllerLog).noquote()
        << "Reconnect stopped by a non-retryable cause after" << reconnectAttempts << "attempt(s)";
    reconnectState = ReconnectState::Exhausted;
    emit reconnectStateChanged(ReconnectState::Exhausted, reconnectAttempts, 0);
    finishDisconnect();
}

void ConnectionController::cancelReconnect()
{
    if (reconnectState != ReconnectState::Reconnecting) {
        return;
    }

    retryTimer->stop();
    if (attemptInFlight) {
        attemptInFlight = false;
        disconnectTransport();
    }

    qCInfo(ConnectionControllerLog).noquote() << "Reconnect cancelled after" << reconnectAttempts << "attempt(s)";
    reconnectState = ReconnectState::Cancelled;
    emit reconnectStateChanged(ReconnectState::Cancelled, reconnectAttempts, 0);
    finishDisconnect();
}

void ConnectionController::finalizeDisconnect()
{
    finalizePending = false;

    if (reconnectState == ReconnectState::Reconnecting) {
        return;
    }

    // A new connect can start while this call is queued; the drop it belonged to
    // is already superseded.
    if (remoteClient->getStatus() != StatusDisconnected) {
        return;
    }

    finishDisconnect();
}

void ConnectionController::finishDisconnect()
{
    if (reconnectState == ReconnectState::Reconnecting) {
        return;
    }
    if (disconnectHandled) {
        return;
    }

    disconnectHandled = true;
    tabsStarted = false;
    reconnectState = ReconnectState::Idle;

    emit statusChanged(StatusDisconnected);
    emit tabSupervisorStopRequested();
}

void ConnectionController::disconnectTransport()
{
    internalTransportRequest = true;
    remoteClient->disconnectFromServer();
    internalTransportRequest = false;
}

void ConnectionController::onTransportConnectRequested()
{
    // A connect the run did not start supersedes it. It also supersedes an idle
    // but established session: without tearing that session down here,
    // finalizeDisconnect() can find the new connect already in StatusConnecting,
    // skip its own teardown, and leave tabsStarted set so the new login never
    // starts its tabs.
    if (internalTransportRequest || (reconnectState != ReconnectState::Reconnecting && !tabsStarted)) {
        return;
    }

    // The stale session's tabs go now so the new login starts them fresh; the
    // caller's connect proceeds.
    retryTimer->stop();
    attemptInFlight = false;
    reconnectAttempts = 0;
    reconnectState = ReconnectState::Idle;
    emit reconnectStateChanged(ReconnectState::Idle, 0, 0);
    finishDisconnect();
}

void ConnectionController::onTransportDisconnectRequested()
{
    if (internalTransportRequest || reconnectState != ReconnectState::Reconnecting) {
        return;
    }

    cancelReconnect();
}

void ConnectionController::registerToServer()
{
    DlgRegister dlg(dialogParent);
    if (dlg.exec()) {
        remoteClient->registerToServer(dlg.getHost(), static_cast<unsigned int>(dlg.getPort()), dlg.getPlayerName(),
                                       dlg.getPassword(), dlg.getEmail(), dlg.getCountry(), dlg.getRealName());
    }
}

void ConnectionController::forgotPasswordRequest()
{
    DlgForgotPasswordRequest dlg(dialogParent);
    if (dlg.exec()) {
        remoteClient->requestForgotPasswordToServer(dlg.getHost(), static_cast<unsigned int>(dlg.getPort()),
                                                    dlg.getPlayerName());
    }
}

void ConnectionController::onConnectionClosedEvent(const Event_ConnectionClosed &event)
{
    // A kick, ban or shutdown is not retryable: stop any retry run first so the
    // dialog below is the only thing the user sees.
    abortReconnect();
    remoteClient->disconnectFromServer();

    QString reasonStr;
    switch (event.reason()) {
        case Event_ConnectionClosed::USER_LIMIT_REACHED: {
            reasonStr = tr("The server has reached its maximum user capacity, please check back later.");
            break;
        }
        case Event_ConnectionClosed::TOO_MANY_CONNECTIONS: {
            reasonStr = tr("There are too many concurrent connections from your address.");
            break;
        }
        case Event_ConnectionClosed::BANNED: {
            reasonStr = tr("Banned by moderator");
            if (event.has_end_time()) {
                reasonStr.append(
                    "\n" + tr("Expected end time: %1").arg(QDateTime::fromSecsSinceEpoch(event.end_time()).toString()));
            } else {
                reasonStr.append("\n" + tr("This ban lasts indefinitely."));
            }
            if (event.has_reason_str()) {
                reasonStr.append("\n\n" + QString::fromStdString(event.reason_str()));
            }
            break;
        }
        case Event_ConnectionClosed::SERVER_SHUTDOWN: {
            reasonStr = tr("Scheduled server shutdown.");
            break;
        }
        case Event_ConnectionClosed::USERNAMEINVALID: {
            reasonStr = tr("Invalid username.");
            break;
        }
        case Event_ConnectionClosed::LOGGEDINELSEWERE: {
            reasonStr = tr("You have been logged out due to logging in at another location.");
            break;
        }
        default:
            reasonStr = QString::fromStdString(event.reason_str());
    }

    QMessageBox::critical(dialogParent, tr("Connection closed"),
                          tr("The server has terminated your connection.\nReason: %1").arg(reasonStr));
}

void ConnectionController::onServerShutdownEvent(const Event_ServerShutdown &event)
{
    serverShutdownMessageBox.setInformativeText(tr("The server is going to be restarted in %n minute(s).\nAll running "
                                                   "games will be lost.\nReason for shutdown: %1",
                                                   "", event.minutes())
                                                    .arg(QString::fromStdString(event.reason())));
    serverShutdownMessageBox.setIconPixmap(themePixmap(QStringLiteral("cockatrice")).scaled(64, 64));
    serverShutdownMessageBox.setText(tr("Scheduled server shutdown"));
    serverShutdownMessageBox.setWindowModality(Qt::ApplicationModal);
    serverShutdownMessageBox.setVisible(true);
}

void ConnectionController::onStatusChanged(ClientStatus status)
{
    if (reconnectState == ReconnectState::Reconnecting) {
        if (status == StatusLoggedIn) {
            onReconnectSucceeded();
            return;
        }

        // Coalesce the intermediate Connecting/Disconnected of every attempt: the
        // banner owns the visible state and MainWindow must not see a drop per try.
        updateWindowTitle();
        return;
    }

    if (status == StatusDisconnected) {
        // A cause signal from the same drop (socket error, liveness timeout, close
        // event) is queued behind this one. Decide after it has been delivered, so
        // a retryable drop starts a run instead of tearing the tabs down.
        if (!finalizePending) {
            finalizePending = true;
            QMetaObject::invokeMethod(this, &ConnectionController::finalizeDisconnect, Qt::QueuedConnection);
        }
        updateWindowTitle();
        return;
    }

    if (status == StatusLoggedIn) {
        // A fresh login starts a new disconnect cycle.
        reconnectState = ReconnectState::Idle;
        reconnectAttempts = 0;
        disconnectHandled = false;
    }

    updateWindowTitle();
    emit statusChanged(status);
}

void ConnectionController::onUserInfoReceived(const ServerInfo_User &info)
{
    // TabSupervisor::start() resets the tab menus and would run again on every
    // reconnect; a recovery refreshes the existing tabs instead.
    if (tabsStarted) {
        return;
    }

    tabsStarted = true;
    emit tabSupervisorStartRequested(info);
}

void ConnectionController::onLoginError(int r,
                                        QString reasonStr,
                                        quint32 endTime,
                                        const QList<QString> &missingFeatures)
{
    // Retrying a rejected login is pointless: end the run before any dialog.
    abortReconnect();

    switch (static_cast<Response::ResponseCode>(r)) {
        case Response::RespClientUpdateRequired: {
            QMessageBox msgBox(dialogParent);
            msgBox.setIcon(QMessageBox::Critical);
            msgBox.setWindowTitle(tr("Failed Login"));

            if (missingFeatures.isEmpty()) {
                // Without a feature list this is either a login the client stopped itself or a
                // strict server asking for a password; the reason string already says which and
                // what to do. No client update can fix any of those causes, so show it instead of
                // the update advice.
                msgBox.setText(reasonStr.isEmpty() ? tr("The login did not complete.") : reasonStr);
            } else {
                QString formatted = tr("Missing Features:");
                for (const QString &feature : missingFeatures) {
                    formatted.append(QString("\n     %1 ").arg(QChar(0x2022)) + feature);
                }

                msgBox.setText(tr("Your client seems to be missing features this server requires for connection.") +
                               "\n\n" + tr("To update your client, go to 'Help -> Check for Client Updates'."));
                msgBox.setDetailedText(formatted);
            }

            msgBox.exec();
            break;
        }

        case Response::RespTooManyRequests: {
            QString bannedStr = endTime ? tr("Too many login attempts. Try again after %1.")
                                              .arg(QDateTime::fromSecsSinceEpoch(endTime).toString())
                                        : tr("Too many login attempts. Please try again later.");
            if (!reasonStr.isEmpty()) {
                bannedStr.append("\n\n" + reasonStr);
            }
            QMessageBox::critical(dialogParent, tr("Error"), bannedStr);
            break;
        }

        case Response::RespWrongPassword: {
            QMessageBox::critical(dialogParent, tr("Error"),
                                  tr("Incorrect username or password. "
                                     "Please check your authentication information and try again."));
            break;
        }

        case Response::RespWouldOverwriteOldSession: {
            QMessageBox::critical(dialogParent, tr("Error"),
                                  tr("There is already an active session using this user name.\n"
                                     "Please close that session first and re-login."));
            break;
        }

        case Response::RespUserIsBanned: {
            QString bannedStr =
                endTime ? tr("You are banned until %1.").arg(QDateTime::fromSecsSinceEpoch(endTime).toString())
                        : tr("You are banned indefinitely.");
            if (!reasonStr.isEmpty()) {
                bannedStr.append("\n\n" + reasonStr);
            }
            QMessageBox::critical(dialogParent, tr("Error"), bannedStr);
            break;
        }

        case Response::RespUsernameInvalid: {
            QMessageBox::critical(dialogParent, tr("Error"), extractInvalidUsernameMessage(reasonStr));
            break;
        }

        case Response::RespRegistrationRequired: {
            if (QtUtils::confirm(dialogParent, tr("Error"),
                                 tr("This server requires user registration. Do you want to register now?"))) {
                registerToServer();
            }
            return; // don't re-prompt connect
        }

        case Response::RespClientIdRequired: {
            QMessageBox::critical(dialogParent, tr("Error"),
                                  tr("This server requires client IDs. Your client is either failing to generate an "
                                     "ID or you are running a modified client.\n"
                                     "Please close and reopen your client to try again."));
            break;
        }

        case Response::RespContextError: {
            QMessageBox::critical(dialogParent, tr("Error"),
                                  tr("An internal error has occurred, please close and reopen Cockatrice before "
                                     "trying again.\nIf the error persists, ensure you are running the latest "
                                     "version of the software and if needed contact the software developers."));
            break;
        }

        case Response::RespAccountNotActivated: {
            bool ok = false;
            QString token =
                getTextWithMax(dialogParent, tr("Account activation"),
                               tr("Your account has not been activated yet.\n"
                                  "You need to provide the activation token received in the activation email."),
                               QLineEdit::Normal, QString(), &ok);

            if (ok && !token.isEmpty()) {
                remoteClient->activateToServer(token);
                return;
            }
            remoteClient->disconnectFromServer();
            return;
        }

        case Response::RespPasswordChangeRequired: {
            // The credentials were right, but the account may not be used until a new password
            // is chosen. Let the user complete the change here: sending them off to "ask the
            // administrator for your temporary password" sends them in circles, since they just
            // logged in with it and the session ends without a way to comply.
            DlgEditPassword dlg(dialogParent);
            dlg.setWindowTitle(tr("Password Change Required"));
            if (dlg.exec()) {
                remoteClient->changePasswordToServer(dlg.getOldPassword(), dlg.getNewPassword());
                return; // onPasswordChangeSuccess/onPasswordChangeError decides the next step
            }
            remoteClient->disconnectFromServer();
            return;
        }

        case Response::RespServerFull: {
            QMessageBox::critical(dialogParent, tr("Server Full"),
                                  tr("The server has reached its maximum user capacity, please check back later."));
            break;
        }

        default: {
            QMessageBox::critical(dialogParent, tr("Error"),
                                  tr("Unknown login error: %1").arg(r) +
                                      tr("\nThis usually means that your client version is out of date, and the server "
                                         "sent a reply your client doesn't understand."));
            break;
        }
    }

    // Re-open the connect dialog after any handled error
    connectToServer();
}

void ConnectionController::onRegisterError(int r, QString reasonStr, quint32 endTime)
{
    switch (static_cast<Response::ResponseCode>(r)) {
        case Response::RespRegistrationDisabled: {
            QMessageBox::critical(dialogParent, tr("Registration denied"),
                                  tr("Registration is currently disabled on this server"));
            break;
        }
        case Response::RespUserAlreadyExists: {
            QMessageBox::critical(dialogParent, tr("Registration denied"),
                                  tr("There is already an existing account with the same user name."));
            break;
        }
        case Response::RespEmailRequiredToRegister: {
            QMessageBox::critical(dialogParent, tr("Registration denied"),
                                  tr("It's mandatory to specify a valid email address when registering."));
            break;
        }
        case Response::RespEmailBlackListed: {
            if (reasonStr.isEmpty()) {
                reasonStr =
                    "The email address provider used during registration has been blocked from use on this server.";
            }
            QMessageBox::critical(dialogParent, tr("Registration denied"), reasonStr);
            break;
        }
        case Response::RespTooManyRequests: {
            QString deniedStr =
                endTime ? tr("Too many registration attempts. Try again after %1.")
                              .arg(QDateTime::fromSecsSinceEpoch(endTime).toString())
                        : tr("It appears you are attempting to register a new account on this server yet you "
                             "already have an account registered with the email provided. This server "
                             "restricts the number of accounts a user can register per address. Please "
                             "contact the server operator for further assistance or to obtain your "
                             "credential information.");
            QMessageBox::critical(dialogParent, tr("Registration denied"), deniedStr);
            break;
        }
        case Response::RespPasswordTooShort: {
            QMessageBox::critical(dialogParent, tr("Registration denied"), tr("Password too short."));
            break;
        }
        case Response::RespUserIsBanned: {
            QString bannedStr =
                endTime ? tr("You are banned until %1.").arg(QDateTime::fromSecsSinceEpoch(endTime).toString())
                        : tr("You are banned indefinitely.");
            if (!reasonStr.isEmpty()) {
                bannedStr.append("\n\n" + reasonStr);
            }
            QMessageBox::critical(dialogParent, tr("Error"), bannedStr);
            break;
        }
        case Response::RespUsernameInvalid: {
            QMessageBox::critical(dialogParent, tr("Error"), extractInvalidUsernameMessage(reasonStr));
            break;
        }
        case Response::RespRegistrationFailed: {
            QMessageBox::critical(dialogParent, tr("Error"),
                                  tr("Registration failed for a technical problem on the server."));
            break;
        }
        case Response::RespNotConnected: {
            QMessageBox::critical(dialogParent, tr("Error"), tr("The connection to the server has been lost."));
            break;
        }
        default: {
            QMessageBox::critical(dialogParent, tr("Error"),
                                  tr("Unknown registration error: %1").arg(r) +
                                      tr("\nThis usually means that your client version is out of date, and the server "
                                         "sent a reply your client doesn't understand."));
            break;
        }
    }

    registerToServer();
}

void ConnectionController::onActivateError()
{
    QMessageBox::critical(dialogParent, tr("Error"), tr("Account activation failed"));
    remoteClient->disconnectFromServer();
    connectToServer();
}

void ConnectionController::onSocketError(const QString &errorStr, QAbstractSocket::SocketError)
{
    // A drop during a retry run is just another failed attempt. An error that
    // arrives while the next attempt is still being delayed is stale.
    if (reconnectState == ReconnectState::Reconnecting) {
        if (attemptInFlight) {
            scheduleRetry();
        }
        return;
    }

    // A normal close (RemoteHostClosedError) or any other transport error on an
    // established session is expected: try again silently, no critical box.
    if (tabsStarted && canReconnect()) {
        startReconnect();
        return;
    }

    if (tabsStarted) {
        // No stored verifier means there is no safe credential to replay.
        finishDisconnect();
        connectToServer();
        return;
    }

    QMessageBox::critical(dialogParent, tr("Error"), tr("Socket error: %1").arg(errorStr));
    connectToServer();
}

void ConnectionController::onServerTimeout()
{
    if (reconnectState == ReconnectState::Reconnecting) {
        if (attemptInFlight) {
            scheduleRetry();
        }
        return;
    }

    if (tabsStarted && canReconnect()) {
        startReconnect();
        return;
    }

    if (tabsStarted) {
        finishDisconnect();
        connectToServer();
        return;
    }

    QMessageBox::critical(dialogParent, tr("Error"), tr("Server timeout"));
    connectToServer();
}

void ConnectionController::onProtocolVersionMismatch(int localVersion, int remoteVersion)
{
    abortReconnect();

    if (localVersion > remoteVersion) {
        QMessageBox::critical(dialogParent, tr("Error"),
                              tr("You are trying to connect to an obsolete server. Please downgrade your Cockatrice "
                                 "version or connect to a suitable server.\n"
                                 "Local version is %1, remote version is %2.")
                                  .arg(localVersion)
                                  .arg(remoteVersion));
    } else {
        QMessageBox::critical(dialogParent, tr("Error"),
                              tr("Your Cockatrice client is obsolete. Please update your Cockatrice version.\n"
                                 "Local version is %1, remote version is %2.")
                                  .arg(localVersion)
                                  .arg(remoteVersion));
    }
}

void ConnectionController::onRegisterAccepted()
{
    QMessageBox::information(dialogParent, tr("Success"), tr("Registration accepted.\nWill now login."));
}

void ConnectionController::onRegisterAcceptedNeedsActivate()
{
    // Server will send activation email; nothing to display here.
}

void ConnectionController::onActivateAccepted()
{
    QMessageBox::information(dialogParent, tr("Success"), tr("Account activation accepted.\nWill now login."));
}

void ConnectionController::onNotifyUserAboutUpdate()
{
    QMessageBox::information(
        dialogParent, tr("Information"),
        tr("This server supports additional features that your client doesn't have.\n"
           "This is most likely not a problem, but this message might mean there is a new version of "
           "Cockatrice available or this server is running a custom or pre-release version.\n\n"
           "To update your client, go to Help -> Check for Updates."));
}

void ConnectionController::onPasswordChangeSuccess()
{
    // The credential saved for this profile is stale now: drop it so the next login asks for
    // the new password instead of replaying the old verifier.
    if (!pendingSaveName.isEmpty()) {
        SettingsCache::instance().servers().setServerPassword(pendingSaveName, "");
    }

    QMessageBox::information(dialogParent, tr("Password Changed"),
                             tr("Your password has been changed. Please log in again with your new password."));
    remoteClient->disconnectFromServer();
    connectToServer();
}

void ConnectionController::onPasswordChangeError(int responseCode)
{
    QString reason;
    switch (static_cast<Response::ResponseCode>(responseCode)) {
        case Response::RespWrongPassword:
            reason = tr("The current password is incorrect.");
            break;
        case Response::RespPasswordTooShort:
            reason = tr("The new password is too short.");
            break;
        case Response::RespClientUpdateRequired:
            reason = tr("The server does not accept the new password format.");
            break;
        default:
            reason = tr("The password could not be changed (error %1).").arg(responseCode);
            break;
    }

    QMessageBox::critical(dialogParent, tr("Password Change Failed"), reason);
    remoteClient->disconnectFromServer();
    connectToServer();
}

void ConnectionController::onForgotPasswordSuccess()
{
    QMessageBox::information(
        dialogParent, tr("Reset Password"),
        tr("Your password has been reset successfully, you can now log in using the new credentials."));
    SettingsCache::instance().servers().setFPHostName("");
    SettingsCache::instance().servers().setFPPort("");
    SettingsCache::instance().servers().setFPPlayerName("");
}

void ConnectionController::onForgotPasswordError(int responseCode)
{
    // Rate limiting is retryable, so it must not clear the prefill.
    bool keepPrefill = false;
    QString message;
    switch (static_cast<Response::ResponseCode>(responseCode)) {
        case Response::RespTooManyRequests:
            // Retryable: keep the host/port/user prefill so the user can try again. The window
            // is server-configured (an hour by default), so do not promise a shorter wait.
            keepPrefill = true;
            message = tr("Too many password reset attempts from your address. Please wait before "
                         "requesting a new reset.");
            break;
        case Response::RespFunctionNotAllowed:
            // Also returned for an unknown user, a banned user, and an expired token or
            // challenge, so the message must not claim a single cause.
            message = tr("The server did not accept the reset request. Check the user name, or contact "
                         "the server operator to reset your password.");
            break;
        default:
            message = tr("Failed to reset user account password, please contact the server operator to reset your "
                         "password.");
            break;
    }

    QMessageBox::warning(dialogParent, tr("Reset Password"), message);

    if (!keepPrefill) {
        SettingsCache::instance().servers().setFPHostName("");
        SettingsCache::instance().servers().setFPPort("");
        SettingsCache::instance().servers().setFPPlayerName("");
    }
}

void ConnectionController::onPromptForgotPasswordReset()
{
    QMessageBox::information(dialogParent, tr("Reset Password"),
                             tr("Activation request received, please check your email for an activation token."));
    DlgForgotPasswordReset dlg(dialogParent);
    if (dlg.exec()) {
        remoteClient->submitForgotPasswordResetToServer(dlg.getHost(), static_cast<unsigned int>(dlg.getPort()),
                                                        dlg.getPlayerName(), dlg.getToken(), dlg.getPassword());
    }
}

void ConnectionController::onPromptForgotPasswordChallenge()
{
    DlgForgotPasswordChallenge dlg(dialogParent);
    if (dlg.exec()) {
        remoteClient->submitForgotPasswordChallengeToServer(dlg.getHost(), static_cast<unsigned int>(dlg.getPort()),
                                                            dlg.getPlayerName(), dlg.getEmail());
    }
}

void ConnectionController::updateWindowTitle()
{
    const QString appName = QStringLiteral("Cockatrice");
    QString title;

    switch (remoteClient->getStatus()) {
        case StatusConnecting: {
            title = appName + " - " + tr("Connecting to %1...").arg(remoteClient->peerName());
            break;
        }
        case StatusRegistering: {
            title = appName + " - " +
                    tr("Registering to %1 as %2...").arg(remoteClient->peerName()).arg(remoteClient->getUserName());
            break;
        }
        case StatusDisconnected: {
            title = appName + " - " + tr("Disconnected");
            break;
        }
        case StatusLoggingIn: {
            title = appName + " - " + tr("Connected, logging in at %1").arg(remoteClient->peerName());
            break;
        }
        case StatusLoggedIn: {
            title = remoteClient->getUserName() + "@" + remoteClient->peerName();
            break;
        }
        case StatusRequestingForgotPassword:
        case StatusSubmitForgotPasswordChallenge:
        case StatusSubmitForgotPasswordReset:
            title = appName + " - " +
                    tr("Requesting forgotten password to %1 as %2...")
                        .arg(remoteClient->peerName())
                        .arg(remoteClient->getUserName());
            break;
        default:
            title = appName;
    }

    emit windowTitleChanged(title);
}

// static
QString ConnectionController::extractInvalidUsernameMessage(QString &in)
{
    QString out = tr("Invalid username.") + "<br/>";
    QStringList rules = in.split(QChar('|'));

    if (rules.size() == 7 || rules.size() == 9) {
        out += tr("Your username must respect these rules:") + "<ul>";

        out += "<li>" + tr("is %1 - %2 characters long").arg(rules.at(0)).arg(rules.at(1)) + "</li>";
        out += "<li>" + tr("can %1 contain lowercase characters").arg((rules.at(2).toInt() > 0) ? "" : tr("NOT")) +
               "</li>";
        out += "<li>" + tr("can %1 contain uppercase characters").arg((rules.at(3).toInt() > 0) ? "" : tr("NOT")) +
               "</li>";
        out +=
            "<li>" + tr("can %1 contain numeric characters").arg((rules.at(4).toInt() > 0) ? "" : tr("NOT")) + "</li>";

        if (rules.at(6).size() > 0) {
            out += "<li>" + tr("can contain the following punctuation: %1").arg(rules.at(6).toHtmlEscaped()) + "</li>";
        }

        out += "<li>" +
               tr("first character can %1 be a punctuation mark").arg((rules.at(5).toInt() > 0) ? "" : tr("NOT")) +
               "</li>";

        if (rules.size() == 9) {
            if (rules.at(7).size() > 0) {
                QString words = rules.at(7).toHtmlEscaped();
                if (words.startsWith("\n")) {
                    out += tr("no unacceptable language as specified by these server rules:",
                              "note that the following lines will not be translated");
                    for (QString &line : words.split("\n", Qt::SkipEmptyParts)) {
                        out += "<li>" + line + "</li>";
                    }
                } else {
                    out += "<li>" + tr("can not contain any of the following words: %1").arg(words) + "</li>";
                }
            }

            if (rules.at(8).size() > 0) {
                out += "<li>" +
                       tr("can not match any of the following expressions: %1").arg(rules.at(8).toHtmlEscaped()) +
                       "</li>";
            }
        }

        out += "</ul>";
    } else {
        out += tr("You may only use A-Z, a-z, 0-9, _, ., and - in your username.");
    }

    return out;
}