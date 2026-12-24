#include "client/crash/sentry_dsn.h"

#include <QString>
#include <gtest/gtest.h>

namespace
{
TEST(SentryDsn, ParsesHostedDsn)
{
    const SentryDsn dsn = SentryDsn::parse(QStringLiteral("https://abc123@o42.ingest.sentry.io/7654321"));
    ASSERT_TRUE(dsn.valid);
    EXPECT_EQ(dsn.scheme, QStringLiteral("https"));
    EXPECT_EQ(dsn.key, QStringLiteral("abc123"));
    EXPECT_EQ(dsn.host, QStringLiteral("o42.ingest.sentry.io"));
    EXPECT_EQ(dsn.projectId, QStringLiteral("7654321"));
    EXPECT_EQ(dsn.envelopeUrl(), QStringLiteral("https://o42.ingest.sentry.io/api/7654321/envelope/"));
}

TEST(SentryDsn, KeepsPlainHttpForSelfHosted)
{
    const SentryDsn dsn = SentryDsn::parse(QStringLiteral("http://key@glitchtip.local:8000/7"));
    ASSERT_TRUE(dsn.valid);
    EXPECT_EQ(dsn.envelopeUrl(), QStringLiteral("http://glitchtip.local:8000/api/7/envelope/"));
}

TEST(SentryDsn, EmptyAndMalformedDsnAreInvalid)
{
    EXPECT_FALSE(SentryDsn::parse(QString()).valid);
    EXPECT_FALSE(SentryDsn::parse(QStringLiteral("not a dsn")).valid);
    // Missing key.
    EXPECT_FALSE(SentryDsn::parse(QStringLiteral("https://host.example/123")).valid);
    // Missing numeric project id.
    EXPECT_FALSE(SentryDsn::parse(QStringLiteral("https://key@host.example/feedback")).valid);
    EXPECT_TRUE(SentryDsn::parse(QString()).envelopeUrl().isEmpty());
}

TEST(SentryDsn, PathPrefixedDsnDoesNotParse)
{
    // Mirrors the unanchored matcher in cmake/CrashReporting.cmake: a GlitchTip DSN
    // behind a subpath is rejected rather than turned into a wrong endpoint.
    EXPECT_FALSE(SentryDsn::parse(QStringLiteral("https://key@host.example/sentry/123")).valid);
}

TEST(SentryDsn, DescribeNeverLeaksTheKey)
{
    const SentryDsn dsn = SentryDsn::parse(QStringLiteral("https://supersecret@host.example/42"));
    ASSERT_TRUE(dsn.valid);
    const QString description = dsn.describe();
    EXPECT_TRUE(description.contains(QStringLiteral("host.example")));
    EXPECT_TRUE(description.contains(QStringLiteral("42")));
    EXPECT_FALSE(description.contains(QStringLiteral("supersecret")));
    EXPECT_FALSE(description.contains(dsn.key));
}

TEST(SentryDsn, InvalidDsnHasNoEnvelopeOrDescription)
{
    const SentryDsn dsn = SentryDsn::parse(QStringLiteral("garbage"));
    EXPECT_FALSE(dsn.valid);
    EXPECT_TRUE(dsn.envelopeUrl().isEmpty());
    EXPECT_TRUE(dsn.describe().isEmpty());
}
} // namespace
