/**
 * @file hand_layer.h
 * @ingroup GameGraphicsZones
 * @brief Scene-level owner that positions a player's hand independently of the board.
 */

#ifndef COCKATRICE_HAND_LAYER_H
#define COCKATRICE_HAND_LAYER_H

#include <QGraphicsItemGroup>
#include <QPointF>
#include <QRectF>
#include <QtGlobal>

class HandZone;

/**
 * @brief Container for one player's hand, living at scene level instead of inside the board.
 *
 * The group is positioned at the player's board origin by default, so the hand's board-relative
 * coordinates keep their scene position while the hand stops being a child of
 * PlayerGraphicsItem. The scene can instead anchor it to the bottom of the content area, which
 * detaches the hand from the board without touching the zone's own layout.
 */
class HandLayer : public QGraphicsItemGroup
{
public:
    explicit HandLayer(HandZone *handZone);

    /** @brief Puts the layer back on the player's board origin. */
    void anchorToBoard(const QPointF &origin);

    /**
     * @brief Anchors the hand strip to the bottom of the playable content area.
     * @param contentLeft Scene x where the playable content starts (right of the toolbar).
     * @param contentRight Scene x where the playable content ends.
     * @param sceneBottom Scene y of the bottom edge.
     * @param margin Gap between the strip and the content side edges.
     *
     * Widens the zone to the content width and raises the layer above the boards so no
     * later-added player covers the floating hand.
     */
    void anchorToContentBottom(qreal contentLeft, qreal contentRight, qreal sceneBottom, qreal margin);

private:
    HandZone *zone;
};

#endif // COCKATRICE_HAND_LAYER_H
