/**
 * @file hand_layout_policy.h
 * @ingroup GameGraphicsZones
 * @brief Pure card placement for the hand zone: horizontal row and fan.
 *
 * Contains no QGraphicsItem, settings or singleton dependencies so the placement can be
 * unit tested in isolation. The vertical hand keeps the shared SelectZone stack layout.
 */

#ifndef COCKATRICE_HAND_LAYOUT_POLICY_H
#define COCKATRICE_HAND_LAYOUT_POLICY_H

#include <QList>
#include <QPointF>
#include <QtGlobal>

namespace HandLayoutPolicy
{
/** @brief Inputs of the horizontal row, already resolved from settings. */
struct HorizontalParams
{
    qreal areaWidth = 0;        ///< Width of the hand zone.
    qreal cardWidth = 0;        ///< Width of one card.
    int cardCount = 0;          ///< Number of cards in the hand.
    bool leftJustified = false; ///< Start the row at the left padding instead of centring.
    qreal padding = 5;          ///< Horizontal padding on both sides (historical constant).
    qreal top = 5;              ///< Y coordinate of every card's top edge.
};

/** @brief Position of one card in the horizontal row. */
QList<QPointF> horizontalPositions(const HorizontalParams &params);

/** @brief Inputs of the fanned hand, already resolved from settings. */
struct FanParams
{
    qreal areaWidth = 0;     ///< Width of the hand zone.
    qreal areaHeight = 0;    ///< Height of the hand zone.
    qreal cardWidth = 0;     ///< Width of one card.
    qreal cardHeight = 0;    ///< Height of one card.
    int cardCount = 0;       ///< Number of cards in the hand.
    qreal overlap = 0.25;    ///< Fraction of a card width shared with its neighbour.
    qreal maxAngle = 30;     ///< Total arc of the fan in degrees.
    qreal bottomPadding = 5; ///< Gap between the card bottoms and the zone bottom.
};

/** @brief Position and rotation of one card in the fan. */
struct Placement
{
    QPointF pos;        ///< Top-left corner before rotation.
    qreal rotation = 0; ///< Rotation in degrees about the card centre.
};

/**
 * @brief Places cards along a symmetric arc.
 *
 * The step between cards is the overlap step, compressed when the row would leave the zone.
 * The row is centred; rotation is distributed evenly over the arc. Always returns exactly
 * @p params.cardCount placements (empty for a non-positive count).
 */
QList<Placement> fanPlacements(const FanParams &params);

/** @brief Inputs of the screen-bottom floating-hand anchor. */
struct FloatAnchorParams
{
    qreal contentLeft = 0;  ///< Scene x where the playable content starts (right of the phases toolbar).
    qreal contentRight = 0; ///< Scene x where the playable content ends (scene width).
    qreal sceneBottom = 0;  ///< Scene y of the screen bottom (scene height).
    qreal zoneHeight = 0;   ///< Height of the hand strip.
    QPointF zonePos;        ///< Zone position inside the layer (board-relative).
    qreal margin = 10;      ///< Gap between the strip and the content edges.
};

/** @brief Where the layer sits and how wide the zone becomes. */
struct FloatAnchor
{
    QPointF layerPos;    ///< Group position that puts the zone on the screen bottom.
    qreal zoneWidth = 0; ///< Width the hand zone should take.
};

/**
 * @brief Anchors the floating hand to the bottom of the content area.
 *
 * The strip spans the content width minus @p margin on both sides and sits flush
 * with the scene bottom. @p zonePos is the zone's board-relative offset, so the
 * returned layer position cancels it and leaves the strip independent of the board.
 */
FloatAnchor floatAnchor(const FloatAnchorParams &params);
} // namespace HandLayoutPolicy

#endif // COCKATRICE_HAND_LAYOUT_POLICY_H
