#include "reconnect_policy.h"

#include "libcockatrice/utility/monotonic_clock.h"

#include <QRandomGenerator>
#include <algorithm>
#include <utility>

ReconnectPolicy::JitterFn ReconnectPolicy::systemJitter()
{
    return [](int maxInclusive) { return QRandomGenerator::global()->bounded(maxInclusive + 1); };
}

ReconnectPolicy::ReconnectPolicy(MonotonicClock &clock, JitterFn jitter)
    : clock(clock), jitter(std::move(jitter)), startedAtMs(clock.elapsedMs())
{
}

void ReconnectPolicy::begin()
{
    startedAtMs = clock.elapsedMs();
}

int ReconnectPolicy::baseDelayMs(int attempt) const
{
    if (attempt <= 1) {
        return 0;
    }

    int base = FirstBaseDelayMs;
    for (int retry = 2; retry < attempt && base < MaxBaseDelayMs; ++retry) {
        base = std::min(base * 2, MaxBaseDelayMs);
    }
    return base;
}

int ReconnectPolicy::delayBeforeAttemptMs(int attempt) const
{
    const int base = baseDelayMs(attempt);
    if (base == 0) {
        return 0;
    }

    const int half = base / 2;
    return half + jitter(half);
}

bool ReconnectPolicy::budgetExhausted() const
{
    return clock.elapsedMs() - startedAtMs >= BudgetMs;
}

bool ReconnectPolicy::runExhausted(int attempts) const
{
    return attempts >= MaxAttempts || budgetExhausted();
}

qint64 ReconnectPolicy::remainingBudgetMs() const
{
    return std::max<qint64>(0, deadlineMs() - clock.elapsedMs());
}

qint64 ReconnectPolicy::deadlineMs() const
{
    return startedAtMs + BudgetMs;
}
