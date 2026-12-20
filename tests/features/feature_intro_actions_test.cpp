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
    cards.setHoverZoomTrigger(Trigger::HoverPanelTriggerRightClick);
    cards.setHoverPanelTrigger(Trigger::HoverPanelTriggerRightClick);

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
    cards.setHoverZoomTrigger(Trigger::HoverPanelTriggerWheel);
    cards.setHoverPanelTrigger(Trigger::HoverPanelTriggerRightClick);

    const FeatureIntroHandlers handlers = hoverHandlers(cards, visualDeckStorage);
    ASSERT_TRUE(handlers.isConfigured);
    ASSERT_TRUE(handlers.isAlternativeActive);
    EXPECT_TRUE(handlers.isConfigured());
    EXPECT_FALSE(handlers.isAlternativeActive());
}

TEST_F(FeatureIntroActionsTest, BothTriggersOffIsTheClassicBehavior)
{
    CardsDisplaySettings cards(settingsPath(), nullptr);
    VisualDeckStorageSettings visualDeckStorage(settingsPath(), nullptr);
    cards.setHoverZoomTrigger(Trigger::HoverPanelTriggerOff);
    cards.setHoverPanelTrigger(Trigger::HoverPanelTriggerOff);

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
    cards.setHoverZoomTrigger(Trigger::HoverPanelTriggerRightClick);
    cards.setHoverPanelTrigger(Trigger::HoverPanelTriggerRightClick);

    const FeatureIntroHandlers handlers = hoverHandlers(cards, visualDeckStorage);
    ASSERT_TRUE(handlers.applyAccept);
    const FeatureIntroAction undo = handlers.applyAccept();
    EXPECT_FALSE(undo);
}

TEST_F(FeatureIntroActionsTest, DeclineWritesOffAndUndoRestoresBothTriggers)
{
    CardsDisplaySettings cards(settingsPath(), nullptr);
    VisualDeckStorageSettings visualDeckStorage(settingsPath(), nullptr);
    cards.setHoverZoomTrigger(Trigger::HoverPanelTriggerRightClick);
    cards.setHoverPanelTrigger(Trigger::HoverPanelTriggerWheel);

    const FeatureIntroHandlers handlers = hoverHandlers(cards, visualDeckStorage);
    ASSERT_TRUE(handlers.applyDecline);
    const FeatureIntroAction undo = handlers.applyDecline();

    EXPECT_EQ(cards.getHoverZoomTrigger(), Trigger::HoverPanelTriggerOff);
    EXPECT_EQ(cards.getHoverPanelTrigger(), Trigger::HoverPanelTriggerOff);

    ASSERT_TRUE(undo);
    undo();
    EXPECT_EQ(cards.getHoverZoomTrigger(), Trigger::HoverPanelTriggerRightClick);
    EXPECT_EQ(cards.getHoverPanelTrigger(), Trigger::HoverPanelTriggerWheel);
}

TEST_F(FeatureIntroActionsTest, AcceptAfterDeclineRestoresRightClickAndUndoRestoresOff)
{
    CardsDisplaySettings cards(settingsPath(), nullptr);
    VisualDeckStorageSettings visualDeckStorage(settingsPath(), nullptr);
    cards.setHoverZoomTrigger(Trigger::HoverPanelTriggerOff);
    cards.setHoverPanelTrigger(Trigger::HoverPanelTriggerOff);

    const FeatureIntroHandlers handlers = hoverHandlers(cards, visualDeckStorage);
    ASSERT_TRUE(handlers.applyAccept);
    const FeatureIntroAction undo = handlers.applyAccept();

    EXPECT_EQ(cards.getHoverZoomTrigger(), Trigger::HoverPanelTriggerRightClick);
    EXPECT_EQ(cards.getHoverPanelTrigger(), Trigger::HoverPanelTriggerRightClick);

    ASSERT_TRUE(undo);
    undo();
    EXPECT_EQ(cards.getHoverZoomTrigger(), Trigger::HoverPanelTriggerOff);
    EXPECT_EQ(cards.getHoverPanelTrigger(), Trigger::HoverPanelTriggerOff);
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
