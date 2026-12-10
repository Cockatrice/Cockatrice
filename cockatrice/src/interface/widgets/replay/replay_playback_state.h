#ifndef COCKATRICE_REPLAY_PLAYBACK_STATE_H
#define COCKATRICE_REPLAY_PLAYBACK_STATE_H

/**
 * @brief Whether playback is running, paused, or has processed the last event.
 *
 * Paused is the initial state and the state after a seek that leaves events
 * pending. startReplay() moves to Playing, and reaching the end of the timeline
 * moves to Finished, so playback mode and timer activity stay in step.
 */
enum class ReplayPlaybackState
{
    Paused,
    Playing,
    Finished,
};

namespace ReplayPlayback
{
/**
 * @brief Whether playback may move from one state to another.
 *
 * Kept beside the enum so the transition table can be tested without a replay.
 */
[[nodiscard]] constexpr bool canTransition(ReplayPlaybackState from, ReplayPlaybackState to)
{
    switch (from) {
        case ReplayPlaybackState::Paused:
            return to == ReplayPlaybackState::Playing || to == ReplayPlaybackState::Finished;
        case ReplayPlaybackState::Playing:
            return to == ReplayPlaybackState::Paused || to == ReplayPlaybackState::Finished;
        case ReplayPlaybackState::Finished:
            return to == ReplayPlaybackState::Paused || to == ReplayPlaybackState::Playing;
    }
    return false;
}
} // namespace ReplayPlayback

#endif // COCKATRICE_REPLAY_PLAYBACK_STATE_H
