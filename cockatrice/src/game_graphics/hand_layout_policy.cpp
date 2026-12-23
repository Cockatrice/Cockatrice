#include "hand_layout_policy.h"

#include <algorithm>

namespace HandLayoutPolicy
{
QList<QPointF> horizontalPositions(const HorizontalParams &params)
{
    QList<QPointF> positions;
    if (params.cardCount <= 0) {
        return positions;
    }

    const qreal cardWidth = params.cardWidth;
    // Keep the historical hand math; the constants are part of the layout, not tuning knobs.
    const qreal xPadding = params.leftJustified ? cardWidth * 1.4 : params.padding;
    const qreal totalWidth =
        params.leftJustified ? params.areaWidth - xPadding - 5 : params.areaWidth - 2 * params.padding;

    positions.reserve(params.cardCount);
    if (params.cardCount == 1) {
        const qreal x = params.leftJustified ? xPadding : xPadding + (totalWidth - cardWidth) / 2;
        positions.append(QPointF(x, params.top));
        return positions;
    }

    for (int i = 0; i < params.cardCount; ++i) {
        // Overlap the cards only when the row would otherwise leave the zone.
        if (cardWidth * params.cardCount > totalWidth) {
            positions.append(QPointF(
                xPadding + static_cast<qreal>(i) * (totalWidth - cardWidth) / (params.cardCount - 1), params.top));
        } else {
            const qreal xPosition = params.leftJustified ? xPadding + static_cast<qreal>(i) * cardWidth
                                                         : xPadding + static_cast<qreal>(i) * cardWidth +
                                                               (totalWidth - params.cardCount * cardWidth) / 2;
            positions.append(QPointF(xPosition, params.top));
        }
    }
    return positions;
}

QList<Placement> fanPlacements(const FanParams &params)
{
    QList<Placement> placements;
    if (params.cardCount <= 0) {
        return placements;
    }

    placements.reserve(params.cardCount);
    if (params.cardCount == 1) {
        const qreal x = (params.areaWidth - params.cardWidth) / 2;
        const qreal y = params.areaHeight - params.bottomPadding - params.cardHeight;
        placements.append(Placement{.pos = QPointF(x, y), .rotation = 0});
        return placements;
    }

    // Compress the overlap when the natural step would push the row past the zone.
    const qreal overlapStep = params.cardWidth * (1 - params.overlap);
    const qreal fitStep = (params.areaWidth - params.cardWidth) / (params.cardCount - 1);
    const qreal step = std::max<qreal>(0, std::min(overlapStep, fitStep));

    const qreal rowWidth = params.cardWidth + step * (params.cardCount - 1);
    const qreal x0 = (params.areaWidth - rowWidth) / 2;
    const qreal y = params.areaHeight - params.bottomPadding - params.cardHeight;

    // Symmetric arc; the total angle is the user-facing setting.
    const qreal totalAngle = params.maxAngle;
    const qreal angleStep = totalAngle / (params.cardCount - 1);
    const qreal middle = (params.cardCount - 1) / 2.0;

    for (int i = 0; i < params.cardCount; ++i) {
        placements.append(Placement{.pos = QPointF(x0 + static_cast<qreal>(i) * step, y),
                                    .rotation = (static_cast<qreal>(i) - middle) * angleStep});
    }
    return placements;
}

FloatAnchor floatAnchor(const FloatAnchorParams &params)
{
    const qreal width = std::max<qreal>(0, params.contentRight - params.contentLeft - 2 * params.margin);
    return {.layerPos = QPointF(params.contentLeft + params.margin - params.zonePos.x(),
                                params.sceneBottom - params.zoneHeight - params.zonePos.y()),
            .zoneWidth = width};
}
} // namespace HandLayoutPolicy
