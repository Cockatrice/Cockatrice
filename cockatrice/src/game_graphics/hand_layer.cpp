#include "hand_layer.h"

#include "hand_layout_policy.h"
#include "z_values.h"
#include "zones/hand_zone.h"

HandLayer::HandLayer(HandZone *handZone) : zone(handZone)
{
    // addToGroup reparents the zone while preserving its current position; the hand was
    // constructed at its board-relative offset, so the group origin is the board origin.
    addToGroup(handZone);
}

void HandLayer::anchorToBoard(const QPointF &origin)
{
    setZValue(0);
    setPos(origin);
}

void HandLayer::anchorToContentBottom(qreal contentLeft, qreal contentRight, qreal sceneBottom, qreal margin)
{
    const auto anchor = HandLayoutPolicy::floatAnchor({.contentLeft = contentLeft,
                                                       .contentRight = contentRight,
                                                       .sceneBottom = sceneBottom,
                                                       .zoneHeight = zone->boundingRect().height(),
                                                       .zonePos = zone->pos(),
                                                       .margin = margin});
    zone->setWidth(anchor.zoneWidth);
    // Above the table cards, below the hover/arrow/zone-view overlays.
    setZValue(ZValues::CARD_MAX + 1);
    setPos(anchor.layerPos);
}
