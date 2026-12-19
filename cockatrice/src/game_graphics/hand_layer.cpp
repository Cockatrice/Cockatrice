#include "hand_layer.h"

#include "zones/hand_zone.h"

HandLayer::HandLayer(HandZone *handZone)
{
    // addToGroup reparents the zone while preserving its current position; the hand was
    // constructed at its board-relative offset, so the group origin is the board origin.
    addToGroup(handZone);
}
