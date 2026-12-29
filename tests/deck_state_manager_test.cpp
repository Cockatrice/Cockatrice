/** @file deck_state_manager_test.cpp
 *  @brief Tests for DeckStateManager operations.
 *  @ingroup Tests
 */

#include "libcockatrice/card/database/card_database.h"

#include <QCoreApplication>
#include <QDir>
#include <QStandardPaths>
#include <client/settings/cache_settings.h>
#include <deck_list_model.h>
#include <gtest/gtest.h>
#include <interface/widgets/deck_editor/deck_state_manager.h>
#include <libcockatrice/card/database/card_database_manager.h>
#include <libcockatrice/card/printing/exact_card.h>
#include <libcockatrice/deck_list/deck_list_history_manager.h>
#include <libcockatrice/deck_list/tree/inner_deck_list_node.h>

namespace
{

/**
 * @brief Assert that the DeckStateManager's deck list contains only the given zone,
 * and that that zone only contains the given number of cards, all with the given card name.
 *
 * @param manager the DeckStateManager
 * @param restrictToZones In which zones to look for the zone and cards. Empty means use the entire deck
 * @param zone The only zone that should exist in the deck
 * @param cardName The name of the only card that should exist in the deck
 * @param cardNumber The number of cards that should be in the deck
 */
static void containsExactly(const DeckStateManager &manager,
                            const QSet<QString> &restrictToZones,
                            QString zone,
                            QString cardName,
                            int cardNumber)
{
    QList<const InnerDecklistNode *> zones = manager.getDeckList().getZoneNodes(restrictToZones);
    ASSERT_EQ(zones.size(), 1);
    ASSERT_EQ(zones[0]->getName(), zone);
    ASSERT_EQ(zones[0]->size(), 1);
    const DecklistCardNode *card = dynamic_cast<const DecklistCardNode *>((*zones[0])[0]);
    ASSERT_NE(card, nullptr);
    ASSERT_EQ(card->getName(), cardName);
    ASSERT_EQ(card->getNumber(), cardNumber);
}

/** @brief Return CardInfo of a token with the given name. */
static CardInfoPtr makeToken(QString name)
{
    return CardInfo::newInstance(name, "", true, {}, {}, {}, {}, {});
}

/** @brief Return the card node with the given name in the given zone, or nullptr. */
static const DecklistCardNode *
cardNodeInZone(const DeckStateManager &manager, const QString &zone, const QString &cardName)
{
    for (const DecklistCardNode *card : manager.getDeckList().getCardNodes({zone})) {
        if (card->getName() == cardName) {
            return card;
        }
    }
    return nullptr;
}

// =====================================================================================================================
// addCard
// =====================================================================================================================

TEST(DeckStateManager, AddCards)
{
    DeckStateManager manager;
    manager.addCard(ExactCard(CardInfo::newInstance("Lightning Bolt")), DECK_ZONE_MAIN);
    containsExactly(manager, {}, DECK_ZONE_MAIN, "Lightning Bolt", 1);
    manager.addCard(ExactCard(CardInfo::newInstance("Lightning Bolt")), DECK_ZONE_MAIN);
    containsExactly(manager, {}, DECK_ZONE_MAIN, "Lightning Bolt", 2);
}

TEST(DeckStateManager, AddCardZones)
{
    DeckStateManager manager;
    manager.addCard(ExactCard(CardInfo::newInstance("Grizzly Bears")), DECK_ZONE_MAIN);
    manager.addCard(ExactCard(CardInfo::newInstance("Lightning Bolt")), DECK_ZONE_SIDE);
    manager.addCard(ExactCard(CardInfo::newInstance("Swords to Plowshares")), DECK_ZONE_MAYBEBOARD);

    // Check if the cards got put into the correct zones.
    ASSERT_EQ(manager.getDeckList().getZoneNodes().size(), 3);
    containsExactly(manager, {DECK_ZONE_MAIN}, DECK_ZONE_MAIN, "Grizzly Bears", 1);
    containsExactly(manager, {DECK_ZONE_SIDE}, DECK_ZONE_SIDE, "Lightning Bolt", 1);
    containsExactly(manager, {DECK_ZONE_MAYBEBOARD}, DECK_ZONE_MAYBEBOARD, "Swords to Plowshares", 1);
}

TEST(DeckStateManager, AddTokens)
{
    DeckStateManager manager;
    manager.addCard(ExactCard(makeToken("Beast")), DECK_ZONE_MAIN);
    manager.addCard(ExactCard(makeToken("Beast")), DECK_ZONE_SIDE);
    manager.addCard(ExactCard(makeToken("Beast")), DECK_ZONE_MAYBEBOARD);
    manager.addCard(ExactCard(makeToken("Beast")), DECK_ZONE_TOKENS);

    // A token should always be put into the tokens zone.
    containsExactly(manager, {}, DECK_ZONE_TOKENS, "Beast", 4);
}

// =====================================================================================================================
// decrementCard
// =====================================================================================================================

TEST(DeckStateManager, DecrementCards)
{
    DeckStateManager manager;
    manager.addCard(ExactCard(CardInfo::newInstance("Lightning Bolt")), DECK_ZONE_MAIN);
    manager.addCard(ExactCard(CardInfo::newInstance("Lightning Bolt")), DECK_ZONE_MAIN);
    containsExactly(manager, {}, DECK_ZONE_MAIN, "Lightning Bolt", 2);

    // Removing from the sideboard should do nothing, as there is nothing in the side board.
    manager.decrementCard(ExactCard(CardInfo::newInstance("Lightning Bolt")), DECK_ZONE_SIDE);
    containsExactly(manager, {}, DECK_ZONE_MAIN, "Lightning Bolt", 2);

    // Remove the first card.
    manager.decrementCard(ExactCard(CardInfo::newInstance("Lightning Bolt")), DECK_ZONE_MAIN);
    containsExactly(manager, {}, DECK_ZONE_MAIN, "Lightning Bolt", 1);

    // Removing the second card should also remove the zone.
    manager.decrementCard(ExactCard(CardInfo::newInstance("Lightning Bolt")), DECK_ZONE_MAIN);
    ASSERT_EQ(manager.getDeckList().getZoneNodes().size(), 0);
}

TEST(DeckStateManager, DecrementTokens)
{
    DeckStateManager manager;
    manager.addCard(ExactCard(makeToken("Beast")), DECK_ZONE_MAIN);
    manager.addCard(ExactCard(makeToken("Beast")), DECK_ZONE_SIDE);
    manager.addCard(ExactCard(makeToken("Beast")), DECK_ZONE_TOKENS);
    containsExactly(manager, {}, DECK_ZONE_TOKENS, "Beast", 3);

    manager.decrementCard(ExactCard(makeToken("Beast")), DECK_ZONE_TOKENS);
    containsExactly(manager, {}, DECK_ZONE_TOKENS, "Beast", 2);

    // Removing tokens from a given zone should remove them from the
    // token zone if the given zone does not contain the token.
    manager.decrementCard(ExactCard(makeToken("Beast")), DECK_ZONE_SIDE);
    containsExactly(manager, {}, DECK_ZONE_TOKENS, "Beast", 1);

    manager.decrementCard(ExactCard(makeToken("Beast")), DECK_ZONE_MAIN);
    ASSERT_EQ(manager.getDeckList().getZoneNodes().size(), 0);
}

TEST(DeckStateManager, DecrementTokenMainboard)
{
    DeckStateManager manager;

    // Add cards to the deck list directly so tokens are not
    // automatically added to the token zone.
    manager.getDeckListShared()->addCard("Beast", DECK_ZONE_MAIN);
    manager.getDeckListShared()->addCard("Beast", DECK_ZONE_TOKENS);
    ASSERT_EQ(manager.getDeckList().getZoneNodes().size(), 2);
    containsExactly(manager, {DECK_ZONE_MAIN}, DECK_ZONE_MAIN, "Beast", 1);
    containsExactly(manager, {DECK_ZONE_TOKENS}, DECK_ZONE_TOKENS, "Beast", 1);

    // decrementCard uses the model to find the card, so we need to rebuild it.
    manager.getModel()->rebuildTree();

    // Tokens should be removed from the main zone first.
    manager.decrementCard(ExactCard(makeToken("Beast")), DECK_ZONE_MAIN);
    ASSERT_EQ(manager.getDeckList().getZoneNodes({DECK_ZONE_MAIN}).size(), 0);
    containsExactly(manager, {DECK_ZONE_TOKENS}, DECK_ZONE_TOKENS, "Beast", 1);

    // If the main zone is empty they can be removed from the token zone.
    manager.decrementCard(ExactCard(makeToken("Beast")), DECK_ZONE_MAIN);
    ASSERT_EQ(manager.getDeckList().getZoneNodes().size(), 0);
}

// =====================================================================================================================
// moveCardToZone / moveCardsToZone
// =====================================================================================================================

TEST(DeckStateManager, MoveCardsToZone)
{
    DeckStateManager manager;
    manager.addCard(ExactCard(CardInfo::newInstance("Lightning Bolt")), DECK_ZONE_MAIN);
    manager.addCard(ExactCard(CardInfo::newInstance("Grizzly Bears")), DECK_ZONE_MAIN);
    manager.addCard(ExactCard(CardInfo::newInstance("Lightning Bolt")), DECK_ZONE_MAIN);

    // Look the cards up after the last insert: adding a row can re-sort its siblings.
    const QModelIndex bolt = manager.getModel()->findCard("Lightning Bolt", DECK_ZONE_MAIN);
    const QModelIndex bears = manager.getModel()->findCard("Grizzly Bears", DECK_ZONE_MAIN);
    ASSERT_TRUE(bolt.isValid());
    ASSERT_TRUE(bears.isValid());

    const int undoSteps = manager.getHistoryManager()->getUndoStack().size();
    ASSERT_TRUE(manager.moveCardsToZone({bolt, bears}, DECK_ZONE_SIDE));

    // The whole batch is one history step.
    EXPECT_EQ(manager.getHistoryManager()->getUndoStack().size(), undoSteps + 1);
    EXPECT_TRUE(manager.getDeckList().getCardNodes({DECK_ZONE_MAIN}).isEmpty());

    const auto *movedBolt = cardNodeInZone(manager, DECK_ZONE_SIDE, "Lightning Bolt");
    const auto *movedBears = cardNodeInZone(manager, DECK_ZONE_SIDE, "Grizzly Bears");
    ASSERT_NE(movedBolt, nullptr);
    ASSERT_NE(movedBears, nullptr);
    EXPECT_EQ(movedBolt->getNumber(), 2);
    EXPECT_EQ(movedBears->getNumber(), 1);

    // One undo restores every card in the batch.
    manager.undo();
    EXPECT_TRUE(manager.getDeckList().getCardNodes({DECK_ZONE_SIDE}).isEmpty());
    const auto *restoredBolt = cardNodeInZone(manager, DECK_ZONE_MAIN, "Lightning Bolt");
    const auto *restoredBears = cardNodeInZone(manager, DECK_ZONE_MAIN, "Grizzly Bears");
    ASSERT_NE(restoredBolt, nullptr);
    ASSERT_NE(restoredBears, nullptr);
    EXPECT_EQ(restoredBolt->getNumber(), 2);
    EXPECT_EQ(restoredBears->getNumber(), 1);
}

TEST(DeckStateManager, MoveCardsToZoneSkipsCardsAlreadyInTarget)
{
    DeckStateManager manager;
    manager.addCard(ExactCard(CardInfo::newInstance("Lightning Bolt")), DECK_ZONE_MAIN);
    manager.addCard(ExactCard(CardInfo::newInstance("Grizzly Bears")), DECK_ZONE_SIDE);

    const QModelIndex bolt = manager.getModel()->findCard("Lightning Bolt", DECK_ZONE_MAIN);
    const QModelIndex bears = manager.getModel()->findCard("Grizzly Bears", DECK_ZONE_SIDE);
    ASSERT_TRUE(bolt.isValid());
    ASSERT_TRUE(bears.isValid());

    // A card already in the target zone does not make the action available by itself...
    EXPECT_FALSE(manager.canMoveCardsToZone({bears}, DECK_ZONE_SIDE));
    // ...but it is ignored rather than blocking a mixed selection.
    EXPECT_TRUE(manager.canMoveCardsToZone({bolt, bears}, DECK_ZONE_SIDE));

    const int undoSteps = manager.getHistoryManager()->getUndoStack().size();
    ASSERT_TRUE(manager.moveCardsToZone({bolt, bears}, DECK_ZONE_SIDE));
    EXPECT_EQ(manager.getHistoryManager()->getUndoStack().size(), undoSteps + 1);

    EXPECT_TRUE(manager.getDeckList().getCardNodes({DECK_ZONE_MAIN}).isEmpty());
    const auto *movedBolt = cardNodeInZone(manager, DECK_ZONE_SIDE, "Lightning Bolt");
    const auto *untouchedBears = cardNodeInZone(manager, DECK_ZONE_SIDE, "Grizzly Bears");
    ASSERT_NE(movedBolt, nullptr);
    ASSERT_NE(untouchedBears, nullptr);
    EXPECT_EQ(movedBolt->getNumber(), 1);
    EXPECT_EQ(untouchedBears->getNumber(), 1);
}

TEST(DeckStateManager, MoveCardsToZoneSkipsTokensAndNonCardRows)
{
    DeckStateManager manager;
    manager.addCard(ExactCard(CardInfo::newInstance("Lightning Bolt")), DECK_ZONE_MAIN);
    manager.addCard(ExactCard(makeToken("Beast")), DECK_ZONE_TOKENS);

    const QModelIndex bolt = manager.getModel()->findCard("Lightning Bolt", DECK_ZONE_MAIN);
    const QModelIndex token = manager.getModel()->findCard("Beast", DECK_ZONE_TOKENS);
    // A board row is not a card and must be ignored.
    const QModelIndex boardRow = manager.getModel()->index(0, 0, {});
    ASSERT_TRUE(bolt.isValid());
    ASSERT_TRUE(token.isValid());
    ASSERT_TRUE(boardRow.isValid());

    EXPECT_FALSE(manager.canMoveCardsToZone({token}, DECK_ZONE_SIDE));
    EXPECT_TRUE(manager.canMoveCardsToZone({boardRow, bolt, token}, DECK_ZONE_SIDE));

    ASSERT_TRUE(manager.moveCardsToZone({boardRow, bolt, token}, DECK_ZONE_SIDE));

    EXPECT_TRUE(manager.getDeckList().getCardNodes({DECK_ZONE_MAIN}).isEmpty());
    const auto *movedBolt = cardNodeInZone(manager, DECK_ZONE_SIDE, "Lightning Bolt");
    const auto *stillToken = cardNodeInZone(manager, DECK_ZONE_TOKENS, "Beast");
    ASSERT_NE(movedBolt, nullptr);
    ASSERT_NE(stillToken, nullptr);
    EXPECT_EQ(movedBolt->getNumber(), 1);
    EXPECT_EQ(stillToken->getNumber(), 1);
}

TEST(DeckStateManager, MoveCardToZoneSingleCard)
{
    DeckStateManager manager;
    const QModelIndex bolt = manager.addCard(ExactCard(CardInfo::newInstance("Lightning Bolt")), DECK_ZONE_MAIN);
    ASSERT_TRUE(bolt.isValid());

    ASSERT_TRUE(manager.moveCardToZone(bolt, DECK_ZONE_SIDE));

    EXPECT_TRUE(manager.getDeckList().getCardNodes({DECK_ZONE_MAIN}).isEmpty());
    const auto *movedBolt = cardNodeInZone(manager, DECK_ZONE_SIDE, "Lightning Bolt");
    ASSERT_NE(movedBolt, nullptr);
    EXPECT_EQ(movedBolt->getNumber(), 1);
}
} // namespace

int main(int argc, char **argv)
{
    // Redirect SettingsCache reads/writes (app-data location) away from the real user profile.
    QStandardPaths::setTestModeEnabled(true);
    QCoreApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("CockatriceTest"));
    QCoreApplication::setApplicationName(
        QStringLiteral("deck-state-manager-test-%1").arg(QCoreApplication::applicationPid()));

    ::testing::InitGoogleTest(&argc, argv);

    // Add cards to the card database
    auto *db = CardDatabaseManager::getInstance();
    db->addCard(CardInfo::newInstance("Lightning Bolt"));
    db->addCard(CardInfo::newInstance("Grizzly Bears"));
    db->addCard(CardInfo::newInstance("Swords to Plowshares"));
    db->addCard(makeToken("Beast"));

    int result = RUN_ALL_TESTS();

    // Clean up the settings directory in ~/.qttest if the tests ran.
    if (!::testing::GTEST_FLAG(list_tests)) {
        QDir(SettingsCache::instance().getDataPath()).removeRecursively();
        QDir(SettingsCache::instance().getCachePath()).removeRecursively();
    }

    return result;
}
