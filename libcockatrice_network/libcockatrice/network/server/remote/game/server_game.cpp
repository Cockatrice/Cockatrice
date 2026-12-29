/***************************************************************************
 *   Copyright (C) 2008 by Max-Wilhelm Bruker   *
 *   brukie@laptop   *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 *   This program is distributed in the hope that it will be useful,       *
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of        *
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         *
 *   GNU General Public License for more details.                          *
 *                                                                         *
 *   You should have received a copy of the GNU General Public License     *
 *   along with this program; if not, write to the                         *
 *   Free Software Foundation, Inc.,                                       *
 *   59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.             *
 ***************************************************************************/
#include "server_game.h"

#include "../server.h"
#include "../server_database_interface.h"
#include "../server_protocolhandler.h"
#include "../server_room.h"
#include "game/game_config.h"
#include "game/server_abstract_participant.h"
#include "game/server_arrowtarget.h"
#include "game/server_deck_validation_strategy.h"
#include "game/server_game_lifecycle_strategy.h"
#include "game/server_match_result_strategy.h"
#include "libcockatrice/protocol/pb/command_move_card.pb.h"
#include "libcockatrice/protocol/pb/event_game_won.pb.h"
#include "libcockatrice/protocol/pb/game_event.pb.h"
#include "libcockatrice/protocol/pb/game_event_container.pb.h"
#include "libcockatrice/protocol/pb/response.pb.h"
#include "libcockatrice/protocol/pb/server_message.pb.h"
#include "libcockatrice/protocol/pb/serverinfo_game.pb.h"
#include "libcockatrice/protocol/pb/serverinfo_gametype.pb.h"
#include "libcockatrice/protocol/pb/serverinfo_playerproperties.pb.h"
#include "libcockatrice/protocol/pb/serverinfo_replay.pb.h"
#include "libcockatrice/protocol/pb/serverinfo_replay_match.pb.h"
#include "libcockatrice/protocol/pb/serverinfo_user.pb.h"
#include "libcockatrice/protocol/pb/session_event.pb.h"
#include "server_abstract_player.h"
#include "server_abstractuserinterface.h"
#include "server_arrow.h"
#include "server_card.h"
#include "server_cardzone.h"
#include "server_player.h"
#include "server_response_containers.h"
#include "server_spectator.h"

#include <QDebug>
#include <QElapsedTimer>
#include <QMutexLocker>
#include <QReadWriteLock>
#include <QRegularExpression>
#include <QRegularExpressionMatch>
#include <QSharedPointer>
#include <QStringList>
#include <QTimer>
#include <google/protobuf/descriptor.h>
#include <google/protobuf/message.h>
#include <libcockatrice/deck_list/deck_list.h>
#include <libcockatrice/protocol/pb/context_deck_select.pb.h>
#include <libcockatrice/protocol/pb/context_ping_changed.pb.h>
#include <libcockatrice/protocol/pb/event_delete_arrow.pb.h>
#include <libcockatrice/protocol/pb/event_game_closed.pb.h>
#include <libcockatrice/protocol/pb/event_game_host_changed.pb.h>
#include <libcockatrice/protocol/pb/event_game_joined.pb.h>
#include <libcockatrice/protocol/pb/event_game_state_changed.pb.h>
#include <libcockatrice/protocol/pb/event_join.pb.h>
#include <libcockatrice/protocol/pb/event_kicked.pb.h>
#include <libcockatrice/protocol/pb/event_leave.pb.h>
#include <libcockatrice/protocol/pb/event_player_order_changed.pb.h>
#include <libcockatrice/protocol/pb/event_player_properties_changed.pb.h>
#include <libcockatrice/protocol/pb/event_replay_added.pb.h>
#include <libcockatrice/protocol/pb/event_set_active_phase.pb.h>
#include <libcockatrice/protocol/pb/event_set_active_player.pb.h>
#include <libcockatrice/protocol/pb/game_replay.pb.h>
#include <libcockatrice/rng/rng_abstract.h>
#include <libcockatrice/utility/game_role_info.h>
#include <libcockatrice/utility/zone_names.h>
#include <qlogging.h>
#include <qnamespace.h>
#include <string>

Server_Game::Server_Game(const GameConfig &config, Server_Room *_room)
    : QObject(), room(_room), nextPlayerId(0), hostId(0), creatorInfo(new ServerInfo_User(config.creatorInfo)),
      state(State::Forming), gameId(config.gameId), description(config.description.simplified()),
      password(config.password), maxPlayers(config.maxPlayers), gameTypes(config.gameTypes), activePlayer(-1),
      activePhase(-1), onlyBuddies(config.onlyBuddies), onlyRegistered(config.onlyRegistered),
      spectatorsAllowed(config.spectatorsAllowed), spectatorsNeedPassword(config.spectatorsNeedPassword),
      spectatorsCanTalk(config.spectatorsCanTalk), spectatorsSeeEverything(config.spectatorsSeeEverything),
      startingLifeTotal(config.startingLifeTotal), shareDecklistsOnLoad(config.shareDecklistsOnLoad),
      shufflePlayers(config.shufflePlayers), inactivityCounter(0), startTimeOfThisGame(0), secondsElapsed(0),
      turnOrderReversed(false), startTime(QDateTime::currentDateTime()), pingClock(nullptr),
      deckValidationStrategy(new Server_DefaultDeckValidationStrategy),
      lifecycleStrategy(new Server_DefaultLifecycleStrategy), matchResultStrategy(new Server_NullMatchResultStrategy),
      gameMutex()
{
    currentReplay = new GameReplay;
    currentReplay->set_replay_id(room->getServer()->getDatabaseInterface()->getNextReplayId());

    connect(this, &Server_Game::sigStartGameIfReady, this, &Server_Game::doStartGameIfReady, Qt::QueuedConnection);

    getInfo(*currentReplay->mutable_game_info());

    if (room->getServer()->getGameShouldPing()) {
        pingClock = new QTimer(this);
        connect(pingClock, &QTimer::timeout, this, &Server_Game::pingClockTimeout);
        pingClock->start(1000);
    }
}

RNG_Abstract &Server_Game::getRng() const
{
    return room->getServer()->getRng();
}

void Server_Game::setState(State next)
{
    if (state == next) {
        return;
    }
    // Every edge is listed in canTransition(). A call that is not legal is a
    // bug in the lifecycle, not a condition a caller can recover from.
    Q_ASSERT(canTransition(state, next));
    state = next;
}

bool Server_Game::canTransition(State from, State to)
{
    switch (from) {
        case State::Forming:
            return to == State::Running || to == State::Closed;
        case State::Running:
            return to == State::Running || to == State::BetweenGames || to == State::Closed;
        case State::BetweenGames:
            return to == State::Running || to == State::Closed;
        case State::Closed:
            return false;
    }
    return false;
}

Server_Game::~Server_Game()
{
    room->gamesLock.lockForWrite();
    gameMutex.lock();

    setState(State::Closed);
    sendGameEventContainer(prepareGameEvent(Event_GameClosed(), -1));
    for (auto *participant : participants.values()) {
        participant->prepareDestroy();
    }
    participants.clear();

    room->removeGame(this);
    delete creatorInfo;
    creatorInfo = nullptr;

    gameMutex.unlock();
    room->gamesLock.unlock();
    currentReplay->set_duration_seconds(secondsElapsed - startTimeOfThisGame);
    replayList.append(currentReplay);
    storeGameInformation();

    for (auto *replay : replayList) {
        delete replay;
    }
    replayList.clear();

    room = nullptr;
    currentReplay = nullptr;
    creatorInfo = nullptr;

    if (pingClock) {
        delete pingClock;
        pingClock = nullptr;
    }

    qDebug() << "Server_Game destructor: gameId=" << gameId;
    deleteLater();
}

void Server_Game::storeGameInformation()
{
    const ServerInfo_Game &gameInfo = replayList.first()->game_info();

    Event_ReplayAdded replayEvent;
    ServerInfo_ReplayMatch *replayMatchInfo = replayEvent.mutable_match_info();
    replayMatchInfo->set_game_id(gameInfo.game_id());
    replayMatchInfo->set_room_name(room->getName().toStdString());
    replayMatchInfo->set_time_started(QDateTime::currentDateTime().addSecs(-secondsElapsed).toSecsSinceEpoch());
    replayMatchInfo->set_length(secondsElapsed);
    replayMatchInfo->set_game_name(gameInfo.description());

    const QStringList &allGameTypes = room->getGameTypes();
    QStringList _gameTypes;
    for (int i = gameInfo.game_types_size() - 1; i >= 0; --i) {
        _gameTypes.append(allGameTypes[gameInfo.game_types(i)]);
    }

    for (const auto &playerName : allPlayersEver) {
        replayMatchInfo->add_player_names(playerName.toStdString());
    }

    for (int i = 0; i < replayList.size(); ++i) {
        ServerInfo_Replay *replayInfo = replayMatchInfo->add_replay_list();
        replayInfo->set_replay_id(replayList[i]->replay_id());
        replayInfo->set_replay_name(gameInfo.description());
        replayInfo->set_duration(replayList[i]->duration_seconds());
    }

    SessionEvent *sessionEvent = Server_ProtocolHandler::prepareSessionEvent(replayEvent);
    Server *server = room->getServer();
    server->clientsLock.lockForRead();
    for (auto userName : allPlayersEver + allSpectatorsEver) {
        Server_AbstractUserInterface *userHandler = server->findUser(userName);
        if (userHandler && server->getStoreReplaysEnabled()) {
            userHandler->sendProtocolItem(*sessionEvent);
        }
    }
    server->clientsLock.unlock();
    delete sessionEvent;

    if (server->getStoreReplaysEnabled()) {
        server->getDatabaseInterface()->storeGameInformation(room->getName(), _gameTypes, gameInfo, allPlayersEver,
                                                             allSpectatorsEver, replayList);
    }
}

void Server_Game::pingClockTimeout()
{
    QMutexLocker locker(&gameMutex);
    ++secondsElapsed;

    GameEventStorage ges;
    ges.setGameEventContext(Context_PingChanged());

    bool allPlayersInactive = true;
    int playerCount = 0;
    for (auto *participant : participants) {
        if (participant == nullptr) {
            continue;
        }

        if (!participant->isSpectator()) {
            ++playerCount;
        }

        if (participant->updatePingTime()) {
            Event_PlayerPropertiesChanged event;
            event.mutable_player_properties()->set_ping_seconds(participant->getPingTime());
            ges.enqueueGameEvent(event, participant->getPlayerId());
        }

        if ((participant->getPingTime() != -1) &&
            (!participant->isSpectator() || participant->getPlayerId() == hostId)) {
            allPlayersInactive = false;
        }
    }
    ges.sendToGame(this);

    const int maxTime = room->getServer()->getMaxGameInactivityTime();
    if (allPlayersInactive) {
        if (((maxTime > 0) && (++inactivityCounter >= maxTime)) || (playerCount < maxPlayers)) {
            deleteLater();
        }
    } else {
        inactivityCounter = 0;
    }
}

QMap<int, Server_AbstractPlayer *> Server_Game::getPlayers() const // copies pointers to new map
{
    QMap<int, Server_AbstractPlayer *> players;
    QMutexLocker locker(&gameMutex);
    for (int id : participants.keys()) {
        auto *participant = participants[id];
        if (!participant->isSpectator()) {
            players[id] = static_cast<Server_AbstractPlayer *>(participant);
        }
    }
    return players;
}

Server_AbstractPlayer *Server_Game::getPlayer(int id) const
{
    auto *participant = participants.value(id);
    if (participant && !participant->isSpectator()) {
        return static_cast<Server_AbstractPlayer *>(participant);
    } else {
        return nullptr;
    }
}

int Server_Game::getPlayerCount() const
{
    return participants.size() - getSpectatorCount();
}

int Server_Game::getCardsInGame() const
{
    QMutexLocker locker(&gameMutex);

    int result = 0;
    for (auto *player : getPlayers()) {
        result += player->getCardCount();
    }
    return result;
}

int Server_Game::getSpectatorCount() const
{
    QMutexLocker locker(&gameMutex);

    int result = 0;
    for (Server_AbstractParticipant *participant : participants.values()) {
        if (participant->isSpectator()) {
            ++result;
        }
    }
    return result;
}

QList<Server_AbstractParticipant *> Server_Game::getParticipantsInSeatOrder() const
{
    // Players in seat order first (fall back to id order for seats predating
    // seatOrder), then spectators. Player ids are stable; only the ordering
    // changes on shuffle/reorder.
    QList<Server_AbstractParticipant *> ordered;
    ordered.reserve(participants.size());
    for (int id : seatOrder) {
        auto *participant = participants.value(id, nullptr);
        if (participant && !participant->isSpectator() && !ordered.contains(participant)) {
            ordered.append(participant);
        }
    }
    for (auto *participant : participants.values()) {
        if (!participant->isSpectator() && !ordered.contains(participant)) {
            ordered.append(participant);
        }
    }
    for (auto *participant : participants.values()) {
        if (participant->isSpectator()) {
            ordered.append(participant);
        }
    }
    return ordered;
}

Event_GameStateChanged Server_Game::createGameStateChangedEvent(Server_AbstractParticipant *recipient,
                                                                bool omniscient,
                                                                bool withUserInfo) const
{
    Event_GameStateChanged event;

    event.set_seconds_elapsed(secondsElapsed);
    if (getGameStarted()) {
        event.set_game_started(true);
        event.set_active_player_id(0);
        event.set_active_phase(0);
    } else {
        event.set_game_started(false);
    }

    // Emit the player list in seat order so every client (including old ones
    // that ignore Event_PlayerOrderChanged) sees the current seating. Player
    // ids are stable; only this ordering changes on shuffle/reorder.
    QList<Server_AbstractParticipant *> ordered = getParticipantsInSeatOrder();
    for (Server_AbstractParticipant *participant : ordered) {
        participant->getInfo(event.add_player_list(), recipient, omniscient, withUserInfo);
    }

    if (recipient != nullptr) {
        event.set_local_player_id(recipient->getPlayerId());
    }

    return event;
}

void Server_Game::sendGameStateToPlayers()
{
    // game state information for replay and omniscient spectators
    Event_GameStateChanged omniscientEvent = createGameStateChangedEvent(nullptr, true, true);

    GameEventContainer *replayCont = prepareGameEvent(omniscientEvent, -1);
    replayCont->set_seconds_elapsed(secondsElapsed - startTimeOfThisGame);
    replayCont->clear_game_id();
    currentReplay->add_event_list()->CopyFrom(*replayCont);
    delete replayCont;

    // If spectators are not omniscient, we need an additional createGameStateChangedEvent call, otherwise we can use
    // the data we used for the replay. All spectators are equal, so we don't need to make a createGameStateChangedEvent
    // call for each one.
    Event_GameStateChanged spectatorNormalEvent = createGameStateChangedEvent(nullptr, false, true);

    // send game state info to clients according to their role in the game
    for (auto *participant : participants.values()) {
        GameEventContainer *gec;
        if (participant->isSpectator()) {
            if (spectatorsSeeEverything || participant->isJudge()) {
                gec = prepareGameEvent(omniscientEvent, -1);
            } else {
                gec = prepareGameEvent(spectatorNormalEvent, -1);
            }
        } else {
            Event_GameStateChanged event = createGameStateChangedEvent(participant, participant->isJudge(), true);

            gec = prepareGameEvent(event, -1);
        }
        participant->sendGameEvent(*gec);
        delete gec;
    }
}

void Server_Game::doStartGameIfReady(bool forceStartGame)
{
    Server_DatabaseInterface *databaseInterface = room->getServer()->getDatabaseInterface();
    QMutexLocker locker(&gameMutex);

    // A queued start can arrive while the closed game is waiting for deleteLater.
    if (state == State::Closed) {
        return;
    }

    if (getPlayerCount() < maxPlayers && !forceStartGame) {
        return;
    }

    auto players = getPlayers();
    for (auto *player : players.values()) {
        if (!player->getReadyStart()) {
            if (forceStartGame) {
                // Player is not ready to start, so kick them
                //! \todo Move them to Spectators instead.
                kickParticipant(player->getPlayerId());
            } else {
                return;
            }
        }
    }

    // Only actual starts are timed. The early returns above are no-ops.
    QElapsedTimer startupTimer;
    startupTimer.start();
    players = getPlayers(); // players could have been kicked, get new list of players
    if (lifecycleStrategy->onGameStarting(this) == Server_GameLifecycleStrategy::StartAction::Handled) {
        locker.unlock();
        return;
    }

    if (shufflePlayers && players.size() > 1) {
        shufflePlayerSeats();
        players = getPlayers();
    }

    for (Server_AbstractPlayer *player : players.values()) {
        player->setupZones();
    }

    // A start from `BetweenGames` finishes the previous match's replay and
    // opens the next one, while the first start has nothing to rotate. The
    // state carries that distinction into the edge into `Running`.
    const bool continuing = state != State::Forming;

    setState(State::Running);
    for (auto *player : players.values()) {
        player->setConceded(false);
        player->setReadyStart(false);
    }

    if (continuing) {
        currentReplay->set_duration_seconds(secondsElapsed - startTimeOfThisGame);
        replayList.append(currentReplay);
        currentReplay = new GameReplay;
        currentReplay->set_replay_id(databaseInterface->getNextReplayId());
        ServerInfo_Game *gameInfo = currentReplay->mutable_game_info();
        getInfo(*gameInfo);
        gameInfo->set_started(false);

        Event_GameStateChanged omniscientEvent = createGameStateChangedEvent(nullptr, true, true);

        GameEventContainer *replayCont = prepareGameEvent(omniscientEvent, -1);
        replayCont->set_seconds_elapsed(0);
        replayCont->clear_game_id();
        currentReplay->add_event_list()->CopyFrom(*replayCont);
        delete replayCont;

        startTimeOfThisGame = secondsElapsed;
    }

    sendGameStateToPlayers();

    activePlayer = -1;
    nextTurn();
    room->getServer()->observeGameStartDurationMs(startupTimer.nsecsElapsed() / 1000000);

    locker.unlock();

    ServerInfo_Game gameInfo;
    gameInfo.set_room_id(room->getId());
    gameInfo.set_game_id(gameId);
    gameInfo.set_started(true);
    emit gameInfoChanged(gameInfo);
}

void Server_Game::startGameIfReady(bool forceStartGame)
{
    emit sigStartGameIfReady(forceStartGame);
}

void Server_Game::shufflePlayerSeats()
{
    QMutexLocker locker(&gameMutex);

    // Collect players in current seat order (fall back to id order for seats
    // predating seatOrder). Spectators keep their seats.
    QList<Server_AbstractParticipant *> players;
    for (int id : seatOrder) {
        auto *participant = participants.value(id, nullptr);
        if (participant && !participant->isSpectator()) {
            players.append(participant);
        }
    }
    for (auto *participant : participants.values()) {
        if (!participant->isSpectator() && !players.contains(participant)) {
            players.append(participant);
        }
    }
    QList<Server_AbstractParticipant *> spectators;
    for (auto *participant : participants.values()) {
        if (participant->isSpectator()) {
            spectators.append(participant);
        }
    }

    // Fisher-Yates shuffle of the players.
    QList<Server_AbstractParticipant *> shuffledPlayers;
    while (!players.isEmpty()) {
        const int index = getRng().rand(0, players.size() - 1);
        shuffledPlayers.append(players.takeAt(index));
    }

    reseatPlayers(shuffledPlayers + spectators, true);
}

void Server_Game::reorderPlayerSeats(const QList<QString> &orderedNames)
{
    QMutexLocker locker(&gameMutex);

    // Collect players in current seat order (fall back to id order for seats
    // predating seatOrder). Spectators keep their seats.
    QList<Server_AbstractParticipant *> players;
    for (int id : seatOrder) {
        auto *participant = participants.value(id, nullptr);
        if (participant && !participant->isSpectator()) {
            players.append(participant);
        }
    }
    for (auto *participant : participants.values()) {
        if (!participant->isSpectator() && !players.contains(participant)) {
            players.append(participant);
        }
    }
    QList<Server_AbstractParticipant *> spectators;
    for (auto *participant : participants.values()) {
        if (participant->isSpectator()) {
            spectators.append(participant);
        }
    }

    // Order the players according to the given names, appending any player that
    // was not listed (should not happen) in their current seat order.
    QList<Server_AbstractParticipant *> orderedPlayers;
    QSet<Server_AbstractParticipant *> placed;
    for (const QString &name : orderedNames) {
        for (auto *participant : players) {
            if (!placed.contains(participant) && (QString::fromStdString(participant->getUserInfo()->name()) == name)) {
                orderedPlayers.append(participant);
                placed.insert(participant);
                break;
            }
        }
    }
    for (auto *participant : players) {
        if (!placed.contains(participant)) {
            orderedPlayers.append(participant);
        }
    }

    reseatPlayers(orderedPlayers + spectators, false);
}

void Server_Game::reseatPlayers(const QList<Server_AbstractParticipant *> &orderedParticipants, bool randomized)
{
    QMutexLocker locker(&gameMutex);

    // Keep player ids stable and only reorder the seating/turn order. Changing
    // ids would break old clients (stale localPlayerId from Event_GameJoined
    // duplicates their own seat as an opponent), invalidate the home-server
    // per-user game/seat mapping used for ISL command routing, and orphan the
    // host id. All of those maps stay valid because ids never change here.
    // The current host therefore keeps its id and needs no re-key tracking.
    seatOrder.clear();
    for (auto *participant : orderedParticipants) {
        if (!participant->isSpectator()) {
            seatOrder.append(participant->getPlayerId());
        }
    }

    // Broadcast the new seating order so that every client can display it.
    Event_PlayerOrderChanged event;
    for (auto *participant : orderedParticipants) {
        if (!participant->isSpectator()) {
            event.add_player_names(QString::fromStdString(participant->getUserInfo()->name()).toStdString());
        }
    }
    event.set_randomized(randomized);
    sendGameEventContainer(prepareGameEvent(event, -1));
}

void Server_Game::stopGameIfFinished()
{
    QMutexLocker locker(&gameMutex);

    int playing = 0;
    Server_AbstractPlayer *lastPlayer = nullptr;
    auto players = getPlayers();
    for (auto *player : players.values()) {
        if (!player->getConceded()) {
            ++playing;
            lastPlayer = player;
        }
    }
    if (playing > 1) {
        return;
    }
    const int winnerId = (playing == 1 && lastPlayer != nullptr) ? lastPlayer->getPlayerId() : -1;
    if (winnerId != -1) {
        Event_GameWon event;
        event.set_winner_id(winnerId);
        sendGameEventContainer(prepareGameEvent(event, winnerId));
    }

    if (state == State::Running) {
        setState(State::BetweenGames);
    }

    for (auto *player : players.values()) {
        player->clearZones();
        player->setConceded(false);
    }

    sendGameStateToPlayers();

    bool matchDecided = matchResultStrategy->onGameFinished(this, playing, lastPlayer);
    if (matchDecided) {
        locker.unlock();

        sendGameEventContainer(prepareGameEvent(Event_GameClosed(), -1));
        setState(State::Closed);
        deleteLater();
        return;
    }

    locker.unlock();

    ServerInfo_Game gameInfo;
    gameInfo.set_room_id(room->getId());
    gameInfo.set_game_id(gameId);
    gameInfo.set_started(false);
    emit gameInfoChanged(gameInfo);
}

Response::ResponseCode Server_Game::checkJoin(ServerInfo_User *user,
                                              const QString &_password,
                                              const GameRoleInfo &roleInfo,
                                              bool overrideRestrictions)
{
    Server_DatabaseInterface *databaseInterface = room->getServer()->getDatabaseInterface();
    for (auto *participant : participants.values()) {
        if (participant->getUserInfo()->name() == user->name()) {
            return Response::RespContextError;
        }
    }

    // join_as_judge grants referee tools, so it requires the judge flag itself; the staff
    // override below deliberately does not grant it.
    if (roleInfo.isJudge && !(user->user_level() & ServerInfo_User::IsJudge)) {
        return Response::RespUserLevelTooLow;
    }

    // Moderators and judges may skip the game's entry restrictions, but only when the
    // request opts in. Seat limits below are never overridden.
    const bool isStaff = user->user_level() & (ServerInfo_User::IsModerator | ServerInfo_User::IsJudge);
    const bool staffOverridesRestrictions = overrideRestrictions && isStaff;

    if (!staffOverridesRestrictions) {
        const bool passwordNotRequired = roleInfo.isSpectator && !spectatorsNeedPassword;
        if (_password != password && !passwordNotRequired) {
            return Response::RespWrongPassword;
        }

        const bool isRegistered = user->user_level() & ServerInfo_User::IsRegistered;
        if (onlyRegistered && !isRegistered) {
            return Response::RespUserLevelTooLow;
        }

        const bool isCreator = user->name() == creatorInfo->name();
        if (onlyBuddies && !isCreator &&
            !databaseInterface->isInBuddyList(QString::fromStdString(creatorInfo->name()),
                                              QString::fromStdString(user->name()))) {
            return Response::RespOnlyBuddies;
        }

        if (databaseInterface->isInIgnoreList(QString::fromStdString(creatorInfo->name()),
                                              QString::fromStdString(user->name()))) {
            return Response::RespInIgnoreList;
        }

        if (roleInfo.isSpectator && !spectatorsAllowed) {
            return Response::RespSpectatorsNotAllowed;
        }
    }
    if (!roleInfo.isSpectator && (getGameStarted() || (getPlayerCount() >= getMaxPlayers()))) {
        return Response::RespGameFull;
    }

    return Response::RespOk;
}

bool Server_Game::containsUser(const QString &userName) const
{
    QMutexLocker locker(&gameMutex);

    for (auto *participant : participants.values()) {
        if (participant->getUserInfo()->name() == userName.toStdString()) {
            return true;
        }
    }
    return false;
}

void Server_Game::addPlayer(Server_AbstractUserInterface *userInterface,
                            ResponseContainer &rc,
                            const GameRoleInfo &roleInfo,
                            bool broadcastUpdate)
{
    QMutexLocker locker(&gameMutex);

    Server_AbstractParticipant *newParticipant;
    if (roleInfo.isSpectator) {
        newParticipant = new Server_Spectator(this, nextPlayerId++, userInterface->copyUserInfo(true, true, true),
                                              roleInfo.isJudge, userInterface);
    } else {
        newParticipant = new Server_Player(this, nextPlayerId++, userInterface->copyUserInfo(true, true, true),
                                           roleInfo.isJudge, userInterface);
    }

    newParticipant->moveToThread(thread());

    Event_Join joinEvent;
    newParticipant->getProperties(*joinEvent.mutable_player_properties(), true);
    sendGameEventContainer(prepareGameEvent(joinEvent, -1));

    const QString playerName = QString::fromStdString(newParticipant->getUserInfo()->name());
    participants.insert(newParticipant->getPlayerId(), newParticipant);
    if (roleInfo.isSpectator) {
        allSpectatorsEver.insert(playerName);
    } else {
        allPlayersEver.insert(playerName);
        seatOrder.append(newParticipant->getPlayerId());

        // if the original creator of the game joins, give them host status back
        //! \todo Transferring host to spectators has side effects.
        if (newParticipant->getUserInfo()->name() == creatorInfo->name()) {
            hostId = newParticipant->getPlayerId();
            sendGameEventContainer(prepareGameEvent(Event_GameHostChanged(), hostId));
        }
    }

    if (broadcastUpdate) {
        ServerInfo_Game gameInfo;
        getInfo(gameInfo);
        emit gameInfoChanged(gameInfo);
    }

    if ((newParticipant->getUserInfo()->user_level() & ServerInfo_User::IsRegistered) && !roleInfo.isSpectator) {
        room->getServer()->addPersistentPlayer(playerName, room->getId(), gameId, newParticipant->getPlayerId());
    }

    userInterface->playerAddedToGame(gameId, room->getId(), newParticipant->getPlayerId());

    createGameJoinedEvent(newParticipant, rc, false);
}

void Server_Game::removeParticipant(Server_AbstractParticipant *participant, Event_Leave::LeaveReason reason)
{
    room->getServer()->removePersistentPlayer(QString::fromStdString(participant->getUserInfo()->name()), room->getId(),
                                              gameId, participant->getPlayerId());
    participants.remove(participant->getPlayerId());
    seatOrder.removeAll(participant->getPlayerId());

    bool spectator = participant->isSpectator();
    GameEventStorage ges;
    if (!spectator) {
        auto *player = static_cast<Server_AbstractPlayer *>(participant);
        removeArrowsRelatedToPlayer(ges, player);
        unattachCards(ges, player);
    }

    Event_Leave event;
    event.set_reason(reason);
    ges.enqueueGameEvent(event, participant->getPlayerId());
    ges.sendToGame(this);

    bool playerActive = activePlayer == participant->getPlayerId();
    bool playerHost = hostId == participant->getPlayerId();
    participant->prepareDestroy();

    if (playerHost) {
        // Pass host to the next player in seat order so the game always keeps
        // a host while players remain.
        int newHostId = -1;
        for (int id : seatOrder) {
            if (participants.contains(id)) {
                newHostId = id;
                break;
            }
        }
        if (newHostId == -1) {
            for (auto *otherPlayer : getPlayers().values()) {
                newHostId = otherPlayer->getPlayerId();
                break;
            }
        }
        if (newHostId != -1) {
            hostId = newHostId;
            sendGameEventContainer(prepareGameEvent(Event_GameHostChanged(), hostId));
        } else {
            setState(State::Closed);
            deleteLater();
            return;
        }
    }
    if (!spectator) {
        stopGameIfFinished();
        if (getGameStarted() && playerActive) {
            nextTurn();
        }
    }

    ServerInfo_Game gameInfo;
    getInfo(gameInfo);
    emit gameInfoChanged(gameInfo);
}

void Server_Game::removeArrowsRelatedToPlayer(GameEventStorage &ges, Server_AbstractPlayer *player)
{
    QMutexLocker locker(&gameMutex);

    // Remove all arrows of other players pointing to the player being removed or to one of his cards.
    // Also remove all arrows starting at one of his cards. This is necessary since players can create
    // arrows that start at another person's cards.
    for (Server_AbstractPlayer *anyPlayer : getPlayers().values()) {
        QList<Server_Arrow *> toDelete;
        for (auto *arrow : anyPlayer->getArrows().values()) {
            auto *targetCard = qobject_cast<Server_Card *>(arrow->getTargetItem());
            if (targetCard) {
                if (targetCard->getZone() != nullptr && targetCard->getZone()->getPlayer() == player) {
                    toDelete.append(arrow);
                }
            } else if (arrow->getTargetItem() == player) {
                toDelete.append(arrow);
            }

            // Don't use else here! It has to happen regardless of whether targetCard == 0.
            if (arrow->getStartCard()->getZone() != nullptr &&
                arrow->getStartCard()->getZone()->getPlayer() == player) {
                toDelete.append(arrow);
            }
        }
        for (auto *arrow : toDelete) {
            Event_DeleteArrow event;
            event.set_arrow_id(arrow->getId());
            ges.enqueueGameEvent(event, anyPlayer->getPlayerId());

            anyPlayer->deleteArrow(arrow->getId());
        }
    }
}

void Server_Game::unattachCards(GameEventStorage &ges, Server_AbstractPlayer *player)
{
    QMutexLocker locker(&gameMutex);

    for (auto zone : player->getZones()) {
        for (auto card : zone->getCards()) {
            // Make a copy of the list because the original one gets modified during the loop
            QList<Server_Card *> attachedCards = card->getAttachedCards();
            for (Server_Card *attachedCard : attachedCards) {
                auto otherPlayer = attachedCard->getZone()->getPlayer();
                // do not modify the current player's zone!
                // this would cause the current card iterator to be invalidated!
                // we only have to return cards owned by other players
                // because the current player is leaving the game anyway
                if (otherPlayer != player) {
                    otherPlayer->unattachCard(ges, attachedCard);
                }
            }
        }
    }
}

bool Server_Game::kickParticipant(int playerId)
{
    QMutexLocker locker(&gameMutex);

    auto *participant = participants.value(playerId);
    if (!participant) {
        return false;
    }

    GameEventContainer *gec = prepareGameEvent(Event_Kicked(), -1);
    participant->sendGameEvent(*gec);
    delete gec;

    removeParticipant(participant, Event_Leave::USER_KICKED);

    return true;
}

void Server_Game::setActivePlayer(int _activePlayer)
{
    QMutexLocker locker(&gameMutex);

    removeArrows(0, true);

    activePlayer = _activePlayer;

    Event_SetActivePlayer event;
    event.set_active_player_id(activePlayer);
    sendGameEventContainer(prepareGameEvent(event, -1));

    setActivePhase(0);
}

void Server_Game::setActivePhase(int newPhase)
{
    QMutexLocker locker(&gameMutex);

    removeArrows(newPhase);
    activePhase = newPhase;

    Event_SetActivePhase event;
    event.set_phase(activePhase);
    sendGameEventContainer(prepareGameEvent(event, -1));
}

qint64 Server_Game::generateArrowId()
{
    return nextArrowId++;
}

void Server_Game::removeArrows(int newPhase, bool force)
{
    QMutexLocker locker(&gameMutex);

    for (auto *anyPlayer : getPlayers().values()) {
        for (auto *arrowToDelete : anyPlayer->getArrows().values()) { // values creates a copy
            if (force || arrowToDelete->checkPhaseDeletion(newPhase)) {
                Event_DeleteArrow event;
                event.set_arrow_id(arrowToDelete->getId());
                sendGameEventContainer(prepareGameEvent(event, anyPlayer->getPlayerId()));

                anyPlayer->deleteArrow(arrowToDelete->getId());
            }
        }
    }
}

void Server_Game::nextTurn()
{
    QMutexLocker locker(&gameMutex);

    if (participants.isEmpty()) {
        qWarning() << "Server_Game::nextTurn was called while players is empty; gameId = " << gameId;
        return;
    }

    auto players = getPlayers();
    // Advance in seat order, not id order, so shuffles/reorders change the
    // turn sequence while ids stay stable.
    QList<int> keys;
    keys.reserve(players.size());
    for (int id : seatOrder) {
        if (players.contains(id)) {
            keys.append(id);
        }
    }
    for (int id : players.keys()) {
        if (!keys.contains(id)) {
            keys.append(id);
        }
    }
    int listPos = -1;
    if (activePlayer != -1) {
        listPos = keys.indexOf(activePlayer);
    }
    do {
        if (turnOrderReversed) {
            --listPos;
            if (listPos < 0) {
                listPos = keys.size() - 1;
            }
        } else {
            ++listPos;
            if (listPos == keys.size()) {
                listPos = 0;
            }
        }
    } while (players.value(keys[listPos])->getConceded());

    setActivePlayer(keys[listPos]);
}

void Server_Game::createGameJoinedEvent(Server_AbstractParticipant *joiningParticipant,
                                        ResponseContainer &rc,
                                        bool resuming)
{
    Event_GameJoined event1;
    getInfo(*event1.mutable_game_info());
    event1.set_host_id(hostId);
    event1.set_player_id(joiningParticipant->getPlayerId());
    event1.set_spectator(joiningParticipant->isSpectator());
    event1.set_judge(joiningParticipant->isJudge());
    event1.set_resuming(resuming);
    if (resuming) {
        const QStringList &allGameTypes = room->getGameTypes();
        for (int i = 0; i < allGameTypes.size(); ++i) {
            ServerInfo_GameType *newGameType = event1.add_game_types();
            newGameType->set_game_type_id(i);
            newGameType->set_description(allGameTypes[i].toStdString());
        }
    }
    rc.enqueuePostResponseItem(ServerMessage::SESSION_EVENT, Server_AbstractUserInterface::prepareSessionEvent(event1));

    Event_GameStateChanged event2;
    event2.set_seconds_elapsed(secondsElapsed);
    event2.set_game_started(getGameStarted());
    event2.set_active_player_id(activePlayer);
    event2.set_active_phase(activePhase);

    bool omniscient = (joiningParticipant->isSpectator() && spectatorsSeeEverything) || joiningParticipant->isJudge();
    for (auto *participant : getParticipantsInSeatOrder()) {
        participant->getInfo(event2.add_player_list(), joiningParticipant, omniscient, true);
    }

    rc.enqueuePostResponseItem(ServerMessage::GAME_EVENT_CONTAINER, prepareGameEvent(event2, -1));

    // A newly joined player never saw the "Player X has loaded a deck" messages
    // (they are only broadcast when a deck is selected), so replay a deck-select
    // context for every player that already has a deck loaded. It is delivered
    // privately to the joining participant, whose client renders it as a log
    // entry in the same way as a fresh deck selection. Skipped on reconnect
    // (resuming) — the player already saw these — and once the game has started,
    // when the message is no longer useful and would only spam the log.
    if (!resuming && !getGameStarted()) {
        for (auto *participant : participants.values()) {
            if (participant == joiningParticipant) {
                continue;
            }
            auto *deckOwner = qobject_cast<Server_Player *>(participant);
            if (deckOwner == nullptr) {
                continue;
            }
            const DeckList *deckList = deckOwner->getDeckList();
            if (deckList == nullptr) {
                continue;
            }

            Event_PlayerPropertiesChanged event;
            event.mutable_player_properties()->set_sideboard_locked(deckOwner->getSideboardLocked());
            event.mutable_player_properties()->set_deck_hash(deckList->getDeckHash().toStdString());

            Context_DeckSelect deckSelect;
            deckSelect.set_deck_hash(deckList->getDeckHash().toStdString());
            deckSelect.set_sideboard_size(deckList->getSideboardSize());
            if (getShareDecklistsOnLoad()) {
                deckSelect.set_deck_list(deckList->writeToString_Native().toStdString());
            }

            GameEventContext context;
            context.GetReflection()
                ->MutableMessage(&context, deckSelect.GetDescriptor()->FindExtensionByName("ext"))
                ->CopyFrom(deckSelect);

            rc.enqueuePostResponseItem(ServerMessage::GAME_EVENT_CONTAINER,
                                       prepareGameEvent(event, deckOwner->getPlayerId(), &context));
        }
    }
}

bool Server_Game::canSeePrivateEventsFor(const Server_AbstractParticipant *participant, int privatePlayerId) const
{
    return participant->getPlayerId() == privatePlayerId               // same player
           || participant->isJudge()                                   // judges see everything
           || (participant->isSpectator() && spectatorsSeeEverything); // spectators see everything
}

void Server_Game::sendGameEventContainer(GameEventContainer *cont,
                                         GameEventStorageItem::EventRecipients recipients,
                                         int privatePlayerId)
{
    QMutexLocker locker(&gameMutex);

    cont->set_game_id(gameId);
    for (auto *participant : participants.values()) {
        const bool playerPrivate = canSeePrivateEventsFor(participant, privatePlayerId);
        if ((recipients.testFlag(GameEventStorageItem::SendToPrivate) && playerPrivate) ||
            (recipients.testFlag(GameEventStorageItem::SendToOthers) && !playerPrivate)) {
            participant->sendGameEvent(*cont);
        }
    }
    if (recipients.testFlag(GameEventStorageItem::SendToPrivate)) {
        cont->set_seconds_elapsed(secondsElapsed - startTimeOfThisGame);
        cont->clear_game_id();
        currentReplay->add_event_list()->CopyFrom(*cont);
    }

    delete cont;
}

GameEventContainer *
Server_Game::prepareGameEvent(const ::google::protobuf::Message &gameEvent, int playerId, GameEventContext *context)
{
    auto *cont = new GameEventContainer;
    cont->set_game_id(gameId);
    if (context) {
        cont->mutable_context()->CopyFrom(*context);
    }
    GameEvent *event = cont->add_event_list();
    if (playerId != -1) {
        event->set_player_id(playerId);
    }
    event->GetReflection()
        ->MutableMessage(event, gameEvent.GetDescriptor()->FindExtensionByName("ext"))
        ->CopyFrom(gameEvent);
    return cont;
}

void Server_Game::getInfo(ServerInfo_Game &result) const
{
    QMutexLocker locker(&gameMutex);

    result.set_room_id(room->getId());
    result.set_game_id(gameId);
    if (isGameClosed()) {
        result.set_closed(true);
    } else {
        for (auto type : gameTypes) {
            result.add_game_types(type);
        }

        result.set_max_players(getMaxPlayers());
        result.set_description(getDescription().toStdString());
        result.set_with_password(!getPassword().isEmpty());
        result.set_player_count(getPlayerCount());
        result.set_started(getGameStarted());
        result.mutable_creator_info()->CopyFrom(*getCreatorInfo());
        const Server_AbstractParticipant *host = participants.value(hostId, nullptr);
        if (host != nullptr) {
            host->copyUserInfo(*result.mutable_host_info(), false);
        } else {
            result.mutable_host_info()->CopyFrom(*getCreatorInfo());
        }
        result.set_only_buddies(onlyBuddies);
        result.set_only_registered(onlyRegistered);
        result.set_spectators_allowed(getSpectatorsAllowed());
        result.set_spectators_need_password(getSpectatorsNeedPassword());
        result.set_spectators_can_chat(spectatorsCanTalk);
        result.set_spectators_omniscient(spectatorsSeeEverything);
        result.set_share_decklists_on_load(shareDecklistsOnLoad);
        result.set_shuffle_players(shufflePlayers);
        result.set_spectators_count(getSpectatorCount());
        result.set_start_time(startTime.toSecsSinceEpoch());
    }
}

void Server_Game::returnCardsFromPlayer(GameEventStorage &ges, Server_AbstractPlayer *player)
{
    QMutexLocker locker(&gameMutex);
    // Return cards to their rightful owners before conceding the game
    static const QRegularExpression ownerRegex{"Owner: ?([^\n]+)"};
    const auto &playerTable = player->getZones().value(ZoneNames::TABLE);
    for (const auto &card : playerTable->getCards()) {
        if (card == nullptr) {
            continue;
        }

        const auto &regexResult = ownerRegex.match(card->getAnnotation());
        if (!regexResult.hasMatch()) {
            continue;
        }

        CardToMove cardToMove;
        cardToMove.set_card_id(card->getId());

        for (const auto *otherPlayer : getPlayers()) {
            if (otherPlayer == nullptr || otherPlayer->getUserInfo() == nullptr) {
                continue;
            }

            const auto &ownerToReturnTo = regexResult.captured(1);
            const auto &correctOwner = QString::compare(QString::fromStdString(otherPlayer->getUserInfo()->name()),
                                                        ownerToReturnTo, Qt::CaseInsensitive) == 0;
            if (!correctOwner) {
                continue;
            }

            const auto &targetZone = otherPlayer->getZones().value(ZoneNames::TABLE);

            if (playerTable == nullptr || targetZone == nullptr) {
                continue;
            }

            player->moveCard(ges, playerTable, QList<const CardToMove *>() << &cardToMove, targetZone, 0, 0, false);
            break;
        }
    }
}

void Server_Game::setDeckValidationStrategy(Server_DeckValidationStrategy *strategy)
{
    deckValidationStrategy.reset(strategy);
}
