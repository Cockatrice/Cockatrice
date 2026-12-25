#include "scene_layout.h"

#include <algorithm>
#include <cmath>

namespace SceneLayout
{
namespace
{
/// @brief Fixed-point passes for the height, whose right-hand side reads the toolbar width.
constexpr int aspectIterations = 4;

/** @brief Whether the viewport can carry a meaningful aspect ratio. */
bool isUsableViewport(const QSizeF &viewport)
{
    return viewport.width() > 0 && viewport.height() > 0 && std::isfinite(viewport.width()) &&
           std::isfinite(viewport.height());
}

/** @brief Height a column needs at @p gap between its rows. */
qreal columnHeight(const QList<PlayerMetrics> &column, qreal gap)
{
    qreal height = 0;
    for (const PlayerMetrics &player : column) {
        height += player.height;
    }
    return height + gap * std::max(0, static_cast<int>(column.size()) - 1);
}
} // namespace

Output compute(const Input &input)
{
    Output output;

    // The toolbar widens as the scene height grows; fall back to its current width when the
    // caller has no height-dependent width to offer (the layout then has no fixed point).
    const auto phasesWidth = [&input](qreal height) {
        return input.phasesWidthForHeight ? input.phasesWidthForHeight(height) : input.phasesWidth;
    };

    qreal columnsMinWidth = 0;
    qreal contentHeight = 0;
    int maxRows = 0;
    for (const QList<PlayerMetrics> &column : input.columns) {
        qreal columnMinWidth = 0;
        for (const PlayerMetrics &player : column) {
            columnMinWidth = std::max(columnMinWidth, player.minWidth);
        }
        output.columnWidth.append(columnMinWidth);
        columnsMinWidth += columnMinWidth;
        contentHeight = std::max(contentHeight, columnHeight(column, input.spacing));
        maxRows = std::max(maxRows, static_cast<int>(column.size()));
    }

    const int columnCount = static_cast<int>(input.columns.size());
    const qreal columnSpacing = input.spacing * std::max(0, columnCount - 1);

    // Width and height are a fixed point: a taller scene widens the toolbar, which widens the
    // scene minimum. The contraction ratio is well below 1 for any real viewport, so a few
    // passes converge; a wide viewport never leaves the content height.
    qreal height = contentHeight;
    qreal width = columnsMinWidth + phasesWidth(height) + columnSpacing;
    if (isUsableViewport(input.viewport)) {
        const qreal aspect = input.viewport.width() / input.viewport.height();
        for (int i = 0; i < aspectIterations; ++i) {
            height = std::max(contentHeight, (columnsMinWidth + phasesWidth(height) + columnSpacing) / aspect);
        }
        width = height * aspect;
    }
    output.sceneSize = QSizeF(width, height);

    const qreal minWidth = columnsMinWidth + phasesWidth(height) + columnSpacing;
    const qreal extraPerColumn = (width - minWidth) / std::max(1, columnCount);

    qreal x = phasesWidth(height);
    for (int col = 0; col < columnCount; ++col) {
        output.columnWidth[col] += extraPerColumn;
        output.columnX.append(x);
        x += output.columnWidth[col] + input.spacing;
    }

    // One shared gap for every row: an even rhythm is what makes N boards read as one grid.
    // Surplus past the cap rolls over into a single band above the top row.
    output.gap =
        std::min(input.spacing + std::max<qreal>(0, height - contentHeight) / std::max(1, maxRows - 1), input.gapCap);

    qreal tallestColumn = 0;
    for (const QList<PlayerMetrics> &column : input.columns) {
        tallestColumn = std::max(tallestColumn, columnHeight(column, output.gap));
    }
    output.topBand = std::max<qreal>(0, height - tallestColumn);

    for (int col = 0; col < columnCount; ++col) {
        QList<QPointF> columnPositions;
        qreal y = output.topBand;
        for (const PlayerMetrics &player : input.columns[col]) {
            columnPositions.append(QPointF(output.columnX[col], y));
            y += player.height + output.gap;
        }
        output.positions.append(columnPositions);
    }

    return output;
}
} // namespace SceneLayout
