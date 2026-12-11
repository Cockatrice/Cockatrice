#include "sentry_feedback_submitter.h"

#include <QDateTime>
#include <QJsonDocument>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUuid>

namespace
{
/**
 * @brief 32 lowercase hex characters, the shape Sentry expects for an event id.
 */
QString newEventId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces).remove(QLatin1Char('-'));
}
} // namespace

SentryFeedbackSubmitter::SentryFeedbackSubmitter(const SentryDsn &_dsn,
                                                 const QString &_transport,
                                                 const QString &_release,
                                                 QObject *parent)
    : FeedbackSubmitter(parent), dsn(_dsn), transport(_transport), release(_release)
{
    registerResultType();
}

QUrl SentryFeedbackSubmitter::envelopeUrl(const QString &dsnString)
{
    const SentryDsn parsed = SentryDsn::parse(dsnString);
    return QUrl(parsed.envelopeUrl());
}

QByteArray SentryFeedbackSubmitter::authHeader(const SentryDsn &dsn, const QString &release)
{
    if (!dsn.valid) {
        return QByteArray();
    }
    const QString client =
        release.isEmpty() ? QStringLiteral("cockatrice") : QStringLiteral("cockatrice/%1").arg(release);
    return QStringLiteral("Sentry sentry_version=7, sentry_client=%1, sentry_key=%2").arg(client, dsn.key).toUtf8();
}

QByteArray SentryFeedbackSubmitter::buildEnvelope(const SentryDsn &dsn,
                                                  const QString &eventId,
                                                  const QJsonObject &event,
                                                  const QString &logText)
{
    const QByteArray eventPayload = QJsonDocument(event).toJson(QJsonDocument::Compact);
    const QByteArray logPayload = logText.toUtf8();

    QJsonObject header;
    header[QStringLiteral("event_id")] = eventId;
    header[QStringLiteral("dsn")] = QStringLiteral("%1://%2@%3/%4").arg(dsn.scheme, dsn.key, dsn.host, dsn.projectId);
    header[QStringLiteral("sent_at")] = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);

    QJsonObject eventItem;
    eventItem[QStringLiteral("type")] = QStringLiteral("event");
    eventItem[QStringLiteral("length")] = eventPayload.size();

    QByteArray envelope;
    envelope.append(QJsonDocument(header).toJson(QJsonDocument::Compact));
    envelope.append('\n');
    envelope.append(QJsonDocument(eventItem).toJson(QJsonDocument::Compact));
    envelope.append('\n');
    envelope.append(eventPayload);
    envelope.append('\n');

    if (!logPayload.isEmpty()) {
        QJsonObject attachmentItem;
        attachmentItem[QStringLiteral("type")] = QStringLiteral("attachment");
        attachmentItem[QStringLiteral("length")] = logPayload.size();
        attachmentItem[QStringLiteral("filename")] = QStringLiteral("feedback-log.txt");
        attachmentItem[QStringLiteral("content_type")] = QStringLiteral("text/plain; charset=utf-8");
        envelope.append(QJsonDocument(attachmentItem).toJson(QJsonDocument::Compact));
        envelope.append('\n');
        envelope.append(logPayload);
        envelope.append('\n');
    }
    return envelope;
}

void SentryFeedbackSubmitter::submit(const FeedbackReport &report)
{
    if (!dsn.valid) {
        FeedbackResult result;
        result.status = FeedbackResult::Status::Failed;
        result.error = QStringLiteral("no feedback DSN configured");
        emit finished(result);
        return;
    }

    const QString eventId = newEventId();
    const QJsonObject event = report.toSentryEventJson(eventId, transport, release, QDateTime::currentDateTimeUtc());
    const QByteArray envelope = buildEnvelope(dsn, eventId, event, report.includeLog ? report.logExcerpt : QString());

    QNetworkRequest request{QUrl(dsn.envelopeUrl())};
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/x-sentry-envelope"));
    request.setRawHeader("X-Sentry-Auth", authHeader(dsn, release));
    request.setTransferTimeout(15000);

    QNetworkReply *reply = network.post(request, envelope);
    connect(reply, &QNetworkReply::finished, this, [this, reply, eventId] { handleReply(reply, eventId); });
}

void SentryFeedbackSubmitter::handleReply(QNetworkReply *reply, const QString &eventId)
{
    reply->deleteLater();

    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    FeedbackResult result;
    if (reply->error() == QNetworkReply::NoError && status >= 200 && status < 300) {
        result.status = FeedbackResult::Status::Sent;
        result.eventId = eventId;
    } else {
        result.status = FeedbackResult::Status::Failed;
        // Short and log-safe: no URL, no DSN key, no report text.
        result.error =
            reply->error() == QNetworkReply::NoError ? QStringLiteral("HTTP %1").arg(status) : reply->errorString();
    }
    emit finished(result);
}
