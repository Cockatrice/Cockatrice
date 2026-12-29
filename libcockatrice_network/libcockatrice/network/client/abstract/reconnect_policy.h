/**
 * @file reconnect_policy.h
 * @ingroup Client
 */

#ifndef RECONNECT_POLICY_H
#define RECONNECT_POLICY_H

#include <QtGlobal>
#include <functional>

class MonotonicClock;

/**
 * @brief Retry timing for an automatic reconnect: attempt count, backoff and budget.
 *
 * Attempt 1 is immediate. Each later attempt waits an exponentially growing base
 * delay (1, 2, 4, 8, 16, 30, 30 ... seconds) plus equal jitter, so attempt @c n
 * waits somewhere in @c [base/2, base]. A retry run also stops when the wall-clock
 * budget or the attempt cap is reached, whichever comes first.
 *
 * The policy is not a QObject and holds no timer: the caller owns the timer and the
 * connection. Its only state is the clock reading the current budget started at.
 */
class ReconnectPolicy
{
public:
    /** @brief Hard stop on attempts, so a fast-failing local port cannot spin. */
    static constexpr int MaxAttempts = 8;
    /** @brief Wall-clock budget for one retry run, measured with the injected clock. */
    static constexpr qint64 BudgetMs = 45000;
    /** @brief Base delay before the second attempt. */
    static constexpr int FirstBaseDelayMs = 1000;
    /** @brief Upper bound on a base delay. */
    static constexpr int MaxBaseDelayMs = 30000;

    /**
     * @brief Returns a delay in @c [0, maxInclusive].
     *
     * Injected so tests get deterministic delays; production uses systemJitter().
     */
    using JitterFn = std::function<int(int maxInclusive)>;

    /** @brief Random jitter over @c [0, maxInclusive] for production use. */
    static JitterFn systemJitter();

    explicit ReconnectPolicy(MonotonicClock &clock, JitterFn jitter = systemJitter());

    /** @brief Start a new retry run; restarts the wall-clock budget at the current reading. */
    void begin();

    /** @brief Unjittered base delay before @p attempt (1-based); 0 for the first attempt. */
    [[nodiscard]] int baseDelayMs(int attempt) const;

    /** @brief Jittered delay before @p attempt (1-based); 0 for the first attempt. */
    [[nodiscard]] int delayBeforeAttemptMs(int attempt) const;

    /** @brief Whether the wall-clock budget of the current run is used up. */
    [[nodiscard]] bool budgetExhausted() const;

    /**
     * @brief Whether the run must stop now: the attempt cap or the wall-clock budget.
     *
     * The single place the two stop conditions are combined, so the caller cannot
     * drift from the policy.
     */
    [[nodiscard]] bool runExhausted(int attempts) const;

    /** @brief Milliseconds left in the current run's budget; 0 once it is spent. */
    [[nodiscard]] qint64 remainingBudgetMs() const;

    /** @brief Clock reading at which the current run's budget expires. */
    [[nodiscard]] qint64 deadlineMs() const;

private:
    MonotonicClock &clock;
    JitterFn jitter;
    qint64 startedAtMs;
};

#endif // RECONNECT_POLICY_H
