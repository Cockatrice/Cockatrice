#include "client/crash/sentry_dsn.h"
#include "client/feedback/sentry_feedback_submitter.h"

#include <QByteArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QString>
#include <QUrl>
#include <gtest/gtest.h>

namespace
{
const QString DsnString = QStringLiteral("https://feedback-key@host.example/42");
const QString EventId = QStringLiteral("0123456789abcdef0123456789abcdef");

SentryDsn sampleDsn()
{
    return SentryDsn::parse(DsnString);
}

QJsonObject sampleEvent(const QString &eventId)
{
    QJsonObject event;
    event[QStringLiteral("event_id")] = eventId;
    event[QStringLiteral("message")] = QStringLiteral("Feedback: Bug — Game (café)");
    return event;
}

/**
 * @brief Sentry reads an envelope as item-header line, `length` payload bytes, `\n`.
 *
 * Reading by the declared length is what lets a payload (the log) contain
 * newlines without being mistaken for an item boundary.
 */
struct EnvelopeReader
{
    explicit EnvelopeReader(const QByteArray &_data) : data(_data)
    {
    }

    QByteArray readLine()
    {
        const int newline = data.indexOf('\n', offset);
        if (newline < 0) {
            const QByteArray rest = data.mid(offset);
            offset = data.size();
            return rest;
        }
        const QByteArray line = data.mid(offset, newline - offset);
        offset = newline + 1;
        return line;
    }

    QByteArray readBytes(int count)
    {
        const QByteArray payload = data.mid(offset, count);
        offset += count;
        return payload;
    }

    [[nodiscard]] int remaining() const
    {
        return data.size() - offset;
    }

    QByteArray data;
    int offset = 0;
};

struct ParsedEnvelope
{
    QJsonObject header;
    QJsonObject eventItem;
    QByteArray eventPayload;
    bool hasAttachment = false;
    QJsonObject attachmentItem;
    QByteArray attachmentPayload;
};

ParsedEnvelope parseEnvelope(const QByteArray &envelope)
{
    EnvelopeReader reader(envelope);
    ParsedEnvelope parsed;
    parsed.header = QJsonDocument::fromJson(reader.readLine()).object();
    parsed.eventItem = QJsonDocument::fromJson(reader.readLine()).object();
    parsed.eventPayload = reader.readBytes(parsed.eventItem.value(QStringLiteral("length")).toInt());
    // The separator newline after the payload.
    EXPECT_EQ(reader.readLine(), QByteArray());
    if (reader.remaining() > 0) {
        parsed.hasAttachment = true;
        parsed.attachmentItem = QJsonDocument::fromJson(reader.readLine()).object();
        parsed.attachmentPayload = reader.readBytes(parsed.attachmentItem.value(QStringLiteral("length")).toInt());
        EXPECT_EQ(reader.readLine(), QByteArray());
    }
    EXPECT_EQ(reader.remaining(), 0);
    return parsed;
}

TEST(SentryFeedbackSubmitter, EnvelopeHasHeaderEventThenAttachment)
{
    const SentryDsn dsn = sampleDsn();
    ASSERT_TRUE(dsn.valid);
    const QString logText = QStringLiteral("café\n");

    const ParsedEnvelope parsed =
        parseEnvelope(SentryFeedbackSubmitter::buildEnvelope(dsn, EventId, sampleEvent(EventId), logText));

    EXPECT_EQ(parsed.header.value(QStringLiteral("event_id")).toString(), EventId);
    EXPECT_EQ(parsed.header.value(QStringLiteral("dsn")).toString(), DsnString);
    EXPECT_FALSE(parsed.header.value(QStringLiteral("sent_at")).toString().isEmpty());

    EXPECT_EQ(parsed.eventItem.value(QStringLiteral("type")).toString(), QStringLiteral("event"));
    EXPECT_EQ(QJsonDocument::fromJson(parsed.eventPayload).object().value(QStringLiteral("event_id")).toString(),
              EventId);

    ASSERT_TRUE(parsed.hasAttachment);
    EXPECT_EQ(parsed.attachmentItem.value(QStringLiteral("type")).toString(), QStringLiteral("attachment"));
    EXPECT_EQ(parsed.attachmentItem.value(QStringLiteral("filename")).toString(), QStringLiteral("feedback-log.txt"));
    EXPECT_EQ(parsed.attachmentPayload, logText.toUtf8());
}

TEST(SentryFeedbackSubmitter, ItemLengthsAreUtf8ByteCounts)
{
    const SentryDsn dsn = sampleDsn();
    ASSERT_TRUE(dsn.valid);
    const QJsonObject event = sampleEvent(EventId);
    // "café\n" is five QString characters but six UTF-8 bytes; Sentry splits on bytes.
    const QString logText = QStringLiteral("café\n");
    ASSERT_EQ(logText.size(), 5);
    ASSERT_EQ(logText.toUtf8().size(), 6);

    const ParsedEnvelope parsed = parseEnvelope(SentryFeedbackSubmitter::buildEnvelope(dsn, EventId, event, logText));
    const QByteArray expectedEvent = QJsonDocument(event).toJson(QJsonDocument::Compact);

    EXPECT_EQ(parsed.eventItem.value(QStringLiteral("length")).toInt(), expectedEvent.size());
    EXPECT_EQ(parsed.eventPayload.size(), expectedEvent.size());
    EXPECT_EQ(parsed.attachmentItem.value(QStringLiteral("length")).toInt(), logText.toUtf8().size());
    EXPECT_EQ(parsed.attachmentItem.value(QStringLiteral("length")).toInt(), 6);
    EXPECT_NE(parsed.attachmentItem.value(QStringLiteral("length")).toInt(), logText.size());
}

TEST(SentryFeedbackSubmitter, EnvelopeOmitsAttachmentWithoutLog)
{
    const SentryDsn dsn = sampleDsn();
    ASSERT_TRUE(dsn.valid);

    const QByteArray envelope = SentryFeedbackSubmitter::buildEnvelope(dsn, EventId, sampleEvent(EventId), QString());
    const ParsedEnvelope parsed = parseEnvelope(envelope);

    EXPECT_FALSE(parsed.hasAttachment);
    EXPECT_FALSE(envelope.contains("feedback-log.txt"));
    EXPECT_EQ(parsed.eventItem.value(QStringLiteral("length")).toInt(),
              QJsonDocument(sampleEvent(EventId)).toJson(QJsonDocument::Compact).size());
}

TEST(SentryFeedbackSubmitter, HeaderEventIdMatchesEventAndIsHex)
{
    const SentryDsn dsn = sampleDsn();
    ASSERT_TRUE(dsn.valid);

    const ParsedEnvelope parsed =
        parseEnvelope(SentryFeedbackSubmitter::buildEnvelope(dsn, EventId, sampleEvent(EventId), QString()));
    const QString headerId = parsed.header.value(QStringLiteral("event_id")).toString();
    const QString payloadId =
        QJsonDocument::fromJson(parsed.eventPayload).object().value(QStringLiteral("event_id")).toString();

    EXPECT_EQ(headerId, payloadId);
    const QRegularExpression hexId(QStringLiteral("^[0-9a-f]{32}$"));
    EXPECT_TRUE(hexId.match(headerId).hasMatch());
    EXPECT_TRUE(hexId.match(payloadId).hasMatch());
}

TEST(SentryFeedbackSubmitter, AuthHeaderNamesKeyAndClient)
{
    const SentryDsn dsn = sampleDsn();
    ASSERT_TRUE(dsn.valid);

    const QByteArray header = SentryFeedbackSubmitter::authHeader(dsn, QStringLiteral("3.2.0"));
    EXPECT_TRUE(header.contains(QByteArrayLiteral("sentry_key=") + dsn.key.toUtf8()));
    EXPECT_TRUE(header.contains(QByteArrayLiteral("sentry_client=cockatrice/3.2.0")));
    EXPECT_TRUE(header.contains(QByteArrayLiteral("sentry_version=7")));
    // No release still names the client.
    EXPECT_TRUE(
        SentryFeedbackSubmitter::authHeader(dsn, QString()).contains(QByteArrayLiteral("sentry_client=cockatrice")));
}

TEST(SentryFeedbackSubmitter, EnvelopeUrlBuildsApiPath)
{
    const QUrl url = SentryFeedbackSubmitter::envelopeUrl(QStringLiteral("https://key@host/42"));
    EXPECT_EQ(url.toString(), QStringLiteral("https://host/api/42/envelope/"));
    EXPECT_TRUE(SentryFeedbackSubmitter::envelopeUrl(QString()).isEmpty());
}
} // namespace
