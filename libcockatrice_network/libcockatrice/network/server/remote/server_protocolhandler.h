#ifndef SERVER_PROTOCOLHANDLER_H
#define SERVER_PROTOCOLHANDLER_H

#include "server.h"
#include "server_abstractuserinterface.h"
#include "session_auth_state.h"

#include <QByteArray>
#include <QDateTime>
#include <QList>
#include <QMap>
#include <QObject>
#include <QString>
#include <libcockatrice/protocol/pb/response.pb.h>
#include <libcockatrice/utility/monotonic_clock.h>
#include <qtmetamacros.h>

class Server_DatabaseInterface;
class Server_Room;
class ServerMessage;
class ResponseContainer;
class CommandContainer;
class SessionCommand;
class ModeratorCommand;
class AdminCommand;
class DeveloperCommand;
class Command_Ping;
class Command_Login;
class Command_Message;
class Command_ListUsers;
class Command_GetGamesOfUser;
class Command_GetUserInfo;
class Command_ListRooms;
class Command_JoinRoom;
class Command_LeaveRoom;
class Command_RoomSay;
class Command_RoomChannelSay;
class Command_CreateGame;
class Command_JoinGame;

class Server_ProtocolHandler : public QObject, public Server_AbstractUserInterface
{
    Q_OBJECT
protected:
    QMap<int, Server_Room *> rooms;

    bool deleted;
    Server_DatabaseInterface *databaseInterface;
    SessionAuthState authState;
    bool usingRealPassword;
    bool acceptsUserListChanges;
    bool acceptsRoomListChanges;
    bool idleClientWarningSent;
    QByteArray authNonce;
    QString authNonceUser;
    QDateTime authNonceCreated;
    virtual void logDebugMessage(const QString & /* message */)
    {
    }
    /**
     * @brief Whether debug messages produced by this handler are actually written anywhere.
     *
     * Formatting a protocol message for the log is expensive, so callers only
     * build the debug string when this returns true. The base handler has no
     * log destination and therefore never needs one.
     */
    [[nodiscard]] virtual bool logsDebugMessages() const
    {
        return false;
    }
    /**
     * @brief Whether the session has a user identity, guest or registered.
     *
     * Guests play the game too: before login only the pre-auth session commands
     * are refused, and a forced password change is narrowed separately.
     */
    [[nodiscard]] bool isAuthenticated() const
    {
        return authState != SessionAuthState::NotLoggedIn;
    }
    /**
     * @brief Whether the session logged in against a registered account.
     *
     * Guests are logged in but have no account row, so deck storage, replays and
     * account edits are closed to them.
     */
    [[nodiscard]] bool isLoggedIn() const
    {
        return authState == SessionAuthState::LoggedIn;
    }
    /**
     * @brief Whether the session owes a forced password change before it may log in.
     *
     * Only ping and the password change itself are served in this state.
     */
    [[nodiscard]] bool isPasswordChangePending() const
    {
        return authState == SessionAuthState::PasswordChangePending;
    }
    /**
     * @brief Whether the credentials named a registered account or one that must change its password.
     *
     * A session that owes a forced password change still counts as verified,
     * because the change itself needs it.
     */
    [[nodiscard]] bool hasVerifiedCredentials() const
    {
        return isLoggedIn() || isPasswordChangePending();
    }

    /**
     * @brief Move to the next state, asserting that the edge is legal.
     *
     * A session logs in once, so a call from any state but `NotLoggedIn` is a
     * bug in this class, not a condition a caller can recover from.
     */
    void setAuthState(SessionAuthState next);

private:
    QList<int> messageSizeOverTime, messageCountOverTime, commandCountOverTime;
    SystemMonotonicClock ownedClock;
    MonotonicClock *clock;
    qint64 lastDataMs, lastActionMs;

    virtual void transmitProtocolItem(const ServerMessage &item) = 0;

    Response::ResponseCode cmdPing(const Command_Ping &cmd, ResponseContainer &rc);
    Response::ResponseCode cmdLogin(const Command_Login &cmd, ResponseContainer &rc);
    Response::ResponseCode cmdMessage(const Command_Message &cmd, ResponseContainer &rc);
    Response::ResponseCode cmdGetGamesOfUser(const Command_GetGamesOfUser &cmd, ResponseContainer &rc);
    Response::ResponseCode cmdGetUserInfo(const Command_GetUserInfo &cmd, ResponseContainer &rc);
    Response::ResponseCode cmdListRooms(const Command_ListRooms &cmd, ResponseContainer &rc);
    Response::ResponseCode cmdJoinRoom(const Command_JoinRoom &cmd, ResponseContainer &rc);
    Response::ResponseCode cmdListUsers(const Command_ListUsers &cmd, ResponseContainer &rc);
    Response::ResponseCode cmdLeaveRoom(const Command_LeaveRoom &cmd, Server_Room *room, ResponseContainer &rc);
    Response::ResponseCode cmdRoomSay(const Command_RoomSay &cmd, Server_Room *room, ResponseContainer &rc);
    Response::ResponseCode
    cmdRoomChannelSay(const Command_RoomChannelSay &cmd, Server_Room *room, ResponseContainer &rc);
    Response::ResponseCode cmdCreateGame(const Command_CreateGame &cmd, Server_Room *room, ResponseContainer &rc);
    Response::ResponseCode cmdJoinGame(const Command_JoinGame &cmd, Server_Room *room, ResponseContainer &rc);

    Response::ResponseCode processSessionCommandContainer(const CommandContainer &cont, ResponseContainer &rc);
    virtual Response::ResponseCode
    processExtendedSessionCommand(int /* cmdType */, const SessionCommand & /* cmd */, ResponseContainer & /* rc */)
    {
        return Response::RespFunctionNotAllowed;
    }
    Response::ResponseCode processRoomCommandContainer(const CommandContainer &cont, ResponseContainer &rc);
    Response::ResponseCode processGameCommandContainer(const CommandContainer &cont, ResponseContainer &rc);
    Response::ResponseCode processModeratorCommandContainer(const CommandContainer &cont, ResponseContainer &rc);
    virtual Response::ResponseCode
    processExtendedModeratorCommand(int /* cmdType */, const ModeratorCommand & /* cmd */, ResponseContainer & /* rc */)
    {
        return Response::RespFunctionNotAllowed;
    }
    Response::ResponseCode processAdminCommandContainer(const CommandContainer &cont, ResponseContainer &rc);
    virtual Response::ResponseCode
    processExtendedAdminCommand(int /* cmdType */, const AdminCommand & /* cmd */, ResponseContainer & /* rc */)
    {
        return Response::RespFunctionNotAllowed;
    }
    Response::ResponseCode processDeveloperCommandContainer(const CommandContainer &cont, ResponseContainer &rc);
    virtual Response::ResponseCode
    processExtendedDeveloperCommand(int /* cmdType */, const DeveloperCommand & /* cmd */, ResponseContainer & /* rc */)
    {
        return Response::RespFunctionNotAllowed;
    }

    void resetIdleTimer();
private slots:
    void pingClockTimeout();
public slots:
    void prepareDestroy();

public:
    Server_ProtocolHandler(Server *_server,
                           Server_DatabaseInterface *_databaseInterface,
                           QObject *parent = nullptr,
                           MonotonicClock *_clock = nullptr);
    ~Server_ProtocolHandler() override;

    [[nodiscard]] bool isDeleted() const
    {
        return deleted;
    }

    bool getAcceptsUserListChanges() const
    {
        return acceptsUserListChanges;
    }
    bool getAcceptsRoomListChanges() const
    {
        return acceptsRoomListChanges;
    }
    virtual QString getAddress() const = 0;
    virtual QString getConnectionType() const = 0;
    Server_DatabaseInterface *getDatabaseInterface() const
    {
        return databaseInterface;
    }

    /** @brief Store a fresh challenge nonce bound to @p userName for the next challenge-response login attempt. */
    void setAuthNonce(const QByteArray &nonce, const QString &userName);
    /** @brief True if nonce matches the pending one, was issued for @p userName, and is less than 60 seconds old. */
    bool isAuthNonceValid(const QByteArray &nonce, const QString &userName) const;
    /** @brief Invalidate the pending nonce (single-use). */
    void clearAuthNonce();

    int getLastCommandTime() const override;
    bool addSaidMessageSize(int size) override;
    virtual void processCommandContainer(const CommandContainer &cont);

    void sendProtocolItem(const Response &item) override;
    void sendProtocolItem(const SessionEvent &item) override;
    void sendProtocolItem(const GameEventContainer &item) override;
    void sendProtocolItem(const RoomEvent &item) override;
};

#endif
