#include "interface/widgets/server/user/buddy_presence_counts.h"

#include "gtest/gtest.h"

TEST(BuddyPresenceCountsTest, EmptyLists)
{
    const BuddyPresenceCounts counts = countBuddyPresence({}, {});
    EXPECT_EQ(counts.online, 0);
    EXPECT_EQ(counts.offline, 0);
}

TEST(BuddyPresenceCountsTest, AllBuddiesOffline)
{
    const BuddyPresenceCounts counts =
        countBuddyPresence({QStringLiteral("Alice"), QStringLiteral("Bob")}, {QStringLiteral("Carol")});
    EXPECT_EQ(counts.online, 0);
    EXPECT_EQ(counts.offline, 2);
}

TEST(BuddyPresenceCountsTest, AllBuddiesOnline)
{
    const BuddyPresenceCounts counts =
        countBuddyPresence({QStringLiteral("Alice"), QStringLiteral("Bob")},
                           {QStringLiteral("Alice"), QStringLiteral("Bob"), QStringLiteral("Carol")});
    EXPECT_EQ(counts.online, 2);
    EXPECT_EQ(counts.offline, 0);
}

TEST(BuddyPresenceCountsTest, MixedBuddies)
{
    const BuddyPresenceCounts counts =
        countBuddyPresence({QStringLiteral("Alice"), QStringLiteral("Bob"), QStringLiteral("Carol")},
                           {QStringLiteral("Bob"), QStringLiteral("Dave")});
    EXPECT_EQ(counts.online, 1);
    EXPECT_EQ(counts.offline, 2);
}

TEST(BuddyPresenceCountsTest, MatchingIsCaseInsensitive)
{
    const BuddyPresenceCounts counts =
        countBuddyPresence({QStringLiteral("Alice"), QStringLiteral("BoB"), QStringLiteral("carol")},
                           {QStringLiteral("ALICE"), QStringLiteral("bob"), QStringLiteral("CAROL")});
    EXPECT_EQ(counts.online, 3);
    EXPECT_EQ(counts.offline, 0);
}
