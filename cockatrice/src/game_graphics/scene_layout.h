/**
 * @file scene_layout.h
 * @ingroup GameGraphics
 * @brief Pure geometry for the game scene: aspect-matched size, column widths and player positions.
 *
 * Contains no QGraphicsItem, settings or singleton dependencies so the layout can
 * be unit tested in isolation.
 */

#ifndef COCKATRICE_SCENE_LAYOUT_H
#define COCKATRICE_SCENE_LAYOUT_H

#include "card_dimensions.h"

#include <QList>
#include <QPointF>
#include <QSizeF>
#include <QtGlobal>
#include <functional>

namespace SceneLayout
{
/** @brief Size one player board occupies: the width it needs and the height it takes. */
struct PlayerMetrics
{
    qreal minWidth; ///< PlayerGraphicsItem::getMinimumWidth()
    qreal height;   ///< PlayerGraphicsItem::boundingRect().height()
};

/** @brief Every input of the scene layout, with no scene dependency. */
struct Input
{
    QSizeF viewport;   ///< Size the scene is fitted to; degenerate or empty → content size
    qreal phasesWidth; ///< PhasesToolbar::getWidth(), used when @p phasesWidthForHeight is empty
    std::function<qreal(qreal)> phasesWidthForHeight; ///< PhasesToolbar::widthForHeight; may be empty
    QList<QList<PlayerMetrics>> columns;              ///< column -> rows top→bottom
    qreal spacing = 5;                                ///< GameScene::playerAreaSpacing
    qreal gapCap = CardDimensions::HEIGHT;            ///< Largest vertical gap between two rows
};

/** @brief Computed scene geometry and where every player board goes. */
struct Output
{
    QSizeF sceneSize;                ///< Scene rectangle, matched to the viewport aspect
    qreal gap = 0;                   ///< Vertical gap between two player rows
    qreal topBand = 0;               ///< Empty band above the top row; keeps the local board flush bottom
    QList<qreal> columnWidth;        ///< Width handed to each column via processSceneSizeChange
    QList<qreal> columnX;            ///< Left edge of each column
    QList<QList<QPointF>> positions; ///< column -> row -> top-left position
};

/**
 * @brief Computes the aspect-matched scene layout.
 *
 * The scene never drops below the content minimum and always matches the viewport
 * aspect, so `fitInView(..., KeepAspectRatio)` letterboxes nothing. The toolbar width
 * shrinks as the scene grows, so the height is solved by fixed-point iteration; the
 * surplus past the row-gap cap becomes a band above the top row, which keeps the local
 * board (the bottom row) flush with the scene edge.
 *
 * @param input Viewport, toolbar width, per-column player metrics and spacing.
 * @return Scene size, row gap, top band, per-column widths and player positions.
 */
Output compute(const Input &input);
} // namespace SceneLayout

#endif // COCKATRICE_SCENE_LAYOUT_H
