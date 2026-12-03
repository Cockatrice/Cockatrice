#ifndef LIBCOCKATRICE_UTILITY_MONOTONIC_CLOCK_H
#define LIBCOCKATRICE_UTILITY_MONOTONIC_CLOCK_H

#include <QElapsedTimer>
#include <QtGlobal>

/**
 * @brief Monotonic millisecond time source for liveness decisions.
 *
 * Liveness only compares two readings of the same clock, so it needs a monotonic
 * source rather than wall-clock time. Tests inject a fake clock and advance it
 * instead of sleeping.
 */
class MonotonicClock
{
public:
    virtual ~MonotonicClock() = default;
    virtual qint64 elapsedMs() const = 0;
};

/** @brief Default MonotonicClock backed by QElapsedTimer, running since construction. */
class SystemMonotonicClock final : public MonotonicClock
{
public:
    SystemMonotonicClock()
    {
        timer.start();
    }

    qint64 elapsedMs() const override
    {
        return timer.elapsed();
    }

private:
    QElapsedTimer timer;
};

#endif // LIBCOCKATRICE_UTILITY_MONOTONIC_CLOCK_H
