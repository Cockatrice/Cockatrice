/** @file reconnect_policy_test.cpp
 *  @brief Tests for the client reconnect backoff and budget policy.
 *  @ingroup Tests
 */

#include "reconnect_policy.h"

#include <algorithm>
#include <gtest/gtest.h>
#include <libcockatrice/rng/rng_abstract.h>
#include <libcockatrice/utility/monotonic_clock.h>
#include <limits>

// Referenced by other translation units in the server_remote library.
RNG_Abstract *rng = nullptr;

namespace
{

/** @brief Monotonic clock the test advances by hand, so no case has to sleep. */
class FakeClock : public MonotonicClock
{
public:
    qint64 elapsedMs() const override
    {
        return nowMs;
    }

    void advanceMs(qint64 ms)
    {
        nowMs += ms;
    }

private:
    qint64 nowMs = 0;
};

/** @brief Jitter that always returns @p value, clamped to the policy's range. */
ReconnectPolicy::JitterFn jitterOf(int value)
{
    return [value](int maxInclusive) { return std::min(value, maxInclusive); };
}

} // namespace

TEST(ReconnectPolicyTest, FirstAttemptIsImmediate)
{
    FakeClock clock;
    ReconnectPolicy policy(clock, jitterOf(0));

    EXPECT_EQ(policy.baseDelayMs(1), 0);
    EXPECT_EQ(policy.delayBeforeAttemptMs(1), 0);
}

TEST(ReconnectPolicyTest, BaseDelayDoublesUpToTheCap)
{
    FakeClock clock;
    ReconnectPolicy policy(clock, jitterOf(0));

    EXPECT_EQ(policy.baseDelayMs(2), 1000);
    EXPECT_EQ(policy.baseDelayMs(3), 2000);
    EXPECT_EQ(policy.baseDelayMs(4), 4000);
    EXPECT_EQ(policy.baseDelayMs(5), 8000);
    EXPECT_EQ(policy.baseDelayMs(6), 16000);
    EXPECT_EQ(policy.baseDelayMs(7), 30000);
    EXPECT_EQ(policy.baseDelayMs(8), 30000);
    // Past the attempt cap the base stays clamped instead of overflowing.
    EXPECT_EQ(policy.baseDelayMs(20), 30000);
}

TEST(ReconnectPolicyTest, JitterStaysBetweenHalfAndFullBase)
{
    FakeClock clock;
    ReconnectPolicy noJitter(clock, jitterOf(0));
    ReconnectPolicy fullJitter(clock, jitterOf(std::numeric_limits<int>::max()));

    for (int attempt = 2; attempt <= ReconnectPolicy::MaxAttempts; ++attempt) {
        const int base = noJitter.baseDelayMs(attempt);
        EXPECT_EQ(noJitter.delayBeforeAttemptMs(attempt), base / 2);
        EXPECT_EQ(fullJitter.delayBeforeAttemptMs(attempt), base);
    }
}

TEST(ReconnectPolicyTest, DefaultJitterStaysInRange)
{
    FakeClock clock;
    ReconnectPolicy policy(clock);

    for (int attempt = 2; attempt <= ReconnectPolicy::MaxAttempts; ++attempt) {
        const int base = policy.baseDelayMs(attempt);
        for (int sample = 0; sample < 50; ++sample) {
            const int delay = policy.delayBeforeAttemptMs(attempt);
            EXPECT_GE(delay, base / 2);
            EXPECT_LE(delay, base);
        }
    }
}

TEST(ReconnectPolicyTest, BudgetExpiresAfterFortyFiveSeconds)
{
    FakeClock clock;
    ReconnectPolicy policy(clock, jitterOf(0));
    policy.begin();

    clock.advanceMs(ReconnectPolicy::BudgetMs - 1);
    EXPECT_FALSE(policy.budgetExhausted());

    clock.advanceMs(1);
    EXPECT_TRUE(policy.budgetExhausted());
}

TEST(ReconnectPolicyTest, BeginRestartsTheBudget)
{
    FakeClock clock;
    ReconnectPolicy policy(clock, jitterOf(0));
    policy.begin();
    clock.advanceMs(ReconnectPolicy::BudgetMs);
    ASSERT_TRUE(policy.budgetExhausted());

    policy.begin();

    EXPECT_FALSE(policy.budgetExhausted());
    EXPECT_EQ(policy.deadlineMs(), clock.elapsedMs() + ReconnectPolicy::BudgetMs);
}

TEST(ReconnectPolicyTest, DeadlineIsMeasuredFromBegin)
{
    FakeClock clock;
    clock.advanceMs(2000);
    ReconnectPolicy policy(clock, jitterOf(0));

    policy.begin();

    EXPECT_EQ(policy.deadlineMs(), 2000 + ReconnectPolicy::BudgetMs);
}

TEST(ReconnectPolicyTest, AttemptCapIsEight)
{
    EXPECT_EQ(ReconnectPolicy::MaxAttempts, 8);
    EXPECT_EQ(ReconnectPolicy::BudgetMs, 45000);
}

TEST(ReconnectPolicyTest, RunExhaustedOnAttemptCap)
{
    FakeClock clock;
    ReconnectPolicy policy(clock, jitterOf(0));

    EXPECT_FALSE(policy.runExhausted(ReconnectPolicy::MaxAttempts - 1));
    EXPECT_TRUE(policy.runExhausted(ReconnectPolicy::MaxAttempts));
}

TEST(ReconnectPolicyTest, RunExhaustedOnBudget)
{
    FakeClock clock;
    ReconnectPolicy policy(clock, jitterOf(0));

    clock.advanceMs(ReconnectPolicy::BudgetMs - 1);
    EXPECT_FALSE(policy.runExhausted(0));

    clock.advanceMs(1);
    EXPECT_TRUE(policy.runExhausted(0));
}

TEST(ReconnectPolicyTest, RemainingBudgetClampsAtZero)
{
    FakeClock clock;
    ReconnectPolicy policy(clock, jitterOf(0));

    EXPECT_EQ(policy.remainingBudgetMs(), ReconnectPolicy::BudgetMs);

    clock.advanceMs(10000);
    EXPECT_EQ(policy.remainingBudgetMs(), ReconnectPolicy::BudgetMs - 10000);

    clock.advanceMs(ReconnectPolicy::BudgetMs);
    EXPECT_EQ(policy.remainingBudgetMs(), 0);
}
