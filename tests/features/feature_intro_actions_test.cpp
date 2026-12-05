#include "feature_intro_actions.h"

#include <QTemporaryDir>
#include <gtest/gtest.h>
#include <libcockatrice/settings/cards_display_settings.h>

namespace
{
using Trigger = CardsDisplaySettings::HoverPanelTrigger;

class FeatureIntroActionsTest : public ::testing::Test
{
protected:
    QTemporaryDir tempDir;

    [[nodiscard]] QString settingsPath() const
    {
        return tempDir.path() + "/";
    }
};

FeatureIntroHandlers hoverHandlers(CardsDisplaySettings &cards)
{
    return FeatureIntroHandlers::forId(QStringLiteral("cards-hover-panel"), cards);
}

TEST_F(FeatureIntroActionsTest, UnknownIdHasNoHandlers)
{
    CardsDisplaySettings cards(settingsPath(), nullptr);

    const FeatureIntroHandlers handlers = FeatureIntroHandlers::forId(QStringLiteral("no-such-feature"), cards);
    EXPECT_FALSE(handlers.isConfigured);
    EXPECT_FALSE(handlers.isAlternativeActive);
    EXPECT_FALSE(handlers.applyAccept);
    EXPECT_FALSE(handlers.applyDecline);
}

TEST_F(FeatureIntroActionsTest, ShippedDefaultsAreNotConfigured)
{
    CardsDisplaySettings cards(settingsPath(), nullptr);
    cards.setHoverZoomTrigger(Trigger::HoverPanelTriggerHover);
    cards.setHoverPanelTrigger(Trigger::HoverPanelTriggerHover);

    const FeatureIntroHandlers handlers = hoverHandlers(cards);
    ASSERT_TRUE(handlers.isConfigured);
    ASSERT_TRUE(handlers.isAlternativeActive);
    EXPECT_FALSE(handlers.isConfigured());
    EXPECT_FALSE(handlers.isAlternativeActive());
}

TEST_F(FeatureIntroActionsTest, OneNonDefaultTriggerCountsAsConfigured)
{
    CardsDisplaySettings cards(settingsPath(), nullptr);
    cards.setHoverZoomTrigger(Trigger::HoverPanelTriggerRightClick);
    cards.setHoverPanelTrigger(Trigger::HoverPanelTriggerHover);

    const FeatureIntroHandlers handlers = hoverHandlers(cards);
    ASSERT_TRUE(handlers.isConfigured);
    ASSERT_TRUE(handlers.isAlternativeActive);
    EXPECT_TRUE(handlers.isConfigured());
    EXPECT_FALSE(handlers.isAlternativeActive());
}

TEST_F(FeatureIntroActionsTest, BothTriggersOffIsTheClassicBehavior)
{
    CardsDisplaySettings cards(settingsPath(), nullptr);
    cards.setHoverZoomTrigger(Trigger::HoverPanelTriggerOff);
    cards.setHoverPanelTrigger(Trigger::HoverPanelTriggerOff);

    const FeatureIntroHandlers handlers = hoverHandlers(cards);
    ASSERT_TRUE(handlers.isConfigured);
    ASSERT_TRUE(handlers.isAlternativeActive);
    EXPECT_TRUE(handlers.isConfigured());
    EXPECT_TRUE(handlers.isAlternativeActive());
}

TEST_F(FeatureIntroActionsTest, AcceptOnShippedDefaultsWritesNothing)
{
    CardsDisplaySettings cards(settingsPath(), nullptr);
    cards.setHoverZoomTrigger(Trigger::HoverPanelTriggerHover);
    cards.setHoverPanelTrigger(Trigger::HoverPanelTriggerHover);

    const FeatureIntroHandlers handlers = hoverHandlers(cards);
    ASSERT_TRUE(handlers.applyAccept);
    const FeatureIntroAction undo = handlers.applyAccept();
    EXPECT_FALSE(undo);
}

TEST_F(FeatureIntroActionsTest, DeclineWritesOffAndUndoRestoresBothTriggers)
{
    CardsDisplaySettings cards(settingsPath(), nullptr);
    cards.setHoverZoomTrigger(Trigger::HoverPanelTriggerRightClick);
    cards.setHoverPanelTrigger(Trigger::HoverPanelTriggerWheel);

    const FeatureIntroHandlers handlers = hoverHandlers(cards);
    ASSERT_TRUE(handlers.applyDecline);
    const FeatureIntroAction undo = handlers.applyDecline();

    EXPECT_EQ(cards.getHoverZoomTrigger(), Trigger::HoverPanelTriggerOff);
    EXPECT_EQ(cards.getHoverPanelTrigger(), Trigger::HoverPanelTriggerOff);

    ASSERT_TRUE(undo);
    undo();
    EXPECT_EQ(cards.getHoverZoomTrigger(), Trigger::HoverPanelTriggerRightClick);
    EXPECT_EQ(cards.getHoverPanelTrigger(), Trigger::HoverPanelTriggerWheel);
}

TEST_F(FeatureIntroActionsTest, AcceptAfterDeclineRestoresHoverAndUndoRestoresOff)
{
    CardsDisplaySettings cards(settingsPath(), nullptr);
    cards.setHoverZoomTrigger(Trigger::HoverPanelTriggerOff);
    cards.setHoverPanelTrigger(Trigger::HoverPanelTriggerOff);

    const FeatureIntroHandlers handlers = hoverHandlers(cards);
    ASSERT_TRUE(handlers.applyAccept);
    const FeatureIntroAction undo = handlers.applyAccept();

    EXPECT_EQ(cards.getHoverZoomTrigger(), Trigger::HoverPanelTriggerHover);
    EXPECT_EQ(cards.getHoverPanelTrigger(), Trigger::HoverPanelTriggerHover);

    ASSERT_TRUE(undo);
    undo();
    EXPECT_EQ(cards.getHoverZoomTrigger(), Trigger::HoverPanelTriggerOff);
    EXPECT_EQ(cards.getHoverPanelTrigger(), Trigger::HoverPanelTriggerOff);
}
} // namespace
