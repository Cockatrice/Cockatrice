/**
 * @file player_info.h
 * @ingroup GameLogicPlayers
 */
//! \todo Document this file.

#ifndef COCKATRICE_PLAYER_INFO_H
#define COCKATRICE_PLAYER_INFO_H

#include <QString>
#include <libcockatrice/protocol/pb/serverinfo_user.pb.h>

class PlayerInfo
{
public:
    PlayerInfo(const ServerInfo_User &info, int id, bool local);

    ServerInfo_User userInfo;
    int id;
    bool local;

    int getId() const
    {
        return id;
    }
    ServerInfo_User const &getUserInfo() const
    {
        return userInfo;
    }

    void setLocal(bool _local)
    {
        local = _local;
    }

    bool getLocal() const
    {
        return local;
    }

    QString getName() const
    {
        return QString::fromStdString(userInfo.name());
    }
};

#endif // COCKATRICE_PLAYER_INFO_H
