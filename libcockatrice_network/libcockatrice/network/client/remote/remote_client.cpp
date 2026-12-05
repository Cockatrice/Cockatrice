#include "remote_client.h"

#include "abstract_client.h"
#include "libcockatrice/protocol/pb/commands.pb.h"
#include "libcockatrice/protocol/pb/serverinfo_user.pb.h"
#include "version_string.h"

#include <QCryptographicHash>
#include <QDebug>
#include <QHostAddress>
#include <QHostInfo>
#include <QList>
#include <QMap>
#include <QMessageLogger>
#include <QMutableMapIterator>
#include <QSharedPointer>
#include <QStringList>
#include <QThread>
#include <QTimer>
#include <QUrl>
#include <QWebSocket>
#include <QWebSocketProtocol>
#include <QtGlobal>
#include <google/protobuf/stubs/common.h>
#include <libcockatrice/interfaces/interface_network_settings_provider.h>
#include <libcockatrice/protocol/debug_pb_message.h>
#include <libcockatrice/protocol/pb/event_connection_closed.pb.h>
#include <libcockatrice/protocol/pb/event_server_identification.pb.h>
#include <libcockatrice/protocol/pb/response_forgotpasswordrequest.pb.h>
#include <libcockatrice/protocol/pb/response_login.pb.h>
#include <libcockatrice/protocol/pb/response_password_salt.pb.h>
#include <libcockatrice/protocol/pb/response_register.pb.h>
#include <libcockatrice/protocol/pb/server_message.pb.h>
#include <libcockatrice/protocol/pb/session_commands.pb.h>
#include <libcockatrice/protocol/pending_command.h>
#include <libcockatrice/utility/passwordhasher.h>
#include <string>

class Event_ConnectionClosed;
class QObject;

static const unsigned int protocolVersion = 14;

// Explanations for logins that do not complete but carry no missing-feature list: the
// ones RemoteClient stops itself, plus a strict server asking for a password. They all
// travel with RespClientUpdateRequired and are shown by the same dialog, so their wording
// is kept together here and adjusted as a set. The context has to stay "RemoteClient" for
// the tr() calls at the use sites to find the translations.
namespace
{
// The server warns that this account still uses the legacy password hash while this client
// holds a scrypt verifier. Sending the verifier would downgrade the proof, so the client
// stops; the login only succeeds after the saved verifier is gone and the user types the
// password, which also upgrades the account. Unticking "Save password" drops the verifier
// for the next connection.
constexpr const char *const LOGIN_ABORT_AUTH_DOWNGRADE = QT_TRANSLATE_NOOP(
    "RemoteClient",
    "The server still uses an old password format for this account, so the saved login on this computer cannot be "
    "used. Untick 'Save password' in the Connect window and log in with your password.");
// The account is still on the legacy hash and only the plaintext password can produce it.
constexpr const char *const LOGIN_ABORT_PASSWORD_REQUIRED =
    QT_TRANSLATE_NOOP("RemoteClient",
                      "This account still uses an old password format. Type your password in the Connect window and "
                      "log in; the account is upgraded automatically.");
// Rejected by PasswordHasher::costParamsAreSane, either for being weak or for being too
// expensive for this client. Nothing on the client side can fix it.
constexpr const char *const LOGIN_ABORT_UNSAFE_SCRYPT_PARAMS =
    QT_TRANSLATE_NOOP("RemoteClient",
                      "The server asked for password settings that Cockatrice will not accept because they are too "
                      "weak or too demanding. The login was stopped; only the server's staff can change this.");
// Scrypt derivation failed locally: a device resource problem, or server parameters this
// client cannot satisfy.
constexpr const char *const LOGIN_ABORT_VERIFIER_NOT_DERIVED =
    QT_TRANSLATE_NOOP("RemoteClient",
                      "Cockatrice could not prepare your password for this login. Try again; if it keeps happening, "
                      "the server's password settings may be too demanding for this version of Cockatrice.");
constexpr const char *const LOGIN_ABORT_STORED_VERIFIER_UNUSABLE =
    QT_TRANSLATE_NOOP("RemoteClient",
                      "The saved login for this account cannot be used. Type your password in the Connect window; if "
                      "'Save password' is ticked, a new saved login is created after you log in.");
constexpr const char *const LOGIN_ABORT_PASSWORD_MISSING =
    QT_TRANSLATE_NOOP("RemoteClient",
                      "This server requires your password to log in. Type it in the Connect window and try again.");

/**
 * @brief Stable, log-only slug for the reason a server gave when closing a session.
 *
 * The numeric protobuf value is useless in a support log and the user-facing text
 * is translated, so diagnostics get their own untranslated names.
 */
const char *connectionCloseReasonName(Event_ConnectionClosed::CloseReason reason)
{
    switch (reason) {
        case Event_ConnectionClosed::OTHER:
            return "other";
        case Event_ConnectionClosed::SERVER_SHUTDOWN:
            return "server_shutdown";
        case Event_ConnectionClosed::TOO_MANY_CONNECTIONS:
            return "too_many_connections";
        case Event_ConnectionClosed::BANNED:
            return "banned";
        case Event_ConnectionClosed::USERNAMEINVALID:
            return "username_invalid";
        case Event_ConnectionClosed::USER_LIMIT_REACHED:
            return "user_limit_reached";
        case Event_ConnectionClosed::DEMOTED:
            return "demoted";
        case Event_ConnectionClosed::LOGGEDINELSEWERE:
            return "logged_in_elsewhere";
    }
    return "unknown";
}
} // namespace

RemoteClient::RemoteClient(QObject *parent, INetworkSettingsProvider *_networkSettingsProvider)
    : AbstractClient(parent), networkSettingsProvider(_networkSettingsProvider), messageInProgress(false),
      handshakeStarted(false), usingWebSocket(false), messageLength(0), hashedPassword(), passwordNeedsMigration(false)
{

    clearNewClientFeatures();
    // Liveness and per-command limits are independent and both configured in seconds: a
    // stalled command must not shorten the tolerance for a connection that is merely quiet.
    livenessTimeoutMs = networkSettingsProvider->getLivenessTimeout() * 1000;
    commandTimeoutMs = networkSettingsProvider->getCommandTimeout() * 1000;
    int keepalive = networkSettingsProvider->getKeepAlive();
    timer = new QTimer(this);
    timer->setInterval(keepalive * 1000);
    connect(timer, &QTimer::timeout, this, &RemoteClient::ping);

    socket = new QTcpSocket(this);
    socket->setSocketOption(QAbstractSocket::LowDelayOption, 1);
    connect(socket, &QTcpSocket::connected, this, &RemoteClient::slotConnected);
    connect(socket, &QTcpSocket::readyRead, this, &RemoteClient::readData);

    connect(socket, &QTcpSocket::errorOccurred, this, &RemoteClient::slotSocketError);

    websocket = new QWebSocket(QString(), QWebSocketProtocol::VersionLatest, this);
    connect(websocket, &QWebSocket::binaryMessageReceived, this, &RemoteClient::websocketMessageReceived);
    connect(websocket, &QWebSocket::connected, this, &RemoteClient::slotConnected);

#if (QT_VERSION >= QT_VERSION_CHECK(6, 5, 0))
    connect(websocket, &QWebSocket::errorOccurred, this, &RemoteClient::slotWebSocketError);
#else
    connect(websocket, qOverload<QAbstractSocket::SocketError>(&QWebSocket::error), this,
            &RemoteClient::slotWebSocketError);
#endif

    connect(this, &RemoteClient::serverIdentificationEventReceived, this,
            &RemoteClient::processServerIdentificationEvent);
    connect(this, &RemoteClient::connectionClosedEventReceived, this, &RemoteClient::processConnectionClosedEvent);
    connect(this, &RemoteClient::sigConnectToServer, this, &RemoteClient::doConnectToServer);
    connect(this, &RemoteClient::sigDisconnectFromServer, this, &RemoteClient::doDisconnectFromServer);
    connect(this, &RemoteClient::sigRegisterToServer, this, &RemoteClient::doRegisterToServer);
    connect(this, &RemoteClient::sigActivateToServer, this, &RemoteClient::doActivateToServer);
    connect(this, &RemoteClient::sigRequestForgotPasswordToServer, this,
            &RemoteClient::doRequestForgotPasswordToServer);
    connect(this, &RemoteClient::sigSubmitForgotPasswordResetToServer, this,
            &RemoteClient::doSubmitForgotPasswordResetToServer);
    connect(this, &RemoteClient::sigSubmitForgotPasswordChallengeToServer, this,
            &RemoteClient::doSubmitForgotPasswordChallengeToServer);
    connect(this, &RemoteClient::sigChangePasswordToServer, this, &RemoteClient::doChangePasswordToServer);
}

RemoteClient::~RemoteClient()
{
    doDisconnectFromServer();
    thread()->quit();
}

void RemoteClient::slotSocketError(QAbstractSocket::SocketError error)
{
    const QString errorString = socket->errorString();
    qCWarning(RemoteClientLog).noquote() << "Server connection error:" << errorString
                                         << "| code:" << static_cast<int>(error) << "| peer:" << socket->peerName()
                                         << ":" << socket->peerPort() << "| ms since data:" << msSinceLastData()
                                         << "| status:" << static_cast<int>(getStatus());
    doDisconnectFromServer();
    emit socketError(errorString, error);
}

void RemoteClient::slotWebSocketError(QAbstractSocket::SocketError error)
{
    const QString errorString = websocket->errorString();
    if (getStatus() != ClientStatus::StatusDisconnected) {
        qCWarning(RemoteClientLog).noquote()
            << "Server connection error:" << errorString << "| code:" << static_cast<int>(error)
            << "| peer:" << websocket->peerName() << ":" << websocket->peerPort()
            << "| ms since data:" << msSinceLastData() << "| status:" << static_cast<int>(getStatus());
        doDisconnectFromServer();
        emit socketError(errorString, error);
    }
}

void RemoteClient::slotConnected()
{
    qCInfo(RemoteClientLog).noquote() << QStringLiteral("Server transport connected | keepalive interval: %1 ms | "
                                                        "liveness timeout: %2 s | command timeout: %3 s")
                                             .arg(timer->interval())
                                             .arg(livenessTimeoutMs / 1000)
                                             .arg(commandTimeoutMs / 1000);
    // Liveness is measured from the last inbound byte, so the clock restarts with the
    // transport instead of inheriting the previous connection's idle time.
    sinceLastData.start();
    timer->start();

    if (!usingWebSocket) {
        // dirty hack to be compatible with v14 server
        sendCommandContainer(CommandContainer());
        getNewCmdId();
        // end of hack
    }
}

void RemoteClient::processServerIdentificationEvent(const Event_ServerIdentification &event)
{
    // Identification arrives before login, including when protocol versions differ.
    // Quote the server-supplied strings in the log and limit their size.
    const QString serverName = QString::fromStdString(event.server_name()).left(256);
    const QString serverVersion = QString::fromStdString(event.server_version()).left(256);
    qCInfo(RemoteClientLog) << "Server identification:" << serverName << "version" << serverVersion
                            << "protocol version" << event.protocol_version();
    if (event.protocol_version() != protocolVersion) {
        emit protocolVersionMismatch(protocolVersion, event.protocol_version());
        setStatus(StatusDisconnecting);
        return;
    }
    serverSupportsPasswordHash = event.server_options() & Event_ServerIdentification::SupportsPasswordHash;
    // Challenge-response is advertised in its own field so server_options stays
    // exactly SupportsPasswordHash on the wire for already-released clients
    // (proto2 enums are closed: an unknown value parses as NoOptions and those
    // clients would fall back to plaintext passwords).
    serverSupportsChallengeResponse = event.has_supports_challenge_response() && event.supports_challenge_response();

    if (getStatus() == StatusRequestingForgotPassword) {
        Command_ForgotPasswordRequest cmdForgotPasswordRequest;
        cmdForgotPasswordRequest.set_user_name(userName.toStdString());
        cmdForgotPasswordRequest.set_clientid(getSrvClientID(lastHostname).toStdString());
        PendingCommand *pend = prepareSessionCommand(cmdForgotPasswordRequest);
        connect(pend, &PendingCommand::finished, this, &RemoteClient::requestForgotPasswordResponse);
        sendCommand(pend);
        return;
    }

    if (getStatus() == StatusSubmitForgotPasswordReset) {
        Command_ForgotPasswordReset cmdForgotPasswordReset;
        cmdForgotPasswordReset.set_user_name(userName.toStdString());
        cmdForgotPasswordReset.set_clientid(getSrvClientID(lastHostname).toStdString());
        cmdForgotPasswordReset.set_token(token.toStdString());
        if (!password.isEmpty() && serverSupportsChallengeResponse) {
            hashedPassword = PasswordHasher::generatePasswordVerifier(password);
            // Only this branch yields a challenge-response verifier worth persisting; the
            // legacy-hash and plaintext branches below must not be saved under the password key.
            derivedVerifier = hashedPassword;
            cmdForgotPasswordReset.set_hashed_new_password(hashedPassword.toStdString());
        } else if (!password.isEmpty() && serverSupportsPasswordHash) {
            auto passwordSalt = PasswordHasher::generateRandomSalt();
            hashedPassword = PasswordHasher::computeHash(password, passwordSalt);
            cmdForgotPasswordReset.set_hashed_new_password(hashedPassword.toStdString());
        } else if (!password.isEmpty()) {
            qCWarning(RemoteClientLog) << "using plain text password to reset password";
            cmdForgotPasswordReset.set_new_password(password.toStdString());
        }
        PendingCommand *pend = prepareSessionCommand(cmdForgotPasswordReset);
        connect(pend, &PendingCommand::finished, this, &RemoteClient::submitForgotPasswordResetResponse);
        sendCommand(pend);
        return;
    }

    if (getStatus() == StatusSubmitForgotPasswordChallenge) {
        Command_ForgotPasswordChallenge cmdForgotPasswordChallenge;
        cmdForgotPasswordChallenge.set_user_name(userName.toStdString());
        cmdForgotPasswordChallenge.set_clientid(getSrvClientID(lastHostname).toStdString());
        cmdForgotPasswordChallenge.set_email(email.toStdString());
        PendingCommand *pend = prepareSessionCommand(cmdForgotPasswordChallenge);
        connect(pend, &PendingCommand::finished, this, &RemoteClient::submitForgotPasswordChallengeResponse);
        sendCommand(pend);
        return;
    }

    if (getStatus() == StatusRegistering) {
        Command_Register cmdRegister;
        cmdRegister.set_user_name(userName.toStdString());
        if (!password.isEmpty() && serverSupportsChallengeResponse) {
            hashedPassword = PasswordHasher::generatePasswordVerifier(password);
            cmdRegister.set_hashed_password(hashedPassword.toStdString());
        } else if (!password.isEmpty() && serverSupportsPasswordHash) {
            auto passwordSalt = PasswordHasher::generateRandomSalt();
            hashedPassword = PasswordHasher::computeHash(password, passwordSalt);
            cmdRegister.set_hashed_password(hashedPassword.toStdString());
        } else if (!password.isEmpty()) {
            qCWarning(RemoteClientLog) << "using plain text password to register";
            cmdRegister.set_password(password.toStdString());
        }
        cmdRegister.set_email(email.toStdString());
        cmdRegister.set_country(country.toStdString());
        cmdRegister.set_real_name(realName.toStdString());
        cmdRegister.set_clientid(getSrvClientID(lastHostname).toStdString());
        PendingCommand *pend = prepareSessionCommand(cmdRegister);
        connect(pend, &PendingCommand::finished, this, &RemoteClient::registerResponse);
        sendCommand(pend);

        return;
    }

    if (getStatus() == StatusActivating) {
        Command_Activate cmdActivate;
        cmdActivate.set_user_name(userName.toStdString());
        cmdActivate.set_token(token.toStdString());
        cmdActivate.set_clientid(getSrvClientID(lastHostname).toStdString());

        PendingCommand *pend = prepareSessionCommand(cmdActivate);
        connect(pend, &PendingCommand::finished, this, &RemoteClient::activateResponse);
        sendCommand(pend);

        return;
    }

    doLogin();
}

void RemoteClient::doRequestPasswordSalt()
{
    setStatus(StatusGettingPasswordSalt);
    Command_RequestPasswordSalt cmdRqSalt;
    cmdRqSalt.set_user_name(userName.toStdString());

    PendingCommand *pend = prepareSessionCommand(cmdRqSalt);
    connect(pend, &PendingCommand::finished, this, &RemoteClient::passwordSaltResponse);
    sendCommand(pend);
}

Command_Login RemoteClient::generateCommandLogin()
{
    Command_Login cmdLogin;
    cmdLogin.set_user_name(userName.toStdString());
    cmdLogin.set_clientid(getSrvClientID(lastHostname).toStdString());
    cmdLogin.set_clientver(VERSION_STRING);

    if (!clientFeatures.isEmpty()) {
        QMap<QString, bool>::iterator i;
        for (i = clientFeatures.begin(); i != clientFeatures.end(); ++i) {
            cmdLogin.add_clientfeatures(i.key().toStdString().c_str());
        }
    }

    return cmdLogin;
}

void RemoteClient::doLogin()
{
    if ((!password.isEmpty() || !storedVerifier.isEmpty()) && serverSupportsChallengeResponse) {
        doRequestPasswordSalt(); // ask salt + nonce to build the challenge response
    } else if (!password.isEmpty() && serverSupportsPasswordHash) {
        //! \todo Store and log in using stored hashed password.
        if (hashedPassword.isEmpty()) {
            doRequestPasswordSalt(); // ask salt to create hashedPassword, then log in
        } else {
            doHashedLogin(); // log in using hashed password instead
        }
    } else {
        //! \todo Add setting for client to reject unhashed logins.
        setStatus(StatusLoggingIn);
        Command_Login cmdLogin = generateCommandLogin();
        if (!password.isEmpty()) {
            qCWarning(RemoteClientLog) << "using plain text password to log in";
            cmdLogin.set_password(password.toStdString());
        }

        PendingCommand *pend = prepareSessionCommand(cmdLogin);
        connect(pend, &PendingCommand::finished, this, &RemoteClient::loginResponse);
        sendCommand(pend);
    }
}

void RemoteClient::doHashedLogin()
{
    setStatus(StatusLoggingIn);
    Command_Login cmdLogin = generateCommandLogin();

    cmdLogin.set_hashed_password(hashedPassword.toStdString());

    PendingCommand *pend = prepareSessionCommand(cmdLogin);
    connect(pend, &PendingCommand::finished, this, &RemoteClient::loginResponse);
    sendCommand(pend);
}

void RemoteClient::doSubmitPasswordVerifier()
{
    pendingVerifier = PasswordHasher::generatePasswordVerifier(password);
    Command_SubmitPasswordVerifier cmdSubmitVerifier;
    cmdSubmitVerifier.set_password_verifier(pendingVerifier.toStdString());

    PendingCommand *pend = prepareSessionCommand(cmdSubmitVerifier);
    connect(pend, &PendingCommand::finished, this, &RemoteClient::submitPasswordVerifierResponse);
    sendCommand(pend);
}

void RemoteClient::submitPasswordVerifierResponse(const Response &response)
{
    if (response.response_code() == Response::RespOk) {
        qCDebug(RemoteClientLog) << "Password verifier migrated successfully";
        if (!pendingVerifier.isEmpty()) {
            emit sigPasswordVerifierReady(pendingVerifier);
            pendingVerifier.clear();
        }
    } else {
        qCWarning(RemoteClientLog) << "Failed to migrate password verifier:" << response.response_code();
    }
}

void RemoteClient::changePasswordToServer(const QString &oldPassword, const QString &newPassword)
{
    emit sigChangePasswordToServer(oldPassword, newPassword);
}

void RemoteClient::doChangePasswordToServer(const QString &oldPassword, const QString &newPassword)
{
    const Command_AccountPassword cmd = makeAccountPasswordCommand(oldPassword, newPassword);

    PendingCommand *pend = prepareSessionCommand(cmd);
    connect(pend, &PendingCommand::finished, this, &RemoteClient::accountPasswordResponse);
    sendCommand(pend);
}

void RemoteClient::accountPasswordResponse(const Response &response)
{
    if (response.response_code() == Response::RespOk) {
        emit sigPasswordChangeSuccess();
    } else {
        emit sigPasswordChangeError(response.response_code());
    }
}

void RemoteClient::processConnectionClosedEvent(const Event_ConnectionClosed &event)
{
    // The detail is server-supplied (operator text for a ban), so quote it and bound its
    // size the way the identification handler does: a peer must not be able to forge or
    // flood this attribution line.
    const QString detail = QString::fromStdString(event.reason_str()).left(256);
    qCInfo(RemoteClientLog) << "Server closed the session | reason:" << connectionCloseReasonName(event.reason())
                            << "| detail:" << detail << "| peer:" << peerName() << ":" << peerPort()
                            << "| ms since data:" << msSinceLastData();
    doDisconnectFromServer();
}

void RemoteClient::passwordSaltResponse(const Response &response)
{
    if (response.response_code() == Response::RespOk) {
        const Response_PasswordSalt &resp = response.GetExtension(Response_PasswordSalt::ext);
        auto passwordSalt = QString::fromStdString(resp.password_salt());
        if (passwordSalt.isEmpty()) { // the server does not recognize the user but allows them to enter unregistered
            password.clear();         // the password will not be used
            storedVerifier.clear();
            doLogin();
        } else if (serverSupportsChallengeResponse && resp.has_nonce()) {
            const QByteArray nonce = QByteArray::fromStdString(resp.nonce());
            // needs_migration is a server-controlled flag over an unauthenticated
            // transport (plain TCP by default). If we already hold a scrypt
            // verifier for this account, a server telling us to fall back to the
            // 1000-round legacy hash is a downgrade of the KDF — refuse it rather
            // than hand an attacker a weakly-keyed HMAC they can attack offline.
            if (resp.needs_migration() && PasswordHasher::parsePasswordVerifier(storedVerifier).isValid) {
                emit loginError(Response::RespClientUpdateRequired, tr(LOGIN_ABORT_AUTH_DOWNGRADE), 0, {});
                return;
            }
            QByteArray key;
            if (resp.needs_migration()) {
                // The account still uses the legacy format; the legacy full hash
                // is only derivable from the plaintext password.
                if (password.isEmpty()) {
                    emit loginError(Response::RespClientUpdateRequired, tr(LOGIN_ABORT_PASSWORD_REQUIRED), 0, {});
                    return;
                }
                key = PasswordHasher::computeHash(password, passwordSalt).toUtf8();
            } else if (!password.isEmpty()) {
                // A hostile server must not be able to make us run or allocate for
                // unreasonable scrypt parameters.
                const int n = resp.has_n() ? resp.n() : SCRYPT_N;
                const int r = resp.has_r() ? resp.r() : SCRYPT_R;
                const int p = resp.has_p() ? resp.p() : SCRYPT_P;
                if (!PasswordHasher::costParamsAreSane(n, r, p)) {
                    emit loginError(Response::RespClientUpdateRequired, tr(LOGIN_ABORT_UNSAFE_SCRYPT_PARAMS), 0, {});
                    return;
                }
                // password_salt may carry a legacy backup salt for pre-challenge clients;
                // the verifier itself is always derived from scrypt_salt when present.
                const QString scryptSalt =
                    resp.has_scrypt_salt() ? QString::fromStdString(resp.scrypt_salt()) : passwordSalt;
                key = PasswordHasher::deriveKey(password, QByteArray::fromBase64(scryptSalt.toUtf8()), n, r, p);
                if (key.isEmpty()) {
                    emit loginError(Response::RespClientUpdateRequired, tr(LOGIN_ABORT_VERIFIER_NOT_DERIVED), 0, {});
                    return;
                }
                derivedVerifier =
                    QString("$scrypt$%1$%2$%3$%4$%5").arg(n).arg(r).arg(p).arg(scryptSalt).arg(QString(key.toBase64()));
            } else if (!storedVerifier.isEmpty()) {
                const PasswordVerifier verifier = PasswordHasher::parsePasswordVerifier(storedVerifier);
                if (!verifier.isValid) {
                    emit loginError(Response::RespClientUpdateRequired, tr(LOGIN_ABORT_STORED_VERIFIER_UNUSABLE), 0,
                                    {});
                    return;
                }
                key = verifier.verifier;
            } else {
                emit loginError(Response::RespLoginNeeded, {}, 0, {});
                return;
            }
            passwordNeedsMigration = resp.needs_migration();
            const QByteArray responseBytes = PasswordHasher::computeResponse(key, nonce);
            hashedPassword = "$challenge$" + QString(nonce.toBase64()) + "$" + QString(responseBytes.toBase64());
            doHashedLogin();
        } else {
            hashedPassword = PasswordHasher::computeHash(password, passwordSalt);
            doHashedLogin();
        }
    } else if (response.response_code() != Response::RespNotConnected) {
        emit loginError(response.response_code(), {}, 0, {});
    }
}

namespace
{
// The features the server reports it could not use for this login, in the order it sent them.
QList<QString> missingFeatureList(const Response_Login &resp)
{
    QList<QString> missingFeatures;
    for (int i = 0; i < resp.missing_features_size(); ++i) {
        missingFeatures << QString::fromStdString(resp.missing_features(i));
    }
    return missingFeatures;
}
} // namespace

void RemoteClient::loginResponse(const Response &response)
{
    const Response_Login &resp = response.GetExtension(Response_Login::ext);

    const QList<QString> missingFeatures = missingFeatureList(resp);
    // The settings store remembers the known features as a comma-prefixed list, so keep
    // that shape when comparing this server's set against it.
    const QString possibleMissingFeatures =
        missingFeatures.isEmpty() ? QString() : QString(",") + missingFeatures.join(",");

    if (response.response_code() == Response::RespOk) {
        setStatus(StatusLoggedIn);
        emit userInfoChanged(resp.user_info());

        if (passwordNeedsMigration) {
            // The account still used the legacy password format; upgrade it to scrypt.
            doSubmitPasswordVerifier();
        } else if (!derivedVerifier.isEmpty()) {
            emit sigPasswordVerifierReady(derivedVerifier);
            derivedVerifier.clear();
        }

        QList<ServerInfo_User> buddyList;
        for (int i = resp.buddy_list_size() - 1; i >= 0; --i) {
            buddyList.append(resp.buddy_list(i));
        }
        emit buddyListReceived(buddyList);

        QList<ServerInfo_User> ignoreList;
        for (int i = resp.ignore_list_size() - 1; i >= 0; --i) {
            ignoreList.append(resp.ignore_list(i));
        }
        emit ignoreListReceived(ignoreList);

        if (newMissingFeatureFound(possibleMissingFeatures) && !missingFeatures.isEmpty() &&
            networkSettingsProvider->getNotifyAboutUpdates()) {
            networkSettingsProvider->setKnownMissingFeatures(possibleMissingFeatures);
            emit notifyUserAboutUpdate();
        }

    } else if (response.response_code() == Response::RespPasswordChangeRequired) {
        // The credentials were accepted: the server keeps this session open and serves
        // nothing but ping and Command_AccountPassword until the password is replaced.
        // Treating it as a failed login would disconnect before the dialog that collects
        // the new password (queued to the UI thread behind this slot) can send anything:
        // the command would sit in pendingCommands forever, because the ping timer that
        // times it out stops with the connection. Keep the session and let the controller
        // report the outcome through accountPasswordResponse().
        setStatus(StatusPasswordChangeRequired);
        emit loginError(response.response_code(), QString::fromStdString(resp.denied_reason_str()),
                        static_cast<quint32>(resp.denied_end_time()), missingFeatures);
    } else if (response.response_code() != Response::RespNotConnected) {
        QList<QString> reportedFeatures = missingFeatures;

        QString reasonStr = QString::fromStdString(resp.denied_reason_str());
        // A strict server reports a login that carried no credential as a missing feature,
        // because challenge-response needs one. No client update can supply a password, so
        // report it like the other local aborts instead of advising an update.
        if (response.response_code() == Response::RespClientUpdateRequired && reportedFeatures.size() == 1 &&
            reportedFeatures.first() == "challenge_response_auth" && password.isEmpty() && storedVerifier.isEmpty()) {
            reportedFeatures.clear();
            reasonStr = tr(LOGIN_ABORT_PASSWORD_MISSING);
        }

        emit loginError(response.response_code(), reasonStr, static_cast<quint32>(resp.denied_end_time()),
                        reportedFeatures);
        setStatus(StatusDisconnecting);
    }
}

void RemoteClient::registerResponse(const Response &response)
{
    const Response_Register &resp = response.GetExtension(Response_Register::ext);
    switch (response.response_code()) {
        case Response::RespRegistrationAccepted:
            emit registerAccepted();
            doLogin();
            break;
        case Response::RespRegistrationAcceptedNeedsActivation:
            emit registerAcceptedNeedsActivate();
            doLogin();
            break;
        case Response::RespNotConnected:
            // this response is created by the client from doDisconnectFromServer, do not call it again!
            emit registerError(response.response_code(), QString::fromStdString(resp.denied_reason_str()),
                               static_cast<quint32>(resp.denied_end_time()));
            break;
        default:
            emit registerError(response.response_code(), QString::fromStdString(resp.denied_reason_str()),
                               static_cast<quint32>(resp.denied_end_time()));
            setStatus(StatusDisconnecting);
            doDisconnectFromServer();
            break;
    }
}

void RemoteClient::activateResponse(const Response &response)
{
    if (response.response_code() == Response::RespActivationAccepted) {
        emit activateAccepted();

        doLogin();
    } else {
        emit activateError();
    }
}

void RemoteClient::readData()
{
    sinceLastData.start();
    QByteArray data = socket->readAll();

    inputBuffer.append(data);

    // Parse messages straight out of inputBuffer at readOffset. Removing each
    // consumed message from the front of the buffer would memmove all of the
    // remaining bytes once per message; instead the consumed prefix is dropped
    // once parsing stops.
    qsizetype readOffset = 0;

    while (true) {
        if (!messageInProgress) {
            if (inputBuffer.size() - readOffset >= 4) {
                // dirty hack to be compatible with v14 server that sends 60 bytes of garbage at the beginning
                if (!handshakeStarted) {
                    handshakeStarted = true;
                    if (inputBuffer.startsWith("<?xm")) {
                        messageInProgress = true;
                        messageLength = 60;
                    }
                } else {
                    // end of hack
                    const auto *header = reinterpret_cast<const unsigned char *>(inputBuffer.constData() + readOffset);
                    messageLength = (static_cast<quint32>(header[0]) << 24) + (static_cast<quint32>(header[1]) << 16) +
                                    (static_cast<quint32>(header[2]) << 8) + static_cast<quint32>(header[3]);
                    readOffset += 4;
                    messageInProgress = true;
                }
            } else {
                break;
            }
        }
        if (inputBuffer.size() - readOffset < messageLength) {
            break;
        }

        ServerMessage newServerMessage;
        bool ok = newServerMessage.ParseFromArray(inputBuffer.constData() + readOffset, messageLength);

        readOffset += messageLength;
        messageInProgress = false;

        if (ok) {
            if (RemoteClientLog().isDebugEnabled()) {
                qCDebug(RemoteClientLog).noquote() << "IN" << getSafeDebugString(newServerMessage);
            }

            processProtocolItem(newServerMessage);
        } else {
            qCDebug(RemoteClientLog) << "parsing error!";
        }

        if (getStatus() == StatusDisconnecting) { // use thread-safe getter
            doDisconnectFromServer();
        }
    }

    // Drop the consumed prefix once, instead of shifting the buffer per message.
    if (readOffset > 0) {
        inputBuffer.remove(0, readOffset);
    }
}

void RemoteClient::websocketMessageReceived(const QByteArray &message)
{
    sinceLastData.start();
    ServerMessage newServerMessage;
    if (newServerMessage.ParseFromArray(message.data(), message.length())) {
        if (RemoteClientLog().isDebugEnabled()) {
            qCDebug(RemoteClientLog).noquote() << "IN" << getSafeDebugString(newServerMessage);
        }

        processProtocolItem(newServerMessage);
    } else {
        qCDebug(RemoteClientLog) << "parsing error!";
    }
}

void RemoteClient::sendCommandContainer(const CommandContainer &cont)
{
#if GOOGLE_PROTOBUF_VERSION > 3001000
    auto size = static_cast<unsigned int>(cont.ByteSizeLong());
#else
    auto size = static_cast<unsigned int>(cont.ByteSize());
#endif

    if (RemoteClientLog().isDebugEnabled()) {
        qCDebug(RemoteClientLog).noquote() << "OUT" << getSafeDebugString(cont);
    }

    QByteArray buf;
    bool ok;
    if (usingWebSocket) {
        buf.resize(size);
        ok = cont.SerializeToArray(buf.data(), size);
        if (ok) {
            websocket->sendBinaryMessage(buf);
        }
    } else {
        buf.resize(size + 4);
        ok = cont.SerializeToArray(buf.data() + 4, size);
        if (ok) {
            buf.data()[3] = (unsigned char)size;
            buf.data()[2] = (unsigned char)(size >> 8);
            buf.data()[1] = (unsigned char)(size >> 16);
            buf.data()[0] = (unsigned char)(size >> 24);

            socket->write(buf);
        }
    }
    if (!ok) {
        qCDebug(RemoteClientLog) << "transmit error!";
    }
}

void RemoteClient::connectToHost(const QString &hostname, unsigned int port)
{
    usingWebSocket = port == 443 || port == 80 || port == 4748 || port == 8080;
    qCInfo(RemoteClientLog) << "Connecting to server" << hostname << "port" << port
                            << (usingWebSocket ? "using WebSocket" : "using TCP");
    if (usingWebSocket) {
        QUrl url(QString("%1://%2:%3/servatrice").arg(port == 443 ? "wss" : "ws").arg(hostname).arg(port));
        websocket->open(url);
    } else {
        socket->connectToHost(hostname, static_cast<quint16>(port));
    }
}

void RemoteClient::doConnectToServer(const QString &hostname,
                                     unsigned int port,
                                     const QString &_userName,
                                     const QString &_password)
{
    doDisconnectFromServer();

    userName = _userName;
    password = _password;
    lastHostname = hostname;
    lastPort = port;
    hashedPassword.clear();

    connectToHost(hostname, port);
    setStatus(StatusConnecting);
}

void RemoteClient::doRegisterToServer(const QString &hostname,
                                      unsigned int port,
                                      const QString &_userName,
                                      const QString &_password,
                                      const QString &_email,
                                      const QString &_country,
                                      const QString &_realname)
{
    doDisconnectFromServer();

    userName = _userName;
    password = _password;
    email = _email;
    country = _country;
    realName = _realname;
    lastHostname = hostname;
    lastPort = port;
    hashedPassword.clear();

    connectToHost(hostname, port);
    setStatus(StatusRegistering);
}

void RemoteClient::doActivateToServer(const QString &_token)
{
    doDisconnectFromServer();

    token = _token.trimmed();

    connectToHost(lastHostname, lastPort);
    setStatus(StatusActivating);
}

void RemoteClient::doDisconnectFromServer()
{
    timer->stop();

    messageInProgress = false;
    handshakeStarted = false;
    messageLength = 0;

    QList<PendingCommand *> pc = pendingCommands.values();
    for (const auto &i : pc) {
        Response response;
        response.set_response_code(Response::RespNotConnected);
        response.set_cmd_id(i->getCommandContainer().cmd_id());
        i->processResponse(response);

        delete i;
    }
    pendingCommands.clear();
    clearLatencyStats();

    setStatus(StatusDisconnected);
    if (websocket->isValid()) {
        websocket->close();
    }
    socket->close();
    derivedVerifier.clear();
    pendingVerifier.clear();
}

void RemoteClient::ping()
{
    // Per-command limit: a command the server never answers is dropped as soon as its own
    // monotonic timer passes the command timeout, so a stalled command cannot make a healthy
    // connection look dead.
    QMutableMapIterator<int, PendingCommand *> i(pendingCommands);
    while (i.hasNext()) {
        PendingCommand *pend = i.next().value();
        const qint64 elapsed = pend->elapsedMs();
        // elapsedMs() is -1 until startTiming(); queuePendingCommand starts it for every
        // command, so a never-started timer means the command was not handed to the transport.
        if (elapsed >= 0 && elapsed > commandTimeoutMs) {
            qCWarning(RemoteClientLog).noquote() << "Command timed out: no answer for" << elapsed / 1000
                                                 << "s | command timeout:" << commandTimeoutMs / 1000
                                                 << "s | cmd_id:" << pend->getCommandContainer().cmd_id();
            i.remove();
            // Answer the command instead of dropping it silently: the connection may still
            // be alive (other traffic keeps the liveness clock fresh) while this single
            // command stalled, and awaiters such as TabServer's room-join dedup can only
            // release their in-flight markers when `finished` fires. A silent drop wedges
            // them permanently - e.g. a room whose join timing never surfaces again.
            Response response;
            response.set_response_code(Response::RespNotConnected);
            response.set_cmd_id(pend->getCommandContainer().cmd_id());
            pend->processResponse(response);
            pend->deleteLater();
        }
    }

    const qint64 sinceLastDataMs = msSinceLastData();
    emit maxPingTime(static_cast<int>(sinceLastDataMs / 1000), livenessTimeoutMs / 1000);
    if (sinceLastDataMs >= livenessTimeoutMs) {
        qCWarning(RemoteClientLog).noquote()
            << "Liveness timeout: no data for" << sinceLastDataMs / 1000 << "s of" << livenessTimeoutMs / 1000
            << "s | peer:" << peerName() << ":" << peerPort() << "| status:" << static_cast<int>(getStatus())
            << "| pending commands:" << pendingCommands.size() << "| keepalive interval:" << timer->interval() << "ms";
        disconnectFromServer();
        emit serverTimeout();
    } else {
        sendCommand(prepareSessionCommand(Command_Ping()));
    }
}

void RemoteClient::connectToServer(const QString &hostname,
                                   unsigned int port,
                                   const QString &_userName,
                                   const QString &_password)
{
    emit connectRequested();
    emit sigConnectToServer(hostname, port, _userName, _password);
}

void RemoteClient::registerToServer(const QString &hostname,
                                    unsigned int port,
                                    const QString &_userName,
                                    const QString &_password,
                                    const QString &_email,
                                    const QString &_country,
                                    const QString &_realname)
{
    emit sigRegisterToServer(hostname, port, _userName, _password, _email, _country, _realname);
}

void RemoteClient::activateToServer(const QString &_token)
{
    emit sigActivateToServer(_token.trimmed());
}

void RemoteClient::disconnectFromServer()
{
    emit disconnectRequested();
    emit sigDisconnectFromServer();
}

QString RemoteClient::getSrvClientID(const QString &_hostname)
{
    QString srvClientID = networkSettingsProvider->getClientID();
    QHostInfo hostInfo = QHostInfo::fromName(_hostname);
    if (!hostInfo.error()) {
        QHostAddress hostAddress = hostInfo.addresses().first();
        srvClientID += hostAddress.toString();
    } else {
        qCWarning(RemoteClientLog) << "ClientID generation host lookup failure [" << hostInfo.errorString() << "]";
        srvClientID += _hostname;
    }
    QString uniqueServerClientID =
        QCryptographicHash::hash(srvClientID.toUtf8(), QCryptographicHash::Sha1).toHex().right(15);
    return uniqueServerClientID;
}

bool RemoteClient::newMissingFeatureFound(const QString &_serversMissingFeatures)
{
    bool newMissingFeature = false;
    QStringList serversMissingFeaturesList = _serversMissingFeatures.split(",");
    for (const QString &feature : serversMissingFeaturesList) {
        if (!feature.isEmpty()) {
            if (!networkSettingsProvider->getKnownMissingFeatures().contains(feature)) {
                return true;
            }
        }
    }
    return newMissingFeature;
}

void RemoteClient::clearNewClientFeatures()
{
    QString newKnownMissingFeatures;
    QStringList existingKnownMissingFeatures = networkSettingsProvider->getKnownMissingFeatures().split(",");
    for (const QString &existingKnownFeature : existingKnownMissingFeatures) {
        if (!existingKnownFeature.isEmpty()) {
            if (!clientFeatures.contains(existingKnownFeature)) {
                newKnownMissingFeatures.append("," + existingKnownFeature);
            }
        }
    }
    networkSettingsProvider->setKnownMissingFeatures(newKnownMissingFeatures);
}

void RemoteClient::requestForgotPasswordToServer(const QString &hostname, unsigned int port, const QString &_userName)
{
    emit sigRequestForgotPasswordToServer(hostname, port, _userName);
}

void RemoteClient::submitForgotPasswordResetToServer(const QString &hostname,
                                                     unsigned int port,
                                                     const QString &_userName,
                                                     const QString &_token,
                                                     const QString &_newpassword)
{
    emit sigSubmitForgotPasswordResetToServer(hostname, port, _userName, _token.trimmed(), _newpassword);
}

void RemoteClient::doRequestForgotPasswordToServer(const QString &hostname, unsigned int port, const QString &_userName)
{
    doDisconnectFromServer();

    userName = _userName;
    lastHostname = hostname;
    lastPort = port;

    connectToHost(lastHostname, lastPort);
    setStatus(StatusRequestingForgotPassword);
}

void RemoteClient::requestForgotPasswordResponse(const Response &response)
{
    const Response_ForgotPasswordRequest &resp = response.GetExtension(Response_ForgotPasswordRequest::ext);
    if (response.response_code() == Response::RespOk) {
        if (resp.challenge_email()) {
            emit sigPromptForForgotPasswordChallenge();
        } else {
            emit sigPromptForForgotPasswordReset();
        }
    } else {
        emit sigForgotPasswordError(response.response_code());
    }

    doDisconnectFromServer();
}

void RemoteClient::doSubmitForgotPasswordResetToServer(const QString &hostname,
                                                       unsigned int port,
                                                       const QString &_userName,
                                                       const QString &_token,
                                                       const QString &_newpassword)
{
    doDisconnectFromServer();

    userName = _userName;
    lastHostname = hostname;
    lastPort = port;
    token = _token.trimmed();
    password = _newpassword;
    hashedPassword.clear();

    connectToHost(lastHostname, lastPort);
    setStatus(StatusSubmitForgotPasswordReset);
}

void RemoteClient::submitForgotPasswordResetResponse(const Response &response)
{
    if (response.response_code() == Response::RespOk) {
        emit sigForgotPasswordSuccess();
        // Persist only a real scrypt verifier; a legacy hash must not be stored under
        // the password key, where it would break future challenge-response logins.
        if (!derivedVerifier.isEmpty()) {
            emit sigPasswordVerifierReady(derivedVerifier);
            derivedVerifier.clear();
        }
    } else {
        emit sigForgotPasswordError(response.response_code());
    }

    doDisconnectFromServer();
}

void RemoteClient::submitForgotPasswordChallengeToServer(const QString &hostname,
                                                         unsigned int port,
                                                         const QString &_userName,
                                                         const QString &_email)
{
    emit sigSubmitForgotPasswordChallengeToServer(hostname, port, _userName, _email);
}

void RemoteClient::doSubmitForgotPasswordChallengeToServer(const QString &hostname,
                                                           unsigned int port,
                                                           const QString &_userName,
                                                           const QString &_email)
{
    doDisconnectFromServer();

    userName = _userName;
    lastHostname = hostname;
    lastPort = port;
    email = _email;

    connectToHost(lastHostname, lastPort);
    setStatus(StatusSubmitForgotPasswordChallenge);
}

void RemoteClient::submitForgotPasswordChallengeResponse(const Response &response)
{
    if (response.response_code() == Response::RespOk) {
        emit sigPromptForForgotPasswordReset();
    } else {
        emit sigForgotPasswordError(response.response_code());
    }

    doDisconnectFromServer();
}
