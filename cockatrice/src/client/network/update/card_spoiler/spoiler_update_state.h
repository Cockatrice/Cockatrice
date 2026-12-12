#ifndef COCKATRICE_SPOILER_UPDATE_STATE_H
#define COCKATRICE_SPOILER_UPDATE_STATE_H

/**
 * @brief Where a spoiler update is in its lifecycle.
 *
 * A terminal state means the update is done, Cancelling means the user asked
 * to stop, and Reloading means the database worker is running. CancellingReload
 * keeps the cancellation pending until the database worker, which cannot be
 * aborted, reports back.
 */
enum class SpoilerUpdateState
{
    Idle,
    CheckingSeason,
    Downloading,
    Reloading,
    Cancelling,
    CancellingReload,
    Finished,
    Updated,
    Failed,
    SeasonEnded,
    Cancelled,
};

namespace SpoilerUpdate
{
/**
 * @brief Whether an update may move from one state to another.
 *
 * Kept beside the enum so the transition table can be tested without a network
 * reply.
 */
[[nodiscard]] constexpr bool canTransition(SpoilerUpdateState from, SpoilerUpdateState to)
{
    switch (from) {
        case SpoilerUpdateState::Idle:
            return to == SpoilerUpdateState::CheckingSeason || to == SpoilerUpdateState::Reloading ||
                   to == SpoilerUpdateState::Cancelling || to == SpoilerUpdateState::Finished;
        case SpoilerUpdateState::CheckingSeason:
            return to == SpoilerUpdateState::Downloading || to == SpoilerUpdateState::Reloading ||
                   to == SpoilerUpdateState::Cancelling || to == SpoilerUpdateState::Failed ||
                   to == SpoilerUpdateState::Finished;
        case SpoilerUpdateState::Downloading:
            return to == SpoilerUpdateState::Reloading || to == SpoilerUpdateState::Cancelling ||
                   to == SpoilerUpdateState::Failed || to == SpoilerUpdateState::Finished;
        case SpoilerUpdateState::Reloading:
            return to == SpoilerUpdateState::Updated || to == SpoilerUpdateState::SeasonEnded ||
                   to == SpoilerUpdateState::Failed || to == SpoilerUpdateState::Finished ||
                   to == SpoilerUpdateState::CancellingReload;
        case SpoilerUpdateState::Cancelling:
        case SpoilerUpdateState::CancellingReload:
            return to == SpoilerUpdateState::Cancelled;
        case SpoilerUpdateState::Finished:
        case SpoilerUpdateState::Updated:
        case SpoilerUpdateState::Failed:
        case SpoilerUpdateState::SeasonEnded:
        case SpoilerUpdateState::Cancelled:
            return false;
    }
    return false;
}
} // namespace SpoilerUpdate

#endif // COCKATRICE_SPOILER_UPDATE_STATE_H
