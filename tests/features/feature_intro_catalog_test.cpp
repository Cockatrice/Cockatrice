#include "feature_intro.h"

#include <QSet>
#include <QVersionNumber>
#include <gtest/gtest.h>

namespace
{
TEST(FeatureIntroCatalog, IdsAreUniqueAndStable)
{
    QSet<QString> ids;
    for (const FeatureIntro &intro : FeatureIntro::catalog()) {
        ASSERT_FALSE(intro.id.isEmpty());
        ASSERT_FALSE(ids.contains(intro.id)) << "duplicate id: " << intro.id.toStdString();
        // The id is the settings key. A slash would silently create a subgroup.
        ASSERT_FALSE(intro.id.contains('/')) << "id must not contain '/': " << intro.id.toStdString();
        ids.insert(intro.id);
    }
}

TEST(FeatureIntroCatalog, EveryEntryCarriesItsCopy)
{
    for (const FeatureIntro &intro : FeatureIntro::catalog()) {
        EXPECT_FALSE(intro.title.isEmpty()) << intro.id.toStdString();
        EXPECT_FALSE(intro.body.isEmpty()) << intro.id.toStdString();
        EXPECT_FALSE(intro.acceptLabel.isEmpty()) << intro.id.toStdString();

        switch (intro.shape) {
            case FeatureIntroShape::OptIn:
            case FeatureIntroShape::Rework:
                EXPECT_FALSE(intro.declineLabel.isEmpty()) << intro.id.toStdString();
                EXPECT_FALSE(intro.badgeTooltip.isEmpty()) << intro.id.toStdString();
                EXPECT_FALSE(intro.settingsPage.isEmpty()) << intro.id.toStdString();
                EXPECT_FALSE(intro.settingsQuery.isEmpty()) << intro.id.toStdString();
                break;
            case FeatureIntroShape::Announcement:
                EXPECT_TRUE(intro.declineLabel.isEmpty()) << intro.id.toStdString();
                EXPECT_TRUE(intro.declinedOutcome.isEmpty()) << intro.id.toStdString();
                EXPECT_TRUE(intro.badgeTooltip.isEmpty()) << intro.id.toStdString();
                EXPECT_TRUE(intro.settingsPage.isEmpty()) << intro.id.toStdString();
                EXPECT_TRUE(intro.settingsQuery.isEmpty()) << intro.id.toStdString();
                EXPECT_TRUE(intro.settingsGroup.isEmpty()) << intro.id.toStdString();
                break;
        }
    }
}

TEST(FeatureIntroCatalog, EveryEntryHasAUsableRevisionAndRelease)
{
    for (const FeatureIntro &intro : FeatureIntro::catalog()) {
        EXPECT_GE(intro.revision, 1) << intro.id.toStdString();
        EXPECT_FALSE(QVersionNumber::fromString(intro.introducedIn).isNull())
            << intro.id.toStdString() << " introducedIn=" << intro.introducedIn.toStdString();
    }
}

TEST(FeatureIntroCatalog, EveryReworkExplainsItsUndo)
{
    for (const FeatureIntro &intro : FeatureIntro::catalog()) {
        if (intro.shape != FeatureIntroShape::Rework) {
            continue;
        }
        // "Use classic" flips a real behavior, so the user must be told what they now have.
        EXPECT_FALSE(intro.declinedOutcome.isEmpty()) << intro.id.toStdString();
    }
}

TEST(FeatureIntroCatalog, HoverCardPanelEntryMatchesTheShippedRollout)
{
    const FeatureIntro *intro = FeatureIntro::find(QStringLiteral("cards-hover-panel"));
    ASSERT_NE(intro, nullptr);
    ASSERT_EQ(intro->shape, FeatureIntroShape::Rework);
    ASSERT_EQ(intro->introducedIn, QStringLiteral("3.2.0"));
    // Data-driven badge: the dialog finds this group by object name on the page.
    ASSERT_EQ(intro->settingsGroup, QStringLiteral("hover-panel"));
}

TEST(FeatureIntroCatalog, DeckBoxEntryMatchesTheShippedRollout)
{
    const FeatureIntro *intro = FeatureIntro::find(QStringLiteral("visual-deck-storage-deck-box"));
    ASSERT_NE(intro, nullptr);
    ASSERT_EQ(intro->shape, FeatureIntroShape::Rework);
    ASSERT_EQ(intro->introducedIn, QStringLiteral("3.2.0"));
    ASSERT_EQ(intro->surface, QStringLiteral("deck-storage"));
    // Data-driven badge: the dialog finds this group by object name on the page.
    ASSERT_EQ(intro->settingsGroup, QStringLiteral("deck-editor"));
}

TEST(FeatureIntroCatalog, SendFeedbackEntryMatchesTheShippedRollout)
{
    const FeatureIntro *intro = FeatureIntro::find(QStringLiteral("send-feedback"));
    ASSERT_NE(intro, nullptr);
    ASSERT_EQ(intro->shape, FeatureIntroShape::Announcement);
    ASSERT_EQ(intro->introducedIn, QStringLiteral("3.2.0"));
    ASSERT_TRUE(intro->surface.isEmpty());
}

TEST(FeatureIntroCatalog, GameShortcutsEntryMatchesTheShippedRollout)
{
    const FeatureIntro *intro = FeatureIntro::find(QStringLiteral("game-shortcuts"));
    ASSERT_NE(intro, nullptr);
    ASSERT_EQ(intro->shape, FeatureIntroShape::Rework);
    ASSERT_EQ(intro->introducedIn, QStringLiteral("3.2.0"));
    ASSERT_EQ(intro->surface, QStringLiteral("game"));
    ASSERT_EQ(intro->settingsPage, QStringLiteral("shortcuts"));
    ASSERT_EQ(intro->settingsQuery, QStringLiteral("Game shortcut profile:"));
    ASSERT_EQ(intro->settingsGroup, QStringLiteral("shortcut-editor"));
}

TEST(FeatureIntroCatalog, BadgeGroupOnlyExistsOnAKnownPage)
{
    for (const FeatureIntro &intro : FeatureIntro::catalog()) {
        if (intro.settingsGroup.isEmpty()) {
            continue;
        }
        // The settings dialog can only place a badge when it knows which page holds
        // the named group, so a group key without a page would be silently ignored.
        EXPECT_FALSE(intro.settingsPage.isEmpty()) << intro.id.toStdString();
    }
}

TEST(FeatureIntroCatalog, UnknownIdIsNotFound)
{
    ASSERT_EQ(FeatureIntro::find(QStringLiteral("no-such-feature")), nullptr);
}
} // namespace
