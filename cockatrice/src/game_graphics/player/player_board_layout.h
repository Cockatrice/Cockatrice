/**
 * @file player_board_layout.h
 * @ingroup GameGraphicsPlayers
 * @brief Pure geometry for a player board: zone, pile, avatar and counter placement.
 *
 * Contains no QGraphicsItem, settings or singleton dependencies so the layout can
 * be unit tested in isolation.
 */

#ifndef COCKATRICE_PLAYER_BOARD_LAYOUT_H
#define COCKATRICE_PLAYER_BOARD_LAYOUT_H

#include <QList>
#include <QPointF>
#include <QRectF>
#include <QSizeF>
#include <QtGlobal>

namespace PlayerBoardLayout
{
/** @brief Width in pixels of the left-hand counter column shared by the board. */
inline constexpr int counterAreaWidth = 55;

/** @brief Positions of the pile zones and the hand counter in board coordinates. */
struct PilePositions
{
    QPointF deckBase;
    QPointF handCounter;
    QPointF graveyard;
    QPointF exile;
};

/** @brief Positions of the stack, table and hand zones plus the hand's visibility. */
struct ZonePositions
{
    QPointF stack;
    QPointF table;
    QPointF hand;
    bool handVisible;
};

/**
 * @brief Position of the avatar/target widget, centred in the counter column.
 * @param avatarWidth Width of the avatar widget's bounding rect.
 */
QPointF avatarPosition(qreal avatarWidth);

/**
 * @brief Positions of the deck, hand counter, graveyard and exile pile zones.
 * @param avatarHeight Height of the avatar widget's bounding rect.
 * @param deckWidth Width of the deck pile's bounding rect.
 * @param handCounterHeight Height of the hand counter's bounding rect.
 */
PilePositions pilePositions(qreal avatarHeight, qreal deckWidth, qreal handCounterHeight);

/**
 * @brief Positions of the stack, table and hand zones for the current orientation.
 * @param horizontalHand Whether the hand is laid out horizontally.
 * @param mirrored Whether the player board is mirrored.
 * @param handContentsKnown Whether the hand's contents are known to this client.
 * @param stackWidth Width of the stack zone's bounding rect.
 * @param handWidth Width of the hand zone's bounding rect.
 * @param handHeight Height of the hand zone's bounding rect.
 * @param tableHeight Height of the table zone's bounding rect.
 */
ZonePositions zonePositions(bool horizontalHand,
                            bool mirrored,
                            bool handContentsKnown,
                            qreal stackWidth,
                            qreal handWidth,
                            qreal handHeight,
                            qreal tableHeight);

/**
 * @brief Combined rect covering the stack and table zones: the playmat's paint area.
 * @param stackPos Top-left of the stack zone in board coordinates.
 * @param stackSize Size of the stack zone's bounding rect.
 * @param tablePos Top-left of the table zone in board coordinates.
 * @param tableSize Size of the table zone's bounding rect.
 */
QRectF playmatArea(const QPointF &stackPos, const QSizeF &stackSize, const QPointF &tablePos, const QSizeF &tableSize);

/**
 * @brief Positions for a vertical column of counters in the counter area.
 * @param counterSizes Bounding-rect sizes of the counters shown in the counter area, in display order.
 * @param startY Y coordinate of the first counter.
 * @param padding Vertical gap between counters.
 */
QList<QPointF> counterColumnPositions(const QList<QSizeF> &counterSizes, qreal startY = 80, qreal padding = 5);
} // namespace PlayerBoardLayout

#endif // COCKATRICE_PLAYER_BOARD_LAYOUT_H
