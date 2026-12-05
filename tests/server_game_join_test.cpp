/** @file server_game_join_test.cpp
 *  @brief Tests for the moderator/judge game-entry restriction override in Server_Game::checkJoin.
 *  @ingroup Tests
 */

#include "game/game_config.h"
#include "game/server_game.h"
#include "libcockatrice/protocol/pb/response.pb.h"
#include "libcockatrice/server/dev/servatrice_in_memory_database_interface.h"
#include "server.h"
#include "server_room.h"

#include <QList>
#include <QString>
#include <gtest/gtest.h>
#include <libcockatrice/protocol/pb/serverinfo_user.pb.h>
#include <libcockatrice/rng/rng_abstract.h>
#include <libcockatrice/utility/game_role_info.h>
#include <string>
#include <utility>

RNG_Abstract *rng = nullptr; // referenced by the server_remote library

namespace
{

class FakeServer : public Server
{
public:
    FakeServer()
    {
        setDatabaseInterface(new Servatrice_InMemoryDatabaseInterface());
    }
};

class GameJoinOverrideTest : public ::testing::Test
{
protected:
    FakeServer server;
    Server_Room room{0, 0, "", "", "", "", false, "", {}, &server};
    ServerInfo_User creator;
    ServerInfo_User plainUser;
    ServerInfo_User unregisteredJudge;
    ServerInfo_User moderator;
    ServerInfo_User judge;
    Server_Game *game = nullptr;

    void SetUp() override
    {
        creator.set_name("creator");
        creator.set_user_level(ServerInfo_User::IsUser | ServerInfo_User::IsRegistered);
        plainUser.set_name("plain-user");
        plainUser.set_user_level(ServerInfo_User::IsUser | ServerInfo_User::IsRegistered);
        unregisteredJudge.set_name("unregistered-judge");
        unregisteredJudge.set_user_level(ServerInfo_User::IsUser | ServerInfo_User::IsJudge);
        moderator.set_name("moderator");
        moderator.set_user_level(ServerInfo_User::IsUser | ServerInfo_User::IsRegistered |
                                 ServerInfo_User::IsModerator);
        judge.set_name("judge");
        judge.set_user_level(ServerInfo_User::IsUser | ServerInfo_User::IsRegistered | ServerInfo_User::IsJudge);
    }

    void TearDown() override
    {
        delete game;
    }

    Server_Game *makeGame(bool passwordProtected, bool onlyRegistered, bool onlyBuddies, bool spectatorsAllowed)
    {
        GameConfig config{.creatorInfo = creator,
                          .gameId = 1,
                          .description = QString(),
                          .password = passwordProtected ? "secret" : QString(),
                          .maxPlayers = 2,
                          .gameTypes = QList<int>(),
                          .onlyBuddies = onlyBuddies,
                          .onlyRegistered = onlyRegistered,
                          .spectatorsAllowed = spectatorsAllowed,
                          .spectatorsNeedPassword = true,
                          .spectatorsCanTalk = false,
                          .spectatorsSeeEverything = false,
                          .startingLifeTotal = 20,
                          .shareDecklistsOnLoad = false};
        return new Server_Game(config, &room);
    }
};

TEST_F(GameJoinOverrideTest, StaffBypassPasswordRestriction)
{
    game = makeGame(true, false, false, true);

    // A plain user cannot override the password even with the override flag set.
    EXPECT_EQ(game->checkJoin(&plainUser, "wrong", {}, true), Response::RespWrongPassword);
    // Moderators and judges may enter any game regardless of the password.
    EXPECT_EQ(game->checkJoin(&moderator, "wrong", {}, true), Response::RespOk);
    EXPECT_EQ(game->checkJoin(&judge, "wrong", {}, true), Response::RespOk);
    // Without the override flag judges are still subject to the password.
    EXPECT_EQ(game->checkJoin(&judge, "wrong", {.isJudge = true}, false), Response::RespWrongPassword);
    EXPECT_EQ(game->checkJoin(&judge, "secret", {.isJudge = true}, false), Response::RespOk);
}

TEST_F(GameJoinOverrideTest, StaffBypassRegisteredOnlyRestriction)
{
    game = makeGame(false, true, false, true);

    // Without the override flag the only-registered restriction still applies.
    EXPECT_EQ(game->checkJoin(&unregisteredJudge, QString(), {}, false), Response::RespUserLevelTooLow);
    // An unregistered judge may enter when overriding restrictions.
    EXPECT_EQ(game->checkJoin(&unregisteredJudge, QString(), {}, true), Response::RespOk);
}

TEST_F(GameJoinOverrideTest, StaffBypassBuddiesOnlyRestriction)
{
    game = makeGame(false, false, true, true);

    // A plain user who is not on the creator's buddy list gets rejected.
    EXPECT_EQ(game->checkJoin(&plainUser, QString(), {}, true), Response::RespOnlyBuddies);
    // Moderators and judges bypass the buddies-only restriction.
    EXPECT_EQ(game->checkJoin(&moderator, QString(), {}, true), Response::RespOk);
    EXPECT_EQ(game->checkJoin(&judge, QString(), {}, true), Response::RespOk);
}

TEST_F(GameJoinOverrideTest, StaffBypassSpectatorsNotAllowedRestriction)
{
    game = makeGame(false, false, false, false);

    // A plain user cannot spectate when the game disallows spectators.
    EXPECT_EQ(game->checkJoin(&plainUser, QString(), {.isSpectator = true}, false), Response::RespSpectatorsNotAllowed);
    // Moderators and judges may spectate any game regardless of the password
    // and the spectator restriction.
    EXPECT_EQ(game->checkJoin(&moderator, "wrong", {.isSpectator = true}, true), Response::RespOk);
    EXPECT_EQ(game->checkJoin(&judge, "wrong", {.isSpectator = true}, true), Response::RespOk);
}

TEST_F(GameJoinOverrideTest, JudgeOverrideDoesNotGrantJudgeJoinToPlainUser)
{
    game = makeGame(false, false, false, true);

    // joining with join_as_judge still requires the judge flag even when overriding.
    EXPECT_EQ(game->checkJoin(&plainUser, QString(), {.isJudge = true}, true), Response::RespUserLevelTooLow);
    EXPECT_EQ(game->checkJoin(&judge, QString(), {.isJudge = true}, true), Response::RespOk);
}

TEST(ServerGameLifecycleTest, StateTransitionTable)
{
    using State = Server_Game::State;
    constexpr State ALL_STATES[] = {State::Forming, State::Running, State::BetweenGames, State::Closed};
    // Running -> Running is the queued start request re-entering its body after
    // the game it asked for already started.
    const QList<std::pair<State, State>> allowed = {
        {State::Forming, State::Running},      {State::Forming, State::Closed}, {State::Running, State::Running},
        {State::Running, State::BetweenGames}, {State::Running, State::Closed}, {State::BetweenGames, State::Running},
        {State::BetweenGames, State::Closed},
    };

    for (const State from : ALL_STATES) {
        for (const State to : ALL_STATES) {
            EXPECT_EQ(allowed.contains(std::pair{from, to}), Server_Game::canTransition(from, to))
                << "from " << static_cast<int>(from) << " to " << static_cast<int>(to);
        }
    }
}

} // namespace

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}