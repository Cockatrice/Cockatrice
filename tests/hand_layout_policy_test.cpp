/** @file hand_layout_policy_test.cpp
 *  @brief Tests for the pure hand placement (horizontal row and fan).
 *  @ingroup Tests
 *
 *  The horizontal expectations mirror the historical HandZone math; the fan
 *  expectations are derived by hand from the step/angle formula in the header.
 */

#include "hand_layout_policy.h"

#include <QList>
#include <QPointF>
#include <gtest/gtest.h>

namespace
{
constexpr qreal tolerance = 1e-9;

void expectPoint(const QPointF &actual, qreal x, qreal y)
{
    EXPECT_NEAR(actual.x(), x, tolerance) << "actual point: (" << actual.x() << ", " << actual.y() << ")";
    EXPECT_NEAR(actual.y(), y, tolerance) << "actual point: (" << actual.x() << ", " << actual.y() << ")";
}

HandLayoutPolicy::FanParams fanParams(qreal areaWidth, int cardCount)
{
    return {.areaWidth = areaWidth,
            .areaHeight = 200,
            .cardWidth = 80,
            .cardHeight = 120,
            .cardCount = cardCount,
            .overlap = 0.25,
            .maxAngle = 30,
            .bottomPadding = 5};
}
} // namespace

TEST(HandLayoutPolicyTest, HorizontalCentresWhenCardsFit)
{
    const auto positions = HandLayoutPolicy::horizontalPositions({.areaWidth = 500, .cardWidth = 80, .cardCount = 3});

    ASSERT_EQ(positions.size(), 3);
    expectPoint(positions.at(0), 130, 5);
    expectPoint(positions.at(1), 210, 5);
    expectPoint(positions.at(2), 290, 5);
}

TEST(HandLayoutPolicyTest, HorizontalLeftJustifiedUsesWideLeftPadding)
{
    const auto positions = HandLayoutPolicy::horizontalPositions(
        {.areaWidth = 500, .cardWidth = 80, .cardCount = 3, .leftJustified = true});

    ASSERT_EQ(positions.size(), 3);
    expectPoint(positions.at(0), 112, 5);
    expectPoint(positions.at(1), 192, 5);
    expectPoint(positions.at(2), 272, 5);
}

TEST(HandLayoutPolicyTest, HorizontalOverlapsWhenTheRowIsTooWide)
{
    const auto positions = HandLayoutPolicy::horizontalPositions({.areaWidth = 500, .cardWidth = 80, .cardCount = 10});

    ASSERT_EQ(positions.size(), 10);
    const qreal step = 410.0 / 9.0;
    expectPoint(positions.at(0), 5, 5);
    EXPECT_NEAR(positions.at(1).x(), 5 + step, tolerance);
    expectPoint(positions.at(9), 415, 5);
}

TEST(HandLayoutPolicyTest, FanSpreadsSymmetricallyAboutTheCentre)
{
    const auto placements = HandLayoutPolicy::fanPlacements(fanParams(500, 5));

    ASSERT_EQ(placements.size(), 5);
    const qreal expectedX[] = {90, 150, 210, 270, 330};
    const qreal expectedRotation[] = {-15, -7.5, 0, 7.5, 15};
    for (int i = 0; i < 5; ++i) {
        expectPoint(placements.at(i).pos, expectedX[i], 75);
        EXPECT_NEAR(placements.at(i).rotation, expectedRotation[i], tolerance);
    }
}

TEST(HandLayoutPolicyTest, FanArcIsTheConfiguredTotalAngle)
{
    // The setting is the whole arc, not a per-card cap: two cards split it evenly.
    auto params = fanParams(500, 2);
    params.maxAngle = 60;
    const auto placements = HandLayoutPolicy::fanPlacements(params);

    ASSERT_EQ(placements.size(), 2);
    const qreal step = 80 * 0.75;
    const qreal x0 = (500 - (80 + step)) / 2;
    expectPoint(placements.at(0).pos, x0, 75);
    expectPoint(placements.at(1).pos, x0 + step, 75);
    EXPECT_NEAR(placements.at(0).rotation, -30, tolerance);
    EXPECT_NEAR(placements.at(1).rotation, 30, tolerance);
}

TEST(HandLayoutPolicyTest, FanCompressesTheStepToFitTheZone)
{
    const auto placements = HandLayoutPolicy::fanPlacements(fanParams(500, 10));

    ASSERT_EQ(placements.size(), 10);
    const qreal step = 420.0 / 9.0;
    EXPECT_NEAR(placements.at(0).pos.x(), 0, tolerance);
    EXPECT_NEAR(placements.at(1).pos.x(), step, tolerance);
    EXPECT_NEAR(placements.at(9).pos.x(), 420, tolerance);
    EXPECT_NEAR(placements.at(0).rotation, -15, tolerance);
    EXPECT_NEAR(placements.at(9).rotation, 15, tolerance);
}

TEST(HandLayoutPolicyTest, DegenerateCounts)
{
    EXPECT_TRUE(HandLayoutPolicy::horizontalPositions({.areaWidth = 500, .cardWidth = 80}).isEmpty());
    EXPECT_TRUE(HandLayoutPolicy::fanPlacements(fanParams(500, 0)).isEmpty());

    const auto single = HandLayoutPolicy::fanPlacements(fanParams(500, 1));
    ASSERT_EQ(single.size(), 1);
    expectPoint(single.at(0).pos, 210, 75);
    EXPECT_DOUBLE_EQ(single.at(0).rotation, 0);
}

TEST(HandLayoutPolicyTest, FanNeverPushesCardsPastAZoneNarrowerThanACard)
{
    const auto placements = HandLayoutPolicy::fanPlacements(fanParams(60, 3));

    ASSERT_EQ(placements.size(), 3);
    for (int i = 1; i < 3; ++i) {
        EXPECT_NEAR(placements.at(i).pos.x(), placements.at(0).pos.x(), tolerance);
    }
}

TEST(HandLayoutPolicyTest, FloatAnchorCancelsTheBoardOffset)
{
    const auto anchor = HandLayoutPolicy::floatAnchor({.contentLeft = 200,
                                                       .contentRight = 1200,
                                                       .sceneBottom = 800,
                                                       .zoneHeight = 112,
                                                       .zonePos = QPointF(60, 300),
                                                       .margin = 10});

    // The layer origin cancels the zone's board-relative offset, so the strip lands
    // margin pixels from the content left edge and flush with the scene bottom.
    expectPoint(anchor.layerPos, 150, 388);
    EXPECT_NEAR(anchor.zoneWidth, 980, tolerance);
}

TEST(HandLayoutPolicyTest, FloatAnchorSpansTheContentWidthMinusMargins)
{
    const auto anchor = HandLayoutPolicy::floatAnchor({.contentLeft = 0,
                                                       .contentRight = 640,
                                                       .sceneBottom = 480,
                                                       .zoneHeight = 112,
                                                       .zonePos = QPointF(0, 0),
                                                       .margin = 12});

    expectPoint(anchor.layerPos, 12, 368);
    EXPECT_NEAR(anchor.zoneWidth, 616, tolerance);
}

TEST(HandLayoutPolicyTest, FloatAnchorNeverGoesNegativeOnANarrowContentArea)
{
    const auto anchor = HandLayoutPolicy::floatAnchor({.contentLeft = 0,
                                                       .contentRight = 15,
                                                       .sceneBottom = 200,
                                                       .zoneHeight = 112,
                                                       .zonePos = QPointF(0, 0),
                                                       .margin = 10});

    EXPECT_DOUBLE_EQ(anchor.zoneWidth, 0);
}
