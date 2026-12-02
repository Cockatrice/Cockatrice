/** @file update_downloader_test.cpp
 *  @brief The update download's transition table is the contract its state machine enforces.
 *  @ingroup Tests
 */

#include "client/network/update/client/update_downloader.h"

#include <gtest/gtest.h>

namespace
{
using State = UpdateDownloader::State;

constexpr State ALL_STATES[] = {State::Idle,     State::Downloading, State::Cancelling,
                                State::Finished, State::Failed,      State::Cancelled};

// 'x' allows the move, '.' refuses it. Rows are the source state, columns the
// target, both in ALL_STATES order. A move that is not marked here must not exist:
// every refusal is a path the old boolean flags could take by accident.
constexpr char ALLOWED[6][6] = {
    // Idle  Down  Canc  Fin   Fail  Cancel
    {'.', 'x', '.', '.', '.', '.'}, // Idle
    {'.', 'x', 'x', 'x', 'x', '.'}, // Downloading
    {'.', 'x', '.', '.', '.', 'x'}, // Cancelling
    {'.', 'x', '.', '.', '.', '.'}, // Finished
    {'.', 'x', '.', '.', '.', '.'}, // Failed
    {'.', 'x', '.', '.', '.', '.'}, // Cancelled
};

TEST(UpdateDownloaderStateTest, TransitionTableIsExact)
{
    for (int from = 0; from < 6; ++from) {
        for (int to = 0; to < 6; ++to) {
            const bool expected = ALLOWED[from][to] == 'x';
            EXPECT_EQ(expected, UpdateDownloader::canTransition(ALL_STATES[from], ALL_STATES[to]))
                << "from " << from << " to " << to;
        }
    }
}

TEST(UpdateDownloaderStateTest, EveryStateCanStartANewDownload)
{
    for (const State from : ALL_STATES) {
        EXPECT_TRUE(UpdateDownloader::canTransition(from, State::Downloading))
            << "a retry must be possible from every state";
    }
}

TEST(UpdateDownloaderStateTest, ACancelledDownloadIsNotAFailure)
{
    EXPECT_FALSE(UpdateDownloader::canTransition(State::Cancelling, State::Failed));
    EXPECT_FALSE(UpdateDownloader::canTransition(State::Cancelling, State::Finished));
    EXPECT_TRUE(UpdateDownloader::canTransition(State::Cancelling, State::Cancelled));
}

TEST(UpdateDownloaderStateTest, TerminalOutcomesDoNotFeedEachOther)
{
    EXPECT_FALSE(UpdateDownloader::canTransition(State::Finished, State::Failed));
    EXPECT_FALSE(UpdateDownloader::canTransition(State::Failed, State::Cancelled));
    EXPECT_FALSE(UpdateDownloader::canTransition(State::Cancelled, State::Finished));
}

TEST(UpdateDownloaderStateTest, NothingReturnsToIdle)
{
    for (const State from : ALL_STATES) {
        EXPECT_FALSE(UpdateDownloader::canTransition(from, State::Idle))
            << "Idle means the machine has not started yet";
    }
}
} // namespace
