#include "client/settings/shortcuts_settings.h"
#include "feature_intro_service.h"

#include <QTemporaryDir>
#include <gtest/gtest.h>
#include <libcockatrice/settings/cards_display_settings.h>
#include <libcockatrice/settings/visual_deck_storage_settings.h>
#include <memory>

namespace
{
using Trigger = CardsDisplaySettings::HoverPanelTrigger;
using PreviewStyle = VisualDeckStorageSettings::DeckPreviewStyle;

const QString HOVER_ID = QStringLiteral("cards-hover-panel");
const QString DECK_BOX_ID = QStringLiteral("visual-deck-storage-deck-box");
const QString FEEDBACK_ID = QStringLiteral("send-feedback");
const QString GAME_SHORTCUTS_ID = QStringLiteral("game-shortcuts");

bool containsId(const QList<FeatureIntro> &entries, const QString &id)
{
    for (const FeatureIntro &entry : entries) {
        if (entry.id == id) {
            return true;
        }
    }
    return false;
}

class FeatureIntroServiceTest : public ::testing::Test
{
protected:
    QTemporaryDir tempDir;
    std::unique_ptr<FeatureIntroSettings> settings;
    std::unique_ptr<CardsDisplaySettings> cards;
    std::unique_ptr<VisualDeckStorageSettings> visualDeckStorage;
    std::unique_ptr<ShortcutsSettings> shortcuts;

    void SetUp() override
    {
        const QString path = tempDir.path() + "/";
        settings = std::make_unique<FeatureIntroSettings>(path, nullptr);
        cards = std::make_unique<CardsDisplaySettings>(path, nullptr);
        visualDeckStorage = std::make_unique<VisualDeckStorageSettings>(path, nullptr);
        shortcuts = std::make_unique<ShortcutsSettings>(path, nullptr);
    }
};

TEST_F(FeatureIntroServiceTest, CleanInstallBaselinesTheEntry)
{
    FeatureIntroService service(*settings, *cards, *visualDeckStorage, *shortcuts);
    service.seed(QString(), QStringLiteral("3.2.0"));

    const auto state = settings->getState(HOVER_ID);
    ASSERT_TRUE(state);
    EXPECT_EQ(state->decision, FeatureIntroDecision::Baseline);
    EXPECT_FALSE(FeatureIntroService::isNew(*settings, HOVER_ID));
    EXPECT_TRUE(service.pendingFor(QStringLiteral("game")).isEmpty());
}

TEST_F(FeatureIntroServiceTest, UpgradeQueuesTheEntryOnce)
{
    FeatureIntroService service(*settings, *cards, *visualDeckStorage, *shortcuts);
    service.seed(QStringLiteral("3.1.2"), QStringLiteral("3.2.0"));

    const auto first = settings->getState(HOVER_ID);
    ASSERT_TRUE(first);
    EXPECT_EQ(first->decision, FeatureIntroDecision::Pending);
    EXPECT_EQ(first->revision, 1);
    EXPECT_TRUE(FeatureIntroService::isNew(*settings, HOVER_ID));

    // A second seed finds the stored revision and leaves it alone.
    service.seed(QStringLiteral("3.1.2"), QStringLiteral("3.2.0"));
    const auto second = settings->getState(HOVER_ID);
    ASSERT_TRUE(second);
    EXPECT_EQ(second->decision, FeatureIntroDecision::Pending);
    EXPECT_EQ(second->revision, first->revision);
}

TEST_F(FeatureIntroServiceTest, PendingEntryAppliesOnlyOnItsSurface)
{
    FeatureIntroService service(*settings, *cards, *visualDeckStorage, *shortcuts);
    service.seed(QStringLiteral("3.1.2"), QStringLiteral("3.2.0"));

    const QList<FeatureIntro> game = service.pendingFor(QStringLiteral("game"));
    EXPECT_TRUE(containsId(game, HOVER_ID));
    EXPECT_TRUE(containsId(game, FEEDBACK_ID));
    EXPECT_TRUE(containsId(game, GAME_SHORTCUTS_ID));
    EXPECT_FALSE(containsId(game, DECK_BOX_ID));

    const QList<FeatureIntro> server = service.pendingFor(QStringLiteral("server"));
    EXPECT_FALSE(containsId(server, HOVER_ID));
    EXPECT_TRUE(containsId(server, FEEDBACK_ID));
    EXPECT_FALSE(containsId(server, GAME_SHORTCUTS_ID));

    const QList<FeatureIntro> deckEditor = service.pendingFor(QStringLiteral("deck-editor"));
    EXPECT_FALSE(containsId(deckEditor, HOVER_ID));
    EXPECT_TRUE(containsId(deckEditor, FEEDBACK_ID));
    EXPECT_FALSE(containsId(deckEditor, GAME_SHORTCUTS_ID));
}

TEST_F(FeatureIntroServiceTest, GlobalSwitchOffHidesTheEntryButKeepsItPending)
{
    FeatureIntroService service(*settings, *cards, *visualDeckStorage, *shortcuts);
    service.seed(QStringLiteral("3.1.2"), QStringLiteral("3.2.0"));
    EXPECT_TRUE(FeatureIntroService::isNew(*settings, HOVER_ID));
    settings->setGlobalEnabled(false);

    EXPECT_TRUE(service.pendingFor(QStringLiteral("game")).isEmpty());
    const auto state = settings->getState(HOVER_ID);
    ASSERT_TRUE(state);
    EXPECT_EQ(state->decision, FeatureIntroDecision::Pending);
    // The switch also clears the passive surfaces: badges and "New" chips.
    EXPECT_FALSE(FeatureIntroService::isNew(*settings, HOVER_ID));
    EXPECT_FALSE(service.isNew(HOVER_ID));
}

TEST_F(FeatureIntroServiceTest, EntryConfiguredSinceQueueingIsSkipped)
{
    FeatureIntroService service(*settings, *cards, *visualDeckStorage, *shortcuts);
    service.seed(QStringLiteral("3.1.2"), QStringLiteral("3.2.0"));
    cards->setHoverFirstTrigger(Trigger::HoverPanelTriggerWheel);

    const QList<FeatureIntro> game = service.pendingFor(QStringLiteral("game"));
    EXPECT_FALSE(containsId(game, HOVER_ID));
    EXPECT_TRUE(containsId(game, FEEDBACK_ID));
    const auto state = settings->getState(HOVER_ID);
    ASSERT_TRUE(state);
    EXPECT_EQ(state->decision, FeatureIntroDecision::Skipped);
}

TEST_F(FeatureIntroServiceTest, MarkShownClearsTheUnseenTone)
{
    FeatureIntroService service(*settings, *cards, *visualDeckStorage, *shortcuts);
    service.seed(QStringLiteral("3.1.2"), QStringLiteral("3.2.0"));

    EXPECT_TRUE(service.isUnseen(HOVER_ID));
    service.markShown(HOVER_ID);
    EXPECT_FALSE(service.isUnseen(HOVER_ID));

    const auto state = settings->getState(HOVER_ID);
    ASSERT_TRUE(state);
    EXPECT_EQ(state->shownRevision, 1);
}

TEST_F(FeatureIntroServiceTest, DeclineWritesClassicAndUndoRestoresBothTriggers)
{
    FeatureIntroService service(*settings, *cards, *visualDeckStorage, *shortcuts);
    service.seed(QStringLiteral("3.1.2"), QStringLiteral("3.2.0"));
    cards->setHoverFirstTrigger(Trigger::HoverPanelTriggerHover);
    cards->setHoverSecondTrigger(Trigger::HoverPanelTriggerRightClick);

    const FeatureIntroAction undo = service.decide(HOVER_ID, FeatureIntroDecision::Declined);
    ASSERT_TRUE(undo);
    EXPECT_EQ(cards->getHoverFirstTrigger(), Trigger::HoverPanelTriggerOff);
    EXPECT_EQ(cards->getHoverSecondTrigger(), Trigger::HoverPanelTriggerOff);
    EXPECT_EQ(service.decisionFor(HOVER_ID), FeatureIntroDecision::Declined);

    undo();
    EXPECT_EQ(cards->getHoverFirstTrigger(), Trigger::HoverPanelTriggerHover);
    EXPECT_EQ(cards->getHoverSecondTrigger(), Trigger::HoverPanelTriggerRightClick);
}

TEST_F(FeatureIntroServiceTest, AcceptAfterDeclineRestoresTheDeclinedValues)
{
    FeatureIntroService service(*settings, *cards, *visualDeckStorage, *shortcuts);
    service.seed(QStringLiteral("3.1.2"), QStringLiteral("3.2.0"));
    cards->setHoverFirstTrigger(Trigger::HoverPanelTriggerRightClick);
    cards->setHoverSecondTrigger(Trigger::HoverPanelTriggerOff);

    service.decide(HOVER_ID, FeatureIntroDecision::Declined);
    const FeatureIntroAction redoDecline = service.decide(HOVER_ID, FeatureIntroDecision::Accepted);

    // Accept restores what the decline replaced, not just the shipped default.
    EXPECT_EQ(cards->getHoverFirstTrigger(), Trigger::HoverPanelTriggerRightClick);
    EXPECT_EQ(cards->getHoverSecondTrigger(), Trigger::HoverPanelTriggerOff);
    EXPECT_EQ(service.decisionFor(HOVER_ID), FeatureIntroDecision::Accepted);

    ASSERT_TRUE(redoDecline);
    redoDecline();
    EXPECT_EQ(cards->getHoverFirstTrigger(), Trigger::HoverPanelTriggerOff);
    EXPECT_EQ(cards->getHoverSecondTrigger(), Trigger::HoverPanelTriggerOff);
}

TEST_F(FeatureIntroServiceTest, DeckBoxEntryAppliesOnlyOnTheDeckStorageSurface)
{
    FeatureIntroService service(*settings, *cards, *visualDeckStorage, *shortcuts);
    service.seed(QStringLiteral("3.1.2"), QStringLiteral("3.2.0"));

    const QList<FeatureIntro> deckStorage = service.pendingFor(QStringLiteral("deck-storage"));
    EXPECT_TRUE(containsId(deckStorage, DECK_BOX_ID));
    EXPECT_TRUE(containsId(deckStorage, FEEDBACK_ID));
    EXPECT_FALSE(containsId(deckStorage, HOVER_ID));

    const QList<FeatureIntro> server = service.pendingFor(QStringLiteral("server"));
    EXPECT_FALSE(containsId(server, DECK_BOX_ID));
    EXPECT_TRUE(containsId(server, FEEDBACK_ID));
}

TEST_F(FeatureIntroServiceTest, DeckBoxEntryConfiguredSinceQueueingIsSkipped)
{
    FeatureIntroService service(*settings, *cards, *visualDeckStorage, *shortcuts);
    service.seed(QStringLiteral("3.1.2"), QStringLiteral("3.2.0"));
    visualDeckStorage->setVisualDeckStorageDeckPreviewStyle(PreviewStyle::DeckPreviewStyleBanner);

    const QList<FeatureIntro> deckStorage = service.pendingFor(QStringLiteral("deck-storage"));
    EXPECT_FALSE(containsId(deckStorage, DECK_BOX_ID));
    EXPECT_TRUE(containsId(deckStorage, FEEDBACK_ID));
    const auto state = settings->getState(DECK_BOX_ID);
    ASSERT_TRUE(state);
    EXPECT_EQ(state->decision, FeatureIntroDecision::Skipped);
}

TEST_F(FeatureIntroServiceTest, DeckBoxDeclineWritesBannerAndUndoRestoresBox)
{
    FeatureIntroService service(*settings, *cards, *visualDeckStorage, *shortcuts);
    service.seed(QStringLiteral("3.1.2"), QStringLiteral("3.2.0"));

    const FeatureIntroAction undo = service.decide(DECK_BOX_ID, FeatureIntroDecision::Declined);
    ASSERT_TRUE(undo);
    EXPECT_EQ(visualDeckStorage->getVisualDeckStorageDeckPreviewStyle(), PreviewStyle::DeckPreviewStyleBanner);
    EXPECT_EQ(service.decisionFor(DECK_BOX_ID), FeatureIntroDecision::Declined);

    undo();
    EXPECT_EQ(visualDeckStorage->getVisualDeckStorageDeckPreviewStyle(), PreviewStyle::DeckPreviewStyleBox);
}

TEST_F(FeatureIntroServiceTest, UnknownIdHasNoDecision)
{
    FeatureIntroService service(*settings, *cards, *visualDeckStorage, *shortcuts);

    EXPECT_FALSE(service.decide(QStringLiteral("no-such-feature"), FeatureIntroDecision::Accepted));
    EXPECT_FALSE(settings->getState(QStringLiteral("no-such-feature")));
}

TEST_F(FeatureIntroServiceTest, GameShortcutsIntroSwitchesToClassicAndKeepsCustomEntries)
{
    FeatureIntroService service(*settings, *cards, *visualDeckStorage, *shortcuts);
    service.seed(QStringLiteral("3.1.2"), QStringLiteral("3.2.0"));
    shortcuts->setShortcuts(QStringLiteral("Player/aDrawCard"), QStringLiteral("Q"));

    const FeatureIntroAction undo = service.decide(GAME_SHORTCUTS_ID, FeatureIntroDecision::Declined);

    EXPECT_EQ(shortcuts->getShortcutString(QStringLiteral("Player/aDrawCard")), QStringLiteral("Q"));
    EXPECT_EQ(shortcuts->getShortcutString(QStringLiteral("Player/aUndoDraw")), QStringLiteral("Ctrl+Shift+D"));
    EXPECT_EQ(service.decisionFor(GAME_SHORTCUTS_ID), FeatureIntroDecision::Declined);

    ASSERT_TRUE(undo);
    undo();
    EXPECT_EQ(shortcuts->getGameShortcutProfile(), ShortcutsSettings::GameShortcutProfile::Modern);
    EXPECT_EQ(shortcuts->getShortcutString(QStringLiteral("Player/aDrawCard")), QStringLiteral("Q"));
}

TEST_F(FeatureIntroServiceTest, GameShortcutClassicProfileConfiguredSinceQueueingIsSkipped)
{
    FeatureIntroService service(*settings, *cards, *visualDeckStorage, *shortcuts);
    service.seed(QStringLiteral("3.1.2"), QStringLiteral("3.2.0"));
    shortcuts->setGameShortcutProfile(ShortcutsSettings::GameShortcutProfile::Classic);

    const QList<FeatureIntro> game = service.pendingFor(QStringLiteral("game"));
    EXPECT_FALSE(containsId(game, GAME_SHORTCUTS_ID));
    const auto state = settings->getState(GAME_SHORTCUTS_ID);
    ASSERT_TRUE(state);
    EXPECT_EQ(state->decision, FeatureIntroDecision::Skipped);
}
} // namespace
