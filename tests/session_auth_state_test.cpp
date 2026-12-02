/** @file session_auth_state_test.cpp
 *  @brief A server session's login lifecycle is an explicit machine, not a bool.
 *  @ingroup Tests
 */

#include "session_auth_state.h"

#include <gtest/gtest.h>

#include <array>

namespace
{
constexpr std::array ALL_STATES = {SessionAuthState::NotLoggedIn, SessionAuthState::LoggedInGuest,
                                   SessionAuthState::LoggedIn, SessionAuthState::PasswordChangePending};

TEST(SessionAuthStateTest, OnlyNotLoggedInIsASource)
{
    for (const auto from : ALL_STATES) {
        for (const auto to : ALL_STATES) {
            const bool expected = from == SessionAuthState::NotLoggedIn && to != SessionAuthState::NotLoggedIn;
            EXPECT_EQ(expected, SessionAuth::canTransition(from, to))
                << "from " << static_cast<int>(from) << " to " << static_cast<int>(to);
        }
    }
}

TEST(SessionAuthStateTest, LoginEdges)
{
    EXPECT_TRUE(SessionAuth::canTransition(SessionAuthState::NotLoggedIn, SessionAuthState::LoggedInGuest))
        << "guests log in without an account row";
    EXPECT_TRUE(SessionAuth::canTransition(SessionAuthState::NotLoggedIn, SessionAuthState::LoggedIn));
    EXPECT_TRUE(SessionAuth::canTransition(SessionAuthState::NotLoggedIn, SessionAuthState::PasswordChangePending))
        << "a forced password change is a login outcome, not a later transition";
}

TEST(SessionAuthStateTest, NoStateReturnsToNotLoggedIn)
{
    for (const auto from : ALL_STATES) {
        EXPECT_FALSE(SessionAuth::canTransition(from, SessionAuthState::NotLoggedIn))
            << "a session logs in once and disconnecting ends it";
    }
}
} // namespace
