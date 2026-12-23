#include "player_board_layout.h"

#include "../card_dimensions.h"

namespace PlayerBoardLayout
{
QPointF avatarPosition(qreal avatarWidth)
{
    const qreal margin = (counterAreaWidth + CardDimensions::HEIGHT_F + 15 - avatarWidth) / 2.0;
    return {margin, margin};
}

PilePositions pilePositions(qreal avatarHeight, qreal deckWidth, qreal handCounterHeight)
{
    const QPointF base(counterAreaWidth + (CardDimensions::HEIGHT_F - CardDimensions::WIDTH_F + 15) / 2.0,
                       10 + avatarHeight + 5 - (CardDimensions::HEIGHT_F - CardDimensions::WIDTH_F) / 2.0);
    const qreal h = deckWidth + 5;

    return {.deckBase = base,
            .handCounter = base + QPointF(0, h + 10),
            .graveyard = base + QPointF(0, h + handCounterHeight + 10),
            .exile = base + QPointF(0, 2 * h + handCounterHeight + 10)};
}

ZonePositions zonePositions(bool horizontalHand,
                            bool mirrored,
                            bool handContentsKnown,
                            qreal stackWidth,
                            qreal handWidth,
                            qreal handHeight,
                            qreal tableHeight)
{
    QPointF base(CardDimensions::HEIGHT_F + counterAreaWidth + 15, 0);
    ZonePositions result{};

    if (horizontalHand) {
        if (mirrored) {
            if (handContentsKnown) {
                result.handVisible = true;
                result.hand = base;
                base += QPointF(0, handHeight);
            } else {
                result.handVisible = false;
            }

            result.stack = base;
            base += QPointF(stackWidth, 0);

            result.table = base;
        } else {
            result.stack = base;

            result.table = QPointF(base.x() + stackWidth, 0);
            base += QPointF(0, tableHeight);

            if (handContentsKnown) {
                result.handVisible = true;
                result.hand = base;
            } else {
                result.handVisible = false;
            }
        }
    } else {
        result.handVisible = true;

        result.hand = base;
        base += QPointF(handWidth, 0);

        result.stack = base;
        base += QPointF(stackWidth, 0);

        result.table = base;
    }

    return result;
}

QRectF playmatArea(const QPointF &stackPos, const QSizeF &stackSize, const QPointF &tablePos, const QSizeF &tableSize)
{
    const qreal left = qMin(stackPos.x(), tablePos.x());
    const qreal top = qMin(stackPos.y(), tablePos.y());
    const qreal right = qMax(stackPos.x() + stackSize.width(), tablePos.x() + tableSize.width());
    const qreal bottom = qMax(stackPos.y() + stackSize.height(), tablePos.y() + tableSize.height());
    return {left, top, right - left, bottom - top};
}

QList<QPointF> counterColumnPositions(const QList<QSizeF> &counterSizes, qreal startY, qreal padding)
{
    QList<QPointF> positions;
    positions.reserve(counterSizes.size());

    qreal y = startY;
    for (const QSizeF &size : counterSizes) {
        positions.append(QPointF((counterAreaWidth - size.width()) / 2.0, y));
        y += size.height() + padding;
    }

    return positions;
}
} // namespace PlayerBoardLayout
