/**
 * @file feedback_limit.h
 * @ingroup Core
 */

#ifndef FEEDBACK_LIMIT_H
#define FEEDBACK_LIMIT_H

#include <QDateTime>
#include <QString>
#include <QStringList>

/**
 * @brief Outcome of a rate-limit check.
 */
struct FeedbackLimitDecision
{
    enum class Reason
    {
        Allowed,
        DailyLimit,
        WeeklyLimit,
    };

    Reason reason = Reason::Allowed;

    /// When a report becomes possible again; invalid unless blocked.
    QDateTime nextAllowedAt;

    [[nodiscard]] bool isBlocked() const
    {
        return reason != Reason::Allowed;
    }
};

/**
 * @brief Local, clock-based rate limit over the timestamps of sent reports.
 *
 * Three reports per rolling 24 hours, ten per rolling 7 days. The timestamps
 * live in the settings, so the limit survives restarts and an install-id reset.
 * Timestamps more than an hour in the future are ignored for counting (clock
 * skew) but kept until the seven-day pruning drops them.
 */
class FeedbackRateLimiter
{
public:
    static constexpr int DailyLimit = 3;
    static constexpr int WeeklyLimit = 10;

    /**
     * @brief Whether another report may be sent at @a now.
     *
     * @param timestamps ISO-8601 strings from FeedbackSettings::getSendTimestamps().
     */
    static FeedbackLimitDecision check(const QStringList &timestamps, const QDateTime &now);

    /**
     * @brief @a timestamps plus @a now, with everything older than seven days pruned.
     *
     * @return the new ISO-8601 UTC list, ready for FeedbackSettings::setSendTimestamps().
     */
    static QStringList record(const QStringList &timestamps, const QDateTime &now);
};

#endif // FEEDBACK_LIMIT_H
