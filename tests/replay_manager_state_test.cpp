/** @file replay_manager_state_test.cpp
 *  @brief The replay playback lifecycle is a state machine, not a timer query.
 *  @ingroup Tests
 */

#include "interface/widgets/replay/replay_manager.h"

#include <gtest/gtest.h>

namespace
{
using State = ReplayManager::State;

constexpr State ALL_STATES[] = {State::Stopped, State::Playing, State::Finished};

// Rows are the source state, columns the target, both in ALL_STATES order.
constexpr bool ALLOWED[3][3] = {
    // Stopped Playing Finished
    {false, true, true}, // Stopped
    {true, false, true}, // Playing
    {true, true, false}, // Finished
};

TEST(ReplayManagerStateTest, TransitionTableIsExact)
{
    for (int from = 0; from < 3; ++from) {
        for (int to = 0; to < 3; ++to) {
            EXPECT_EQ(ALLOWED[from][to], ReplayManager::canTransition(ALL_STATES[from], ALL_STATES[to]))
                << "from " << from << " to " << to;
        }
    }
}

TEST(ReplayManagerStateTest, FinishedIsNotATrap)
{
    EXPECT_TRUE(ReplayManager::canTransition(State::Finished, State::Playing))
        << "pressing play at the end restarts the playback loop";
    EXPECT_TRUE(ReplayManager::canTransition(State::Finished, State::Stopped))
        << "a seek away from the last event leaves the finished state";
}

TEST(ReplayManagerStateTest, StoppedCanReachTheEndThroughASeek)
{
    EXPECT_TRUE(ReplayManager::canTransition(State::Stopped, State::Finished));
    EXPECT_FALSE(ReplayManager::canTransition(State::Stopped, State::Stopped));
}
} // namespace
