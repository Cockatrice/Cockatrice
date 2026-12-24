/**
 * @file sentry_feedback_submitter.h
 * @ingroup Core
 */

#ifndef SENTRY_FEEDBACK_SUBMITTER_H
#define SENTRY_FEEDBACK_SUBMITTER_H

#include "../crash/sentry_dsn.h"
#include "feedback_submitter.h"

#include <QByteArray>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QString>
#include <QUrl>

class QNetworkReply;

/**
 * @brief Posts one feedback envelope to a Sentry project with Qt Network.
 *
 * `sentry-native` supports a single DSN per process, so feedback never calls
 * `sentry_init`: it builds the envelope itself (event plus an optional redacted
 * `feedback-log.txt` attachment) and POSTs it once to
 * `<scheme>://<host>/api/<project>/envelope/`. No retry, no background queue.
 *
 * @par Transport tag
 * A dedicated feedback DSN sends `feedback.transport=separate`; reusing the
 * crash DSN (because no feedback project is configured) sends `shared`.
 */
class SentryFeedbackSubmitter : public FeedbackSubmitter
{
    Q_OBJECT
public:
    /**
     * @param transport `separate` or `shared`; stored in the event tags.
     * @param release Sentry release string (the client version); may be empty.
     */
    SentryFeedbackSubmitter(const SentryDsn &dsn,
                            const QString &transport,
                            const QString &release,
                            QObject *parent = nullptr);

    void submit(const FeedbackReport &report) override;

    //! \brief The envelope endpoint of \a dsn, or an empty QUrl when it does not parse.
    static QUrl envelopeUrl(const QString &dsn);

    /**
     * @brief The exact bytes POSTed for one report.
     *
     * Item order is header, event, attachment. An empty @a logText omits the
     * attachment. Each `length` is the UTF-8 byte count of its payload, which is
     * what Sentry uses to split the stream.
     */
    static QByteArray
    buildEnvelope(const SentryDsn &dsn, const QString &eventId, const QJsonObject &event, const QString &logText);

    //! \brief `X-Sentry-Auth` value for \a dsn and \a release.
    static QByteArray authHeader(const SentryDsn &dsn, const QString &release);

private:
    SentryDsn dsn;
    QString transport;
    QString release;
    QNetworkAccessManager network;

    void handleReply(QNetworkReply *reply, const QString &eventId);
};

#endif // SENTRY_FEEDBACK_SUBMITTER_H
