/** @file replay_manager_state_test.cpp
 *  @brief The replay playback lifecycle is a state machine, not a timer query.
 *  @ingroup Tests
 */

#include "interface/widgets/replay/replay_playback_state.h"

#include <gtest/gtest.h>

namespace
{
using State = ReplayPlaybackState;

constexpr State ALL_STATES[] = {State::Paused, State::Playing, State::Finished};

// Rows are the source state, columns the target, both in ALL_STATES order.
constexpr bool ALLOWED[3][3] = {
    // Paused Playing Finished
    {false, true, true}, // Paused
    {true, false, true}, // Playing
    {true, true, false}, // Finished
};

TEST(ReplayManagerStateTest, TransitionTableIsExact)
{
    for (int from = 0; from < 3; ++from) {
        for (int to = 0; to < 3; ++to) {
            EXPECT_EQ(ALLOWED[from][to], ReplayPlayback::canTransition(ALL_STATES[from], ALL_STATES[to]))
                << "from " << from << " to " << to;
        }
    }
}

TEST(ReplayManagerStateTest, FinishedIsNotATrap)
{
    EXPECT_TRUE(ReplayPlayback::canTransition(State::Finished, State::Playing))
        << "pressing play at the end restarts the playback loop";
    EXPECT_TRUE(ReplayPlayback::canTransition(State::Finished, State::Paused))
        << "a seek away from the last event leaves the finished state";
}

TEST(ReplayManagerStateTest, PausedCanReachTheEndThroughASeek)
{
    EXPECT_TRUE(ReplayPlayback::canTransition(State::Paused, State::Finished));
    EXPECT_FALSE(ReplayPlayback::canTransition(State::Paused, State::Paused));
}
} // namespace
