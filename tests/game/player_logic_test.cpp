#include "game_test_fixture.h"

#include "gtest/gtest.h"
#include <QObject>
#include <QSignalSpy>
#include <QString>
#include <libcockatrice/game/board/card_state.h>
#include <libcockatrice/game/zones/view_zone_logic.h>
#include <libcockatrice/protocol/pb/serverinfo_card.pb.h>
#include <libcockatrice/protocol/pb/serverinfo_player.pb.h>
#include <libcockatrice/protocol/pb/serverinfo_zone.pb.h>
#include <libcockatrice/utility/card_ref.h>
#include <libcockatrice/utility/zone_names.h>

namespace
{

/** Stands in for the graphics side, which builds the cards that a zone or a view asks for. */
void createRequestedCards(CardZoneLogic *zone, QObject *cardOwner)
{
    QObject::connect(zone, &CardZoneLogic::createCardRequested, cardOwner,
                     [zone, cardOwner](const ServerInfo_Card &info, bool reorganize) {
                         const CardRef cardRef{.name = QString::fromStdString(info.name()),
                                               .providerId = QString::fromStdString(info.provider_id())};
                         auto *card = new CardState(cardOwner, nullptr, cardRef, info.id());
                         zone->addCard(card, reorganize, info.x(), info.y());
                     });
}

void addCardInfo(ServerInfo_Zone *zone, int cardId, const char *cardName)
{
    ServerInfo_Card *card = zone->add_card_list();
    card->set_id(cardId);
    card->set_name(cardName);
}

/** The state of a running game: two cards in the graveyard and a library that is only sent as a card count. */
ServerInfo_Player playerState()
{
    ServerInfo_Player state;

    ServerInfo_Zone *grave = state.add_zone_list();
    grave->set_name(ZoneNames::GRAVE);
    grave->set_type(ServerInfo_Zone::PublicZone);
    grave->set_card_count(2);
    addCardInfo(grave, 7, "Cat");
    addCardInfo(grave, 8, "Dog");

    ServerInfo_Zone *deck = state.add_zone_list();
    deck->set_name(ZoneNames::DECK);
    deck->set_type(ServerInfo_Zone::HiddenZone);
    deck->set_card_count(5);

    return state;
}

} // namespace

TEST(PlayerLogicTest, ClearCardsToDeleteSkipsCardsDestroyedWhileDialogWasOpen)
{
    GameHarness harness;
    PlayerLogic *player = harness.player();
    ASSERT_NE(player, nullptr);

    auto *destroyed =
        new CardState(nullptr, nullptr, CardRef{.name = QStringLiteral("Cat"), .providerId = QString()}, 1);
    CardState alive(nullptr, nullptr, CardRef{.name = QStringLiteral("Dog"), .providerId = QString()}, 2);
    QSignalSpy aliveSpy(&alive, &CardState::viewDeleteRequested);

    player->setDialogSemaphore(true);
    player->deleteCard(destroyed);
    player->deleteCard(&alive);
    EXPECT_EQ(aliveSpy.count(), 0);

    // The graphics side tears the card down while the dialog's nested event loop runs.
    delete destroyed;

    player->setDialogSemaphore(false);
    EXPECT_TRUE(player->clearCardsToDelete());
    EXPECT_EQ(aliveSpy.count(), 1);
    EXPECT_FALSE(player->clearCardsToDelete());
}

// The server sends the whole game state again when a player unconcedes.
TEST(PlayerLogicTest, NewGameStateReplacesTheCardsInZoneViews)
{
    GameHarness harness;
    CardZoneLogic *grave = harness.zone(ZoneNames::GRAVE);
    ZoneViewZoneLogic view(harness.player(), grave, -1, false, false, false);
    grave->getViews().append(&view);

    QObject cardOwner;
    createRequestedCards(grave, &cardOwner);
    createRequestedCards(&view, &cardOwner);

    ServerInfo_Player state = playerState();
    for (int i = 0; i < 2; ++i) {
        harness.player()->processPlayerInfo(state);

        ASSERT_EQ(grave->getCards().size(), 2);
        ASSERT_EQ(view.getCards().size(), 2);
        EXPECT_EQ(view.getCards().at(0)->getId(), 7);
        EXPECT_EQ(view.getCards().at(0)->getCardRef().name, QStringLiteral("Cat"));
        EXPECT_EQ(view.getCards().at(1)->getId(), 8);
        EXPECT_EQ(view.getCards().at(1)->getCardRef().name, QStringLiteral("Dog"));
    }

    state.mutable_zone_list(0)->clear_card_list();
    state.mutable_zone_list(0)->set_card_count(0);
    harness.player()->processPlayerInfo(state);

    EXPECT_TRUE(grave->getCards().isEmpty());
    EXPECT_TRUE(view.getCards().isEmpty());
}

TEST(PlayerLogicTest, NewGameStateKeepsTheCardsInLibraryViews)
{
    GameHarness harness;
    CardZoneLogic *deck = harness.zone(ZoneNames::DECK);
    ZoneViewZoneLogic view(harness.player(), deck, 2, false, false, false);
    deck->getViews().append(&view);

    QObject cardOwner;
    createRequestedCards(deck, &cardOwner);
    createRequestedCards(&view, &cardOwner);
    harness.player()->processPlayerInfo(playerState());

    // The cards in a library view come from a zone dump, not from the game state.
    CardState top(nullptr, &view, CardRef{.name = QStringLiteral("Cat"), .providerId = QString()}, 0);
    CardState second(nullptr, &view, CardRef{.name = QStringLiteral("Dog"), .providerId = QString()}, 1);
    ASSERT_TRUE(view.getCards().isEmpty());
    view.rawInsertCard(&top, 0);
    view.rawInsertCard(&second, 1);

    harness.player()->processPlayerInfo(playerState());

    EXPECT_EQ(deck->getCards().size(), 5);
    ASSERT_EQ(view.getCards().size(), 2);
    EXPECT_EQ(view.getCards().at(0), &top);
    EXPECT_EQ(view.getCards().at(1), &second);

    // The view still follows the library afterwards.
    ASSERT_NE(deck->takeCard(0, -1), nullptr);
    ASSERT_EQ(view.getCards().size(), 1);
    EXPECT_EQ(view.getCards().first(), &second);
    EXPECT_EQ(second.getId(), 0);
}

TEST(PlayerLogicTest, ConcedingEmptiesZoneViews)
{
    GameHarness harness;
    CardZoneLogic *grave = harness.zone(ZoneNames::GRAVE);
    CardZoneLogic *deck = harness.zone(ZoneNames::DECK);
    ZoneViewZoneLogic graveView(harness.player(), grave, -1, false, false, false);
    ZoneViewZoneLogic bottomView(harness.player(), deck, 1, false, false, true);
    grave->getViews().append(&graveView);
    deck->getViews().append(&bottomView);

    QObject cardOwner;
    for (CardZoneLogic *zone :
         {grave, deck, static_cast<CardZoneLogic *>(&graveView), static_cast<CardZoneLogic *>(&bottomView)}) {
        createRequestedCards(zone, &cardOwner);
    }
    harness.player()->processPlayerInfo(playerState());
    CardState bottom(nullptr, &bottomView, CardRef{.name = QStringLiteral("Cat"), .providerId = QString()}, 4);
    bottomView.rawInsertCard(&bottom, 0);

    QSignalSpy layoutSpy(&bottomView, &CardZoneLogic::reorganizeCards);
    harness.player()->setConceded(true);

    EXPECT_TRUE(graveView.getCards().isEmpty());
    EXPECT_TRUE(bottomView.getCards().isEmpty());
    // The view has to be laid out again, or it keeps the label on its last card.
    EXPECT_EQ(layoutSpy.count(), 1);

    // Unconceding sends a new game state with a new library, which the old view knows nothing about.
    harness.player()->processPlayerInfo(playerState());
    EXPECT_EQ(graveView.getCards().size(), 2);
    EXPECT_TRUE(bottomView.getCards().isEmpty());

    // Drawing a card must cope with the empty view.
    EXPECT_NE(deck->takeCard(0, -1), nullptr);
    EXPECT_EQ(deck->getCards().size(), 4);
}
