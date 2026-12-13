#include "feedback_report.h"

#include <QCoreApplication>
#include <QJsonObject>
#include <QRegularExpression>
#include <QStringList>

QString FeedbackReport::typeTag(FeedbackType type)
{
    switch (type) {
        case FeedbackType::Confusion:
            return QStringLiteral("confusion");
        case FeedbackType::Idea:
            return QStringLiteral("idea");
        case FeedbackType::Bug:
        default:
            return QStringLiteral("bug");
    }
}

QString FeedbackReport::typeName(FeedbackType type)
{
    switch (type) {
        case FeedbackType::Confusion:
            return QStringLiteral("Confusion");
        case FeedbackType::Idea:
            return QStringLiteral("Idea");
        case FeedbackType::Bug:
        default:
            return QStringLiteral("Bug");
    }
}

QJsonObject FeedbackReport::toSentryEventJson(const QString &eventId,
                                              const QString &transport,
                                              const QString &release,
                                              const QDateTime &timestamp) const
{
    QJsonObject tags;
    tags[QStringLiteral("feedback.type")] = typeTag(type);
    tags[QStringLiteral("feedback.area")] = areaId;
    if (userName.isEmpty()) {
        tags[QStringLiteral("feedback.install_id")] = installId;
    } else {
        tags[QStringLiteral("feedback.user_name")] = userName;
    }
    tags[QStringLiteral("feedback.transport")] = transport;
    tags[QStringLiteral("client.version")] = clientVersion;
    tags[QStringLiteral("client.locale")] = locale;
    tags[QStringLiteral("client.os")] = os;
    tags[QStringLiteral("client.arch")] = arch;

    QJsonObject extra;
    extra[QStringLiteral("details")] = details;
    if (!areaFreeText.isEmpty()) {
        extra[QStringLiteral("area_free_text")] = areaFreeText;
    }

    QJsonObject event;
    event[QStringLiteral("event_id")] = eventId;
    event[QStringLiteral("timestamp")] = timestamp.toUTC().toString(Qt::ISODate);
    event[QStringLiteral("platform")] = QStringLiteral("native");
    event[QStringLiteral("level")] = QStringLiteral("info");
    event[QStringLiteral("logger")] = QStringLiteral("feedback");
    if (!release.isEmpty()) {
        event[QStringLiteral("release")] = release;
    }
    event[QStringLiteral("message")] = QStringLiteral("Feedback: %1 — %2").arg(typeName(type), areaLabel);
    event[QStringLiteral("tags")] = tags;
    event[QStringLiteral("extra")] = extra;
    return event;
}

QString FeedbackReport::toPreviewText() const
{
    QStringList lines;
    lines.append(QCoreApplication::translate("FeedbackReport", "Client: %1 (%2, %3)").arg(clientVersion, arch, os));
    lines.append(QCoreApplication::translate("FeedbackReport", "Locale: %1").arg(locale));
    lines.append(userName.isEmpty() ? QCoreApplication::translate("FeedbackReport", "Install ID: %1").arg(installId)
                                    : QCoreApplication::translate("FeedbackReport", "Username: %1").arg(userName));
    lines.append(QCoreApplication::translate("FeedbackReport", "Type: %1").arg(typeName(type)));
    const QString area = areaId == QLatin1String("other") && !areaFreeText.isEmpty()
                             ? QStringLiteral("%1 (%2)").arg(areaLabel, areaFreeText)
                             : areaLabel;
    lines.append(QCoreApplication::translate("FeedbackReport", "Area: %1").arg(area));
    lines.append(QString());
    lines.append(QCoreApplication::translate("FeedbackReport", "Details:"));
    lines.append(details);
    if (includeLog) {
        lines.append(QString());
        lines.append(QCoreApplication::translate("FeedbackReport", "Log excerpt:"));
        lines.append(logExcerpt);
    }
    return lines.join(QStringLiteral("\n"));
}

QString FeedbackReport::redactLocalPaths(const QString &text)
{
    static const QRegularExpression unixHome(QStringLiteral("(?:/home/|/Users/)[^/\\s]+"));
    static const QRegularExpression windowsHome(QStringLiteral("[A-Za-z]:[\\\\/]Users[\\\\/][^\\\\/\\s]+"));

    QString redacted = text;
    redacted.replace(windowsHome, QStringLiteral("%USERPROFILE%"));
    redacted.replace(unixHome, QStringLiteral("$HOME"));
    return redacted;
}
