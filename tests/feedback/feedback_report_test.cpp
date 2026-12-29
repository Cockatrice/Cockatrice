#include "client/feedback/feedback_report.h"

#include <QDateTime>
#include <QJsonObject>
#include <QJsonValue>
#include <QString>
#include <QTimeZone>
#include <gtest/gtest.h>

namespace
{
FeedbackReport sampleReport()
{
    FeedbackReport report;
    report.type = FeedbackType::Confusion;
    report.areaId = QStringLiteral("deck-editor");
    report.areaLabel = QStringLiteral("Deck editor");
    report.details = QStringLiteral("The sideboard tab disappears after saving.");
    report.includeLog = true;
    report.logExcerpt = QStringLiteral("line one\nline two");
    report.installId = QStringLiteral("0123456789abcdef0123456789abcdef");
    report.clientVersion = QStringLiteral("3.2.0");
    report.locale = QStringLiteral("en_US");
    report.os = QStringLiteral("Linux");
    report.arch = QStringLiteral("x86_64");
    return report;
}

const QDateTime Stamp = QDateTime::fromSecsSinceEpoch(1'700'000'000, QTimeZone::UTC);

TEST(FeedbackReport, TypeTagsAndNamesAreStable)
{
    EXPECT_EQ(FeedbackReport::typeTag(FeedbackType::Bug), QStringLiteral("bug"));
    EXPECT_EQ(FeedbackReport::typeTag(FeedbackType::Confusion), QStringLiteral("confusion"));
    EXPECT_EQ(FeedbackReport::typeTag(FeedbackType::Idea), QStringLiteral("idea"));
    EXPECT_EQ(FeedbackReport::typeName(FeedbackType::Bug), QStringLiteral("Bug"));
}

TEST(FeedbackReport, EventCarriesStructuredFields)
{
    const QJsonObject event = sampleReport().toSentryEventJson(QStringLiteral("abcdef"), QStringLiteral("shared"),
                                                               QStringLiteral("3.2.0"), Stamp);
    EXPECT_EQ(event.value(QStringLiteral("event_id")).toString(), QStringLiteral("abcdef"));
    EXPECT_EQ(event.value(QStringLiteral("level")).toString(), QStringLiteral("info"));
    EXPECT_EQ(event.value(QStringLiteral("logger")).toString(), QStringLiteral("feedback"));
    EXPECT_EQ(event.value(QStringLiteral("release")).toString(), QStringLiteral("3.2.0"));
    EXPECT_EQ(event.value(QStringLiteral("platform")).toString(), QStringLiteral("native"));

    const QJsonObject tags = event.value(QStringLiteral("tags")).toObject();
    EXPECT_EQ(tags.value(QStringLiteral("feedback.type")).toString(), QStringLiteral("confusion"));
    EXPECT_EQ(tags.value(QStringLiteral("feedback.area")).toString(), QStringLiteral("deck-editor"));
    EXPECT_EQ(tags.value(QStringLiteral("feedback.install_id")).toString(),
              QStringLiteral("0123456789abcdef0123456789abcdef"));
    EXPECT_EQ(tags.value(QStringLiteral("feedback.transport")).toString(), QStringLiteral("shared"));
    EXPECT_EQ(tags.value(QStringLiteral("client.version")).toString(), QStringLiteral("3.2.0"));
    EXPECT_EQ(tags.value(QStringLiteral("client.locale")).toString(), QStringLiteral("en_US"));
    EXPECT_EQ(tags.value(QStringLiteral("client.os")).toString(), QStringLiteral("Linux"));
    EXPECT_EQ(tags.value(QStringLiteral("client.arch")).toString(), QStringLiteral("x86_64"));
}

TEST(FeedbackReport, UserNameReplacesTheInstallId)
{
    FeedbackReport report = sampleReport();
    report.installId.clear();
    report.userName = QStringLiteral("BruebachL");
    const QJsonObject event =
        report.toSentryEventJson(QStringLiteral("abcdef"), QStringLiteral("shared"), QString(), Stamp);
    const QJsonObject tags = event.value(QStringLiteral("tags")).toObject();
    EXPECT_FALSE(tags.contains(QStringLiteral("feedback.install_id")));
    EXPECT_EQ(tags.value(QStringLiteral("feedback.user_name")).toString(), QStringLiteral("BruebachL"));

    const QString preview = report.toPreviewText();
    EXPECT_TRUE(preview.contains(QStringLiteral("Username: BruebachL")));
    EXPECT_FALSE(preview.contains(QStringLiteral("Install ID")));
}

TEST(FeedbackReport, DetailsNeverAppearInMessage)
{
    const FeedbackReport report = sampleReport();
    const QJsonObject event =
        report.toSentryEventJson(QStringLiteral("abcdef"), QStringLiteral("separate"), QString(), Stamp);
    const QString message = event.value(QStringLiteral("message")).toString();
    EXPECT_FALSE(message.contains(report.details));
    EXPECT_TRUE(message.contains(QStringLiteral("Confusion")));
    EXPECT_TRUE(message.contains(QStringLiteral("Deck editor")));
    // The note travels in extra.details, where Sentry shows it in the event body.
    EXPECT_EQ(event.value(QStringLiteral("extra")).toObject().value(QStringLiteral("details")).toString(),
              report.details);
}

TEST(FeedbackReport, OtherAreaFreeTextTravelsInExtra)
{
    FeedbackReport report = sampleReport();
    report.areaId = QStringLiteral("other");
    report.areaFreeText = QStringLiteral("trade window");
    const QJsonObject event =
        report.toSentryEventJson(QStringLiteral("abcdef"), QStringLiteral("shared"), QString(), Stamp);
    EXPECT_EQ(event.value(QStringLiteral("extra")).toObject().value(QStringLiteral("area_free_text")).toString(),
              QStringLiteral("trade window"));
}

TEST(FeedbackReport, PreviewShowsTheLogOnlyWhenIncluded)
{
    FeedbackReport report = sampleReport();
    const QString withLog = report.toPreviewText();
    EXPECT_TRUE(withLog.contains(report.details));
    EXPECT_TRUE(withLog.contains(report.logExcerpt));
    EXPECT_TRUE(withLog.contains(QStringLiteral("01234567")));
    EXPECT_TRUE(withLog.contains(report.installId)); // the preview shows the full id

    report.includeLog = false;
    const QString withoutLog = report.toPreviewText();
    EXPECT_FALSE(withoutLog.contains(report.logExcerpt));
}

TEST(FeedbackReport, RedactsUnixAndWindowsHomePaths)
{
    const QString unixText = QStringLiteral("open /home/alice/decks/own.cod failed");
    EXPECT_EQ(FeedbackReport::redactLocalPaths(unixText), QStringLiteral("open $HOME/decks/own.cod failed"));
    EXPECT_EQ(FeedbackReport::redactLocalPaths(QStringLiteral("/Users/bob/Library/x")),
              QStringLiteral("$HOME/Library/x"));

    const QString windowsText = QStringLiteral("C:\\Users\\carol\\AppData\\Roaming\\Cockatrice");
    EXPECT_EQ(FeedbackReport::redactLocalPaths(windowsText),
              QStringLiteral("%USERPROFILE%\\AppData\\Roaming\\Cockatrice"));
}

TEST(FeedbackReport, LeavesUnrelatedTextAlone)
{
    const QString text = QStringLiteral("turn 3: /api/2/envelope/ returned 500");
    EXPECT_EQ(FeedbackReport::redactLocalPaths(text), text);
}
} // namespace
