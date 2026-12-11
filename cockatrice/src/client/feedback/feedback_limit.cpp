#include "feedback_limit.h"

#include <QTimeZone>
#include <algorithm>

namespace
{
constexpr qint64 DaySeconds = 24 * 60 * 60;
constexpr qint64 WeekSeconds = 7 * DaySeconds;
constexpr qint64 ClockSkewSeconds = 60 * 60;

qint64 parseTimestamp(const QString &value)
{
    const QDateTime parsed = QDateTime::fromString(value, Qt::ISODate);
    if (!parsed.isValid()) {
        return 0;
    }
    return parsed.toUTC().toSecsSinceEpoch();
}
} // namespace

FeedbackLimitDecision FeedbackRateLimiter::check(const QStringList &timestamps, const QDateTime &now)
{
    const qint64 nowSeconds = now.toUTC().toSecsSinceEpoch();
    const qint64 futureLimit = nowSeconds + ClockSkewSeconds;
    const qint64 dayStart = nowSeconds - DaySeconds;
    const qint64 weekStart = nowSeconds - WeekSeconds;

    int dailyCount = 0;
    int weeklyCount = 0;
    qint64 oldestDaily = 0;
    qint64 oldestWeekly = 0;

    for (const QString &value : timestamps) {
        const qint64 stamp = parseTimestamp(value);
        // A zero stamp is an unparseable entry and can never be in any window.
        if (stamp <= 0 || stamp > futureLimit) {
            continue;
        }
        if (stamp > dayStart) {
            if (dailyCount == 0 || stamp < oldestDaily) {
                oldestDaily = stamp;
            }
            ++dailyCount;
        }
        if (stamp > weekStart) {
            if (weeklyCount == 0 || stamp < oldestWeekly) {
                oldestWeekly = stamp;
            }
            ++weeklyCount;
        }
    }

    FeedbackLimitDecision decision;
    if (dailyCount >= DailyLimit) {
        decision.reason = FeedbackLimitDecision::Reason::DailyLimit;
        const qint64 next = std::max(oldestDaily + DaySeconds, nowSeconds);
        decision.nextAllowedAt = QDateTime::fromSecsSinceEpoch(next, QTimeZone::UTC);
    } else if (weeklyCount >= WeeklyLimit) {
        decision.reason = FeedbackLimitDecision::Reason::WeeklyLimit;
        const qint64 next = std::max(oldestWeekly + WeekSeconds, nowSeconds);
        decision.nextAllowedAt = QDateTime::fromSecsSinceEpoch(next, QTimeZone::UTC);
    }
    return decision;
}

QStringList FeedbackRateLimiter::record(const QStringList &timestamps, const QDateTime &now)
{
    const QDateTime utcNow = now.toUTC();
    const qint64 nowSeconds = utcNow.toSecsSinceEpoch();
    const qint64 weekStart = nowSeconds - WeekSeconds;

    QStringList kept;
    kept.reserve(timestamps.size() + 1);
    for (const QString &value : timestamps) {
        const qint64 stamp = parseTimestamp(value);
        if (stamp <= 0 || stamp <= weekStart) {
            continue;
        }
        kept.append(QDateTime::fromSecsSinceEpoch(stamp, QTimeZone::UTC).toString(Qt::ISODate));
    }
    kept.append(utcNow.toString(Qt::ISODate));
    return kept;
}
