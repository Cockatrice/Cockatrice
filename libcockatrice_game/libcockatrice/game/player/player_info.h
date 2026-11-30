/**
 * @file player_info.h
 * @ingroup GameLogicPlayers
 */
//! \todo Document this file.

#ifndef COCKATRICE_PLAYER_INFO_H
#define COCKATRICE_PLAYER_INFO_H

#include <QString>
#include <libcockatrice/protocol/pb/serverinfo_user.pb.h>

struct PlayerInfo
{
    int id;                   ///< In-game playerId (shared with server)
    bool isLocal;             ///< Whether this player is directly controlled by the local client
    ServerInfo_User userInfo; ///< Server userInfo of the player

    QString getName() const
    {
        return QString::fromStdString(userInfo.name());
    }
};

#endif // COCKATRICE_PLAYER_INFO_H
