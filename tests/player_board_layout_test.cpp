/** @file player_board_layout_test.cpp
 *  @brief Tests for the pure player board geometry.
 *  @ingroup Tests
 *
 *  The expected values are derived by hand from CardDimensions (HEIGHT_F == 102,
 *  WIDTH_F == 72) and PlayerBoardLayout::counterAreaWidth == 55, so a change to
 *  either constant surfaces here as a layout regression rather than silently
 *  moving every player board widget.
 */

#include "player_board_layout.h"

#include <QList>
#include <QPointF>
#include <QRectF>
#include <QSizeF>
#include <gtest/gtest.h>

namespace
{
void expectPoint(const QPointF &actual, qreal x, qreal y)
{
    EXPECT_DOUBLE_EQ(actual.x(), x) << "actual point: (" << actual.x() << ", " << actual.y() << ")";
    EXPECT_DOUBLE_EQ(actual.y(), y) << "actual point: (" << actual.x() << ", " << actual.y() << ")";
}

void expectRect(const QRectF &actual, qreal x, qreal y, qreal width, qreal height)
{
    SCOPED_TRACE(::testing::Message() << "actual rect: " << actual.x() << ", " << actual.y() << ", " << actual.width()
                                      << ", " << actual.height());
    EXPECT_DOUBLE_EQ(actual.x(), x);
    EXPECT_DOUBLE_EQ(actual.y(), y);
    EXPECT_DOUBLE_EQ(actual.width(), width);
    EXPECT_DOUBLE_EQ(actual.height(), height);
}
} // namespace

TEST(PlayerBoardLayoutTest, AvatarPositionCentersInCounterColumn)
{
    expectPoint(PlayerBoardLayout::avatarPosition(40), 66, 66);
}

TEST(PlayerBoardLayoutTest, PilePositionsStackDeckHandCounterGraveyardAndExile)
{
    const PlayerBoardLayout::PilePositions positions = PlayerBoardLayout::pilePositions(50, 72, 20);

    expectPoint(positions.deckBase, 77.5, 50);
    expectPoint(positions.handCounter, 77.5, 137);
    expectPoint(positions.graveyard, 77.5, 157);
    expectPoint(positions.exile, 77.5, 234);
}

TEST(PlayerBoardLayoutTest, MirroredHorizontalHandWithKnownContentsPlacesHandFirst)
{
    const PlayerBoardLayout::ZonePositions positions =
        PlayerBoardLayout::zonePositions(true, true, true, 40, 108, 20, 80);

    EXPECT_TRUE(positions.handVisible);
    expectPoint(positions.hand, 172, 0);
    expectPoint(positions.stack, 172, 20);
    expectPoint(positions.table, 212, 20);
}

TEST(PlayerBoardLayoutTest, MirroredHorizontalHandWithUnknownContentsHidesHand)
{
    const PlayerBoardLayout::ZonePositions positions =
        PlayerBoardLayout::zonePositions(true, true, false, 40, 108, 20, 80);

    EXPECT_FALSE(positions.handVisible);
    expectPoint(positions.stack, 172, 0);
    expectPoint(positions.table, 212, 0);
}

TEST(PlayerBoardLayoutTest, UnmirroredHorizontalHandStacksTableThenHand)
{
    const PlayerBoardLayout::ZonePositions positions =
        PlayerBoardLayout::zonePositions(true, false, true, 40, 108, 20, 80);

    EXPECT_TRUE(positions.handVisible);
    expectPoint(positions.stack, 172, 0);
    expectPoint(positions.table, 212, 0);
    expectPoint(positions.hand, 172, 80);
}

TEST(PlayerBoardLayoutTest, VerticalHandPlacesHandStackAndTableInOneRow)
{
    const PlayerBoardLayout::ZonePositions positions =
        PlayerBoardLayout::zonePositions(false, false, true, 40, 108, 20, 80);

    EXPECT_TRUE(positions.handVisible);
    expectPoint(positions.hand, 172, 0);
    expectPoint(positions.stack, 280, 0);
    expectPoint(positions.table, 320, 0);
}

TEST(PlayerBoardLayoutTest, CounterColumnCentersEachCounterAndAccumulatesHeight)
{
    const QList<QPointF> positions = PlayerBoardLayout::counterColumnPositions({QSizeF(20, 10), QSizeF(30, 15)}, 80, 5);

    ASSERT_EQ(positions.size(), 2);
    expectPoint(positions.at(0), 17.5, 80);
    expectPoint(positions.at(1), 12.5, 95);
}

TEST(PlayerBoardLayoutTest, PlaymatAreaCoversStackAndTableOnOneRow)
{
    const QRectF area =
        PlayerBoardLayout::playmatArea(QPointF(212, 0), QSizeF(30, 80), QPointF(242, 0), QSizeF(300, 80));

    expectRect(area, 212, 0, 330, 80);
}

TEST(PlayerBoardLayoutTest, PlaymatAreaSpansDisjointZonesAndTheGapBetweenThem)
{
    // zonePositions never produces a vertical offset between stack and table,
    // but the combined rect is a general min/max and must not assume a row.
    const QRectF area = PlayerBoardLayout::playmatArea(QPointF(0, 50), QSizeF(10, 10), QPointF(20, 0), QSizeF(10, 10));

    expectRect(area, 0, 0, 30, 60);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
