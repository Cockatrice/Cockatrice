#include "feature_intro_actions.h"

#include <QTemporaryDir>
#include <gtest/gtest.h>
#include <libcockatrice/settings/cards_display_settings.h>
#include <libcockatrice/settings/visual_deck_storage_settings.h>

namespace
{
using Trigger = CardsDisplaySettings::HoverPanelTrigger;
using PreviewStyle = VisualDeckStorageSettings::DeckPreviewStyle;

class FeatureIntroActionsTest : public ::testing::Test
{
protected:
    QTemporaryDir tempDir;

    [[nodiscard]] QString settingsPath() const
    {
        return tempDir.path() + "/";
    }
};

FeatureIntroHandlers hoverHandlers(CardsDisplaySettings &cards, VisualDeckStorageSettings &visualDeckStorage)
{
    return FeatureIntroHandlers::forId(QStringLiteral("cards-hover-panel"), cards, visualDeckStorage);
}

FeatureIntroHandlers deckBoxHandlers(CardsDisplaySettings &cards, VisualDeckStorageSettings &visualDeckStorage)
{
    return FeatureIntroHandlers::forId(QStringLiteral("visual-deck-storage-deck-box"), cards, visualDeckStorage);
}

TEST_F(FeatureIntroActionsTest, UnknownIdHasNoHandlers)
{
    CardsDisplaySettings cards(settingsPath(), nullptr);
    VisualDeckStorageSettings visualDeckStorage(settingsPath(), nullptr);

    const FeatureIntroHandlers handlers =
        FeatureIntroHandlers::forId(QStringLiteral("no-such-feature"), cards, visualDeckStorage);
    EXPECT_FALSE(handlers.isConfigured);
    EXPECT_FALSE(handlers.isAlternativeActive);
    EXPECT_FALSE(handlers.applyAccept);
    EXPECT_FALSE(handlers.applyDecline);
}

TEST_F(FeatureIntroActionsTest, ShippedDefaultsAreNotConfigured)
{
    CardsDisplaySettings cards(settingsPath(), nullptr);
    VisualDeckStorageSettings visualDeckStorage(settingsPath(), nullptr);

    const FeatureIntroHandlers handlers = hoverHandlers(cards, visualDeckStorage);
    ASSERT_TRUE(handlers.isConfigured);
    ASSERT_TRUE(handlers.isAlternativeActive);
    EXPECT_FALSE(handlers.isConfigured());
    EXPECT_FALSE(handlers.isAlternativeActive());
}

TEST_F(FeatureIntroActionsTest, OneNonDefaultTriggerCountsAsConfigured)
{
    CardsDisplaySettings cards(settingsPath(), nullptr);
    VisualDeckStorageSettings visualDeckStorage(settingsPath(), nullptr);
    cards.setHoverFirstTrigger(Trigger::HoverPanelTriggerWheel);

    const FeatureIntroHandlers handlers = hoverHandlers(cards, visualDeckStorage);
    ASSERT_TRUE(handlers.isConfigured);
    ASSERT_TRUE(handlers.isAlternativeActive);
    EXPECT_TRUE(handlers.isConfigured());
    EXPECT_FALSE(handlers.isAlternativeActive());
}

TEST_F(FeatureIntroActionsTest, ZoomOnlyFirstStageCountsAsConfigured)
{
    CardsDisplaySettings cards(settingsPath(), nullptr);
    VisualDeckStorageSettings visualDeckStorage(settingsPath(), nullptr);
    cards.setHoverFirstOpensFlyout(false);

    const FeatureIntroHandlers handlers = hoverHandlers(cards, visualDeckStorage);
    ASSERT_TRUE(handlers.isConfigured);
    EXPECT_TRUE(handlers.isConfigured());
    EXPECT_FALSE(handlers.isAlternativeActive());
}

TEST_F(FeatureIntroActionsTest, BothTriggersOffIsTheClassicBehavior)
{
    CardsDisplaySettings cards(settingsPath(), nullptr);
    VisualDeckStorageSettings visualDeckStorage(settingsPath(), nullptr);
    cards.setHoverFirstTrigger(Trigger::HoverPanelTriggerOff);
    cards.setHoverSecondTrigger(Trigger::HoverPanelTriggerOff);

    const FeatureIntroHandlers handlers = hoverHandlers(cards, visualDeckStorage);
    ASSERT_TRUE(handlers.isConfigured);
    ASSERT_TRUE(handlers.isAlternativeActive);
    EXPECT_TRUE(handlers.isConfigured());
    EXPECT_TRUE(handlers.isAlternativeActive());
}

TEST_F(FeatureIntroActionsTest, AcceptOnShippedDefaultsWritesNothing)
{
    CardsDisplaySettings cards(settingsPath(), nullptr);
    VisualDeckStorageSettings visualDeckStorage(settingsPath(), nullptr);

    const FeatureIntroHandlers handlers = hoverHandlers(cards, visualDeckStorage);
    ASSERT_TRUE(handlers.applyAccept);
    const FeatureIntroAction undo = handlers.applyAccept();
    EXPECT_FALSE(undo);
}

TEST_F(FeatureIntroActionsTest, DeclineWritesOffAndUndoRestoresBothTriggers)
{
    CardsDisplaySettings cards(settingsPath(), nullptr);
    VisualDeckStorageSettings visualDeckStorage(settingsPath(), nullptr);
    cards.setHoverFirstTrigger(Trigger::HoverPanelTriggerRightClick);
    cards.setHoverSecondTrigger(Trigger::HoverPanelTriggerWheel);

    const FeatureIntroHandlers handlers = hoverHandlers(cards, visualDeckStorage);
    ASSERT_TRUE(handlers.applyDecline);
    const FeatureIntroAction undo = handlers.applyDecline();

    EXPECT_EQ(cards.getHoverFirstTrigger(), Trigger::HoverPanelTriggerOff);
    EXPECT_EQ(cards.getHoverSecondTrigger(), Trigger::HoverPanelTriggerOff);

    ASSERT_TRUE(undo);
    undo();
    EXPECT_EQ(cards.getHoverFirstTrigger(), Trigger::HoverPanelTriggerRightClick);
    EXPECT_EQ(cards.getHoverSecondTrigger(), Trigger::HoverPanelTriggerWheel);
}

TEST_F(FeatureIntroActionsTest, AcceptAfterDeclineRestoresRightClickAndUndoRestoresOff)
{
    CardsDisplaySettings cards(settingsPath(), nullptr);
    VisualDeckStorageSettings visualDeckStorage(settingsPath(), nullptr);
    cards.setHoverFirstTrigger(Trigger::HoverPanelTriggerOff);
    cards.setHoverSecondTrigger(Trigger::HoverPanelTriggerOff);
    cards.setHoverFirstOpensFlyout(false);

    const FeatureIntroHandlers handlers = hoverHandlers(cards, visualDeckStorage);
    ASSERT_TRUE(handlers.applyAccept);
    const FeatureIntroAction undo = handlers.applyAccept();

    EXPECT_EQ(cards.getHoverFirstTrigger(), Trigger::HoverPanelTriggerRightClick);
    EXPECT_EQ(cards.getHoverSecondTrigger(), Trigger::HoverPanelTriggerRightClick);
    EXPECT_TRUE(cards.getHoverFirstOpensFlyout());

    ASSERT_TRUE(undo);
    undo();
    EXPECT_EQ(cards.getHoverFirstTrigger(), Trigger::HoverPanelTriggerOff);
    EXPECT_EQ(cards.getHoverSecondTrigger(), Trigger::HoverPanelTriggerOff);
    EXPECT_FALSE(cards.getHoverFirstOpensFlyout());
}

TEST_F(FeatureIntroActionsTest, DeckBoxIsTheShippedStyleAndNotConfigured)
{
    CardsDisplaySettings cards(settingsPath(), nullptr);
    VisualDeckStorageSettings visualDeckStorage(settingsPath(), nullptr);

    const FeatureIntroHandlers handlers = deckBoxHandlers(cards, visualDeckStorage);
    ASSERT_TRUE(handlers.isConfigured);
    ASSERT_TRUE(handlers.isAlternativeActive);
    EXPECT_FALSE(handlers.isConfigured());
    EXPECT_FALSE(handlers.isAlternativeActive());
}

TEST_F(FeatureIntroActionsTest, BannerCountsAsConfiguredAndAlternative)
{
    CardsDisplaySettings cards(settingsPath(), nullptr);
    VisualDeckStorageSettings visualDeckStorage(settingsPath(), nullptr);
    visualDeckStorage.setVisualDeckStorageDeckPreviewStyle(PreviewStyle::DeckPreviewStyleBanner);

    const FeatureIntroHandlers handlers = deckBoxHandlers(cards, visualDeckStorage);
    ASSERT_TRUE(handlers.isConfigured);
    ASSERT_TRUE(handlers.isAlternativeActive);
    EXPECT_TRUE(handlers.isConfigured());
    EXPECT_TRUE(handlers.isAlternativeActive());
}

TEST_F(FeatureIntroActionsTest, DeckBoxAcceptOnShippedStyleWritesNothing)
{
    CardsDisplaySettings cards(settingsPath(), nullptr);
    VisualDeckStorageSettings visualDeckStorage(settingsPath(), nullptr);

    const FeatureIntroHandlers handlers = deckBoxHandlers(cards, visualDeckStorage);
    ASSERT_TRUE(handlers.applyAccept);
    const FeatureIntroAction undo = handlers.applyAccept();
    EXPECT_FALSE(undo);
    EXPECT_EQ(visualDeckStorage.getVisualDeckStorageDeckPreviewStyle(), PreviewStyle::DeckPreviewStyleBox);
}

TEST_F(FeatureIntroActionsTest, DeckBoxDeclineWritesBannerAndUndoRestoresBox)
{
    CardsDisplaySettings cards(settingsPath(), nullptr);
    VisualDeckStorageSettings visualDeckStorage(settingsPath(), nullptr);

    const FeatureIntroHandlers handlers = deckBoxHandlers(cards, visualDeckStorage);
    ASSERT_TRUE(handlers.applyDecline);
    const FeatureIntroAction undo = handlers.applyDecline();

    EXPECT_EQ(visualDeckStorage.getVisualDeckStorageDeckPreviewStyle(), PreviewStyle::DeckPreviewStyleBanner);

    ASSERT_TRUE(undo);
    undo();
    EXPECT_EQ(visualDeckStorage.getVisualDeckStorageDeckPreviewStyle(), PreviewStyle::DeckPreviewStyleBox);
}

TEST_F(FeatureIntroActionsTest, DeckBoxAcceptAfterDeclineWritesBoxAndUndoRestoresBanner)
{
    CardsDisplaySettings cards(settingsPath(), nullptr);
    VisualDeckStorageSettings visualDeckStorage(settingsPath(), nullptr);
    visualDeckStorage.setVisualDeckStorageDeckPreviewStyle(PreviewStyle::DeckPreviewStyleBanner);

    const FeatureIntroHandlers handlers = deckBoxHandlers(cards, visualDeckStorage);
    ASSERT_TRUE(handlers.applyAccept);
    const FeatureIntroAction undo = handlers.applyAccept();

    EXPECT_EQ(visualDeckStorage.getVisualDeckStorageDeckPreviewStyle(), PreviewStyle::DeckPreviewStyleBox);

    ASSERT_TRUE(undo);
    undo();
    EXPECT_EQ(visualDeckStorage.getVisualDeckStorageDeckPreviewStyle(), PreviewStyle::DeckPreviewStyleBanner);
}
} // namespace
