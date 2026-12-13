/**
 * @file hand_layer.h
 * @ingroup GameGraphicsZones
 * @brief Scene-level owner that positions a player's hand independently of the board.
 */

#ifndef COCKATRICE_HAND_LAYER_H
#define COCKATRICE_HAND_LAYER_H

#include <QGraphicsItemGroup>

class HandZone;

/**
 * @brief Container for one player's hand, living at scene level instead of inside the board.
 *
 * The group is positioned at the player's board origin (see GameScene::applyLayout), so the
 * hand's existing board-relative coordinates keep their scene position while the hand stops
 * being a child of PlayerGraphicsItem. Moving the group — a later anchor policy — detaches the
 * hand from the board without touching the zone.
 */
class HandLayer : public QGraphicsItemGroup
{
public:
    explicit HandLayer(HandZone *handZone);
};

#endif // COCKATRICE_HAND_LAYER_H
