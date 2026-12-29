#include "mock_feedback_submitter.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonDocument>

MockFeedbackSubmitter::MockFeedbackSubmitter(const QString &_outputDir, QObject *parent)
    : FeedbackSubmitter(parent), outputDir(_outputDir)
{
    registerResultType();
}

QJsonObject MockFeedbackSubmitter::reportJson(const FeedbackReport &report)
{
    QJsonObject json;
    json[QStringLiteral("mock")] = true;
    json[QStringLiteral("timestamp")] = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
    json[QStringLiteral("type")] = FeedbackReport::typeTag(report.type);
    json[QStringLiteral("areaId")] = report.areaId;
    json[QStringLiteral("areaLabel")] = report.areaLabel;
    json[QStringLiteral("areaFreeText")] = report.areaFreeText;
    json[QStringLiteral("details")] = report.details;
    json[QStringLiteral("includeLog")] = report.includeLog;
    json[QStringLiteral("logExcerpt")] = report.includeLog ? report.logExcerpt : QString();
    if (report.userName.isEmpty()) {
        json[QStringLiteral("installId")] = report.installId;
    } else {
        json[QStringLiteral("userName")] = report.userName;
    }
    json[QStringLiteral("clientVersion")] = report.clientVersion;
    json[QStringLiteral("systemLocale")] = report.locale;
    json[QStringLiteral("systemOperatingSystem")] = report.os;
    json[QStringLiteral("systemArchitecture")] = report.arch;
    return json;
}

QString MockFeedbackSubmitter::writeReport(const FeedbackReport &report, const QString &outputDir)
{
    const QString dir = outputDir.isEmpty() ? QDir::tempPath() : outputDir;
    const QString stamp = QDateTime::currentDateTimeUtc().toString(QStringLiteral("yyyyMMdd-HHmmss-zzz"));
    const QString filePath = dir + QStringLiteral("/feedback-report-%1.json").arg(stamp);

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return QString();
    }
    file.write(QJsonDocument(reportJson(report)).toJson());
    file.close();
    return filePath;
}

void MockFeedbackSubmitter::submit(const FeedbackReport &report)
{
    FeedbackResult result;
    const QString path = writeReport(report, outputDir);
    if (path.isEmpty()) {
        result.status = FeedbackResult::Status::Failed;
        result.error = QStringLiteral("could not write the report to the temp dir");
    } else {
        result.status = FeedbackResult::Status::SavedLocally;
        result.path = path;
    }
    emit finished(result);
}
