#include "game_test_fixture.h"

#include "gtest/gtest.h"
#include <QSignalSpy>
#include <QString>
#include <libcockatrice/game/board/card_state.h>
#include <libcockatrice/utility/card_ref.h>

TEST(PlayerLogicTest, ClearCardsToDeleteSkipsCardsDestroyedWhileDialogWasOpen)
{
    GameHarness harness;
    PlayerLogic *player = harness.player();
    ASSERT_NE(player, nullptr);

    auto *destroyed = new CardState(nullptr, nullptr, CardRef{QStringLiteral("Cat"), QString()}, 1);
    CardState alive(nullptr, nullptr, CardRef{QStringLiteral("Dog"), QString()}, 2);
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
