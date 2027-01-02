#include "client/network/update/client/release_history.h"

#include "gtest/gtest.h"

namespace
{
class TestRelease : public Release
{
public:
    explicit TestRelease(const QString &tag, const QString &name = QString())
    {
        setTagName(tag);
        setName(name.isEmpty() ? tag : name);
    }
};

TEST(ReleaseHistory, ParsesVersionStringsAndTags)
{
    const auto stable = ReleaseHistory::parseVersion(QStringLiteral("3.2.0 (2026-12-29)"));
    ASSERT_TRUE(stable.has_value());
    EXPECT_EQ(stable->major, 3);
    EXPECT_EQ(stable->minor, 2);
    EXPECT_EQ(stable->patch, 0);
    EXPECT_FALSE(stable->isPrerelease());

    const auto beta = ReleaseHistory::parseVersion(QStringLiteral("3.2.0-beta.10 (2026-12-29)"));
    ASSERT_TRUE(beta.has_value());
    EXPECT_TRUE(beta->isPrerelease());
    EXPECT_EQ(beta->prerelease, QStringList({QStringLiteral("beta"), QStringLiteral("10")}));

    const auto releaseTag = ReleaseHistory::versionFromTag(QStringLiteral("2026-10-25-Release-3.1.2"));
    ASSERT_TRUE(releaseTag.has_value());
    EXPECT_EQ(releaseTag->minor, 1);
    EXPECT_EQ(releaseTag->patch, 2);

    const auto betaTag = ReleaseHistory::versionFromTag(QStringLiteral("2026-12-29-Development-3.2.0-beta.10"));
    ASSERT_TRUE(betaTag.has_value());
    EXPECT_TRUE(betaTag->isPrerelease());
}

TEST(ReleaseHistory, OrdersPrereleasesAndStableReleases)
{
    const auto beta2 = ReleaseHistory::parseVersion(QStringLiteral("3.2.0-beta.2"));
    const auto beta10 = ReleaseHistory::parseVersion(QStringLiteral("3.2.0-beta.10"));
    const auto stable = ReleaseHistory::parseVersion(QStringLiteral("3.2.0"));
    ASSERT_TRUE(beta2 && beta10 && stable);

    EXPECT_TRUE(ReleaseHistory::isNewer(*beta10, *beta2));
    EXPECT_TRUE(ReleaseHistory::isNewer(*stable, *beta10));
    EXPECT_FALSE(ReleaseHistory::isNewer(*beta2, *stable));
}

TEST(ReleaseHistory, PicksOnlyReleasesBetweenCurrentAndLatest)
{
    const TestRelease latest(QStringLiteral("2026-12-29-Development-3.2.0-beta.10"));
    const QList<Release> candidates = {
        TestRelease(QStringLiteral("2026-12-28-Development-3.2.0-beta.9")),
        TestRelease(QStringLiteral("2026-12-21-Development-3.2.0-beta.8")),
        TestRelease(QStringLiteral("2026-12-17-Development-3.2.0-beta.7")),
        TestRelease(QStringLiteral("2026-10-25-Release-3.1.2")),
        TestRelease(QStringLiteral("not-a-version")),
    };

    const QList<Release> between =
        ReleaseHistory::releasesBetween(candidates, QStringLiteral("3.2.0-beta.7 (2026-12-17)"), latest);
    ASSERT_EQ(between.size(), 2);
    EXPECT_EQ(between.at(0).getTagName(), QStringLiteral("2026-12-28-Development-3.2.0-beta.9"));
    EXPECT_EQ(between.at(1).getTagName(), QStringLiteral("2026-12-21-Development-3.2.0-beta.8"));
}

TEST(ReleaseHistory, StableCurrentSkipsOlderReleases)
{
    const TestRelease latest(QStringLiteral("2026-10-25-Release-3.1.2"));
    const QList<Release> candidates = {
        TestRelease(QStringLiteral("2026-10-10-Release-3.1.1")),
        TestRelease(QStringLiteral("2026-10-03-Release-3.1.0")),
        TestRelease(QStringLiteral("2026-06-26-Release-3.0.2")),
    };

    const QList<Release> between =
        ReleaseHistory::releasesBetween(candidates, QStringLiteral("3.1.0 (2026-10-03)"), latest);
    ASSERT_EQ(between.size(), 1);
    EXPECT_EQ(between.at(0).getTagName(), QStringLiteral("2026-10-10-Release-3.1.1"));
}

TEST(ReleaseHistory, LatestOrCurrentOnLatestYieldsNoIntermediates)
{
    const TestRelease latest(QStringLiteral("2026-10-25-Release-3.1.2"));
    const QList<Release> candidates = {
        TestRelease(QStringLiteral("2026-10-10-Release-3.1.1")),
    };

    EXPECT_TRUE(ReleaseHistory::releasesBetween(candidates, QStringLiteral("3.1.2 (2026-10-25)"), latest).isEmpty());
    EXPECT_TRUE(ReleaseHistory::releasesBetween(candidates, QStringLiteral("unknown"), latest).isEmpty());
}
} // namespace

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
