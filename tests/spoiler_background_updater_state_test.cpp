/** @file spoiler_background_updater_state_test.cpp
 *  @brief The spoiler update lifecycle is a state machine, not three booleans.
 *  @ingroup Tests
 */

#include "client/network/update/card_spoiler/spoiler_background_updater.h"

#include <gtest/gtest.h>

namespace
{
using State = SpoilerBackgroundUpdater::State;

// Idle, Checking, Downloading, Reloading, Cancelling, CancellingReload,
// Finished, Updated, Failed, SeasonEnded, Cancelled.
constexpr State ALL_STATES[] = {State::Idle,       State::CheckingSeason,   State::Downloading, State::Reloading,
                                State::Cancelling, State::CancellingReload, State::Finished,    State::Updated,
                                State::Failed,     State::SeasonEnded,      State::Cancelled};

// 'x' allows the move, '.' refuses it. Rows are the source state, columns the
// target, both in ALL_STATES order.
constexpr char ALLOWED[11][11] = {
    // Idle  Check Down  Reload Cancel CxlRel Fin   Upd   Fail  Season Cancelled
    {'.', 'x', '.', 'x', 'x', '.', 'x', '.', '.', '.', '.'}, // Idle
    {'.', '.', 'x', 'x', 'x', '.', 'x', '.', 'x', '.', '.'}, // CheckingSeason
    {'.', '.', '.', 'x', 'x', '.', 'x', '.', 'x', '.', '.'}, // Downloading
    {'.', '.', '.', '.', '.', 'x', 'x', 'x', 'x', 'x', '.'}, // Reloading
    {'.', '.', '.', '.', '.', '.', '.', '.', '.', '.', 'x'}, // Cancelling
    {'.', '.', '.', '.', '.', '.', '.', '.', '.', '.', 'x'}, // CancellingReload
    {'.', '.', '.', '.', '.', '.', '.', '.', '.', '.', '.'}, // Finished
    {'.', '.', '.', '.', '.', '.', '.', '.', '.', '.', '.'}, // Updated
    {'.', '.', '.', '.', '.', '.', '.', '.', '.', '.', '.'}, // Failed
    {'.', '.', '.', '.', '.', '.', '.', '.', '.', '.', '.'}, // SeasonEnded
    {'.', '.', '.', '.', '.', '.', '.', '.', '.', '.', '.'}, // Cancelled
};

TEST(SpoilerBackgroundUpdaterStateTest, TransitionTableIsExact)
{
    for (int from = 0; from < 11; ++from) {
        for (int to = 0; to < 11; ++to) {
            const bool expected = ALLOWED[from][to] == 'x';
            EXPECT_EQ(expected, SpoilerBackgroundUpdater::canTransition(ALL_STATES[from], ALL_STATES[to]))
                << "from " << from << " to " << to;
        }
    }
}

TEST(SpoilerBackgroundUpdaterStateTest, CancellingDuringReloadWaitsForTheWorker)
{
    EXPECT_TRUE(SpoilerBackgroundUpdater::canTransition(State::Reloading, State::CancellingReload));
    EXPECT_FALSE(SpoilerBackgroundUpdater::canTransition(State::Reloading, State::Cancelling));
    EXPECT_TRUE(SpoilerBackgroundUpdater::canTransition(State::CancellingReload, State::Cancelled));
}

TEST(SpoilerBackgroundUpdaterStateTest, TerminalStatesAreTerminal)
{
    for (const State terminal :
         {State::Finished, State::Updated, State::Failed, State::SeasonEnded, State::Cancelled}) {
        for (const State to : ALL_STATES) {
            EXPECT_FALSE(SpoilerBackgroundUpdater::canTransition(terminal, to));
        }
    }
}
} // namespace
