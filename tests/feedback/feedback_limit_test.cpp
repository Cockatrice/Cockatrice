#include "client/feedback/feedback_limit.h"

#include <QDateTime>
#include <QString>
#include <QStringList>
#include <QTimeZone>
#include <gtest/gtest.h>

namespace
{
const QDateTime Now = QDateTime::fromSecsSinceEpoch(1'700'000'000, QTimeZone::UTC);

QString stampAt(qint64 secondsBeforeNow)
{
    return Now.addSecs(-secondsBeforeNow).toString(Qt::ISODate);
}

QStringList stamps(std::initializer_list<qint64> secondsBeforeNow)
{
    QStringList values;
    for (qint64 seconds : secondsBeforeNow) {
        values.append(stampAt(seconds));
    }
    return values;
}

TEST(FeedbackRateLimiter, EmptyHistoryAllows)
{
    const FeedbackLimitDecision decision = FeedbackRateLimiter::check(QStringList(), Now);
    EXPECT_FALSE(decision.isBlocked());
    EXPECT_FALSE(decision.nextAllowedAt.isValid());
}

TEST(FeedbackRateLimiter, ThreeReportsInTwentyFourHoursBlocksTheFourth)
{
    const QStringList history = stamps({3 * 3600, 2 * 3600, 3600});
    const FeedbackLimitDecision decision = FeedbackRateLimiter::check(history, Now);
    ASSERT_TRUE(decision.isBlocked());
    EXPECT_EQ(decision.reason, FeedbackLimitDecision::Reason::DailyLimit);
    // The oldest in the window (3 h ago) leaves the window 3 h from now.
    EXPECT_EQ(decision.nextAllowedAt, Now.addSecs(21 * 3600));
}

TEST(FeedbackRateLimiter, ExactlyTwentyFourHoursAgoIsOutsideTheWindow)
{
    // The check uses a half-open window (now - 24 h, now], so the boundary entry
    // does not count: two inside and one on the edge remain below the limit.
    const QStringList history = stamps({5 * 3600, 3600, 24 * 3600});
    const FeedbackLimitDecision decision = FeedbackRateLimiter::check(history, Now);
    EXPECT_FALSE(decision.isBlocked());
}

TEST(FeedbackRateLimiter, TenReportsInSevenDaysBlocksTheEleventh)
{
    // Two per day for five days: never three in one day, so the weekly rule is
    // the one that trips.
    const QStringList history = stamps({
        6 * 24 * 3600,
        6 * 24 * 3600 - 3600, // day 6
        5 * 24 * 3600,
        5 * 24 * 3600 - 3600, // day 5
        4 * 24 * 3600,
        4 * 24 * 3600 - 3600, // day 4
        3 * 24 * 3600,
        3 * 24 * 3600 - 3600, // day 3
        2 * 24 * 3600,
        2 * 24 * 3600 - 3600, // day 2
    });
    const FeedbackLimitDecision decision = FeedbackRateLimiter::check(history, Now);
    ASSERT_TRUE(decision.isBlocked());
    EXPECT_EQ(decision.reason, FeedbackLimitDecision::Reason::WeeklyLimit);
    // The oldest in the window leaves it exactly seven days after it was recorded.
    EXPECT_EQ(decision.nextAllowedAt, Now.addSecs(24 * 3600));
}

TEST(FeedbackRateLimiter, TimestampsFarInTheFutureAreIgnoredForCounting)
{
    // Clock skew: an entry more than an hour ahead cannot fill a slot.
    QStringList history = stamps({3600, 7200});
    history.append(Now.addSecs(2 * 3600).toString(Qt::ISODate));
    const FeedbackLimitDecision decision = FeedbackRateLimiter::check(history, Now);
    EXPECT_FALSE(decision.isBlocked());
}

TEST(FeedbackRateLimiter, UnparseableEntriesAreIgnored)
{
    QStringList history = stamps({3600, 7200});
    history.append(QStringLiteral("not a timestamp"));
    const FeedbackLimitDecision decision = FeedbackRateLimiter::check(history, Now);
    EXPECT_FALSE(decision.isBlocked());
}

TEST(FeedbackRateLimiter, RecordAppendsNowAndPrunesPastSevenDays)
{
    const QStringList history = stamps({8 * 24 * 3600, 6 * 24 * 3600, 3600});
    const QStringList updated = FeedbackRateLimiter::record(history, Now);
    ASSERT_EQ(updated.size(), 3);
    // The eight-day-old entry is dropped, older entries stay first, the new one last.
    EXPECT_EQ(updated.at(0), stampAt(6 * 24 * 3600));
    EXPECT_EQ(updated.at(1), stampAt(3600));
    EXPECT_EQ(updated.at(2), Now.toString(Qt::ISODate));
}

TEST(FeedbackRateLimiter, RecordKeepsFutureSkewedEntriesUntilPruning)
{
    // A skewed entry that was ignored for counting is still kept, because the
    // check only ignores it rather than deleting data it did not understand.
    const QString future = Now.addSecs(3 * 3600).toString(Qt::ISODate);
    const QStringList updated = FeedbackRateLimiter::record({future}, Now);
    ASSERT_EQ(updated.size(), 2);
    EXPECT_EQ(updated.at(0), future);
}
} // namespace
