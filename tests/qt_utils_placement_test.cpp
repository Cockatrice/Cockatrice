/** @file qt_utils_placement_test.cpp
 *  @brief Tests for QtUtils::placePopupBeside().
 *  @ingroup Tests
 */

#include <gtest/gtest.h>
#include <libcockatrice/utility/qt_utils.h>

TEST(PlacePopupBeside, PrefersRightSideWithTopEdgesAligned)
{
    const QRect anchor(100, 100, 80, 112);
    const QSize popup(300, 300);
    const QRect screen(0, 0, 1920, 1080);

    const auto placement = QtUtils::placePopupBeside(anchor, popup, screen, 16);
    EXPECT_TRUE(placement.onRight);
    EXPECT_EQ(placement.pos, QPoint(100 + 80 + 16, 100));
}

TEST(PlacePopupBeside, FlipsToLeftWhenRightOverflowsScreen)
{
    const QRect anchor(1700, 100, 80, 112);
    const QSize popup(300, 300);
    const QRect screen(0, 0, 1920, 1080);

    const auto placement = QtUtils::placePopupBeside(anchor, popup, screen, 16);
    EXPECT_FALSE(placement.onRight);
    EXPECT_EQ(placement.pos, QPoint(1700 - 16 - 300, 100));
}

TEST(PlacePopupBeside, FlipsAboveWhenBottomOverflowsScreen)
{
    const QRect anchor(100, 900, 80, 112);
    const QSize popup(300, 300);
    const QRect screen(0, 0, 1920, 1080);

    const auto placement = QtUtils::placePopupBeside(anchor, popup, screen, 16);
    EXPECT_TRUE(placement.onRight);
    EXPECT_EQ(placement.pos, QPoint(100 + 80 + 16, 900 - 16 - 300));
}

TEST(PlacePopupBeside, BelowAnchorAlignsUnderTheRowAndFlipsAboveItAtTheBottom)
{
    const QSize popup(240, 336);
    const QRect screen(0, 0, 1920, 1080);

    const auto below = QtUtils::placePopupBeside(QRect(100, 100, 80, 30), popup, screen, 20, 0,
                                                 QtUtils::PopupVerticalPlacement::BelowAnchor);
    EXPECT_TRUE(below.onRight);
    EXPECT_EQ(below.pos, QPoint(100 + 80 + 20, 100 + 30 + 20));

    const auto above = QtUtils::placePopupBeside(QRect(1700, 700, 80, 30), popup, screen, 20, 0,
                                                 QtUtils::PopupVerticalPlacement::BelowAnchor);
    EXPECT_FALSE(above.onRight);
    EXPECT_EQ(above.pos, QPoint(1700 - 20 - 240, 700 - 20 - 336));
}

TEST(PlacePopupBeside, ZeroSizeAnchorPlacesAgainstThePoint)
{
    // The cursor zoom passes its cursor as a zero-size anchor and gap as the
    // vertical offset, so the card starts down-right of the cursor.
    const QSize popup(400, 560);
    const QRect screen(0, 0, 1920, 1080);

    const auto fromTopLeft = QtUtils::placePopupBeside(QRect(QPoint(500, 500), QSize(0, 0)), popup, screen, 10, 10);
    EXPECT_TRUE(fromTopLeft.onRight);
    EXPECT_EQ(fromTopLeft.pos, QPoint(510, 510));

    const auto fromBottomRight =
        QtUtils::placePopupBeside(QRect(QPoint(1900, 1000), QSize(0, 0)), popup, screen, 10, 10);
    EXPECT_FALSE(fromBottomRight.onRight);
    EXPECT_EQ(fromBottomRight.pos, QPoint(1900 - 10 - 400, 1000 - 10 - 560));
}

TEST(PlacePopupBeside, ClampsInsideSmallScreenWhenNeitherSideFits)
{
    const QRect anchor(380, 500, 65, 98);
    const QSize popup(380, 376);
    const QRect screen(0, 0, 800, 600);

    const auto placement = QtUtils::placePopupBeside(anchor, popup, screen, 16);
    EXPECT_FALSE(placement.onRight);
    EXPECT_GE(placement.pos.x(), screen.left());
    EXPECT_LE(placement.pos.x() + popup.width(), screen.x() + screen.width());
    EXPECT_GE(placement.pos.y(), screen.top());
    EXPECT_LE(placement.pos.y() + popup.height(), screen.y() + screen.height());
}

TEST(PlacePopupBeside, ClampsTallPopupToScreenTopWhenAnchorNearBottom)
{
    // A tall zoomed card whose flipped position still starts above the screen is
    // clamped flush with the top rather than clipped.
    const QRect anchor(500, 540, 0, 0);
    const QSize popup(400, 558);
    const QRect screen(0, 0, 1920, 1080);

    const auto placement = QtUtils::placePopupBeside(anchor, popup, screen, 10, 10);
    EXPECT_EQ(placement.pos, QPoint(510, 0));
    EXPECT_GE(placement.pos.y(), screen.top());
    EXPECT_LE(placement.pos.y() + popup.height(), screen.y() + screen.height());
}
