/** @file scene_layout_test.cpp
 *  @brief Tests for the pure game scene geometry (SceneLayout::compute).
 *  @ingroup Tests
 *
 *  The expected values are derived by hand from the P4 spec (`.opencode/plans/
 *  game-graphics-untether-p4-spec.md` §7): a scene matched to the viewport aspect,
 *  an evenly grown inter-row gap capped at one card height, and the surplus rolled
 *  into a band above the top row so the local board stays flush with the bottom.
 *
 *  Every case uses a constant toolbar width of 40 (phasesWidthForHeight empty), the
 *  default spacing of 5 and the default gap cap of CardDimensions::HEIGHT_F (102).
 */

#include "scene_layout.h"

#include <QList>
#include <QPointF>
#include <QSizeF>
#include <algorithm>
#include <gtest/gtest.h>

namespace
{
constexpr qreal phasesWidth = 40;
constexpr qreal spacing = 5;

SceneLayout::PlayerMetrics player(qreal minWidth, qreal height)
{
    return SceneLayout::PlayerMetrics{.minWidth = minWidth, .height = height};
}

SceneLayout::Input makeInput(const QSizeF &viewport,
                             const QList<QList<SceneLayout::PlayerMetrics>> &columns,
                             std::function<qreal(qreal)> phasesWidthForHeight = {})
{
    return SceneLayout::Input{
        .viewport = viewport,
        .phasesWidth = phasesWidth,
        .phasesWidthForHeight = phasesWidthForHeight,
        .columns = columns,
        .spacing = spacing,
        .gapCap = CardDimensions::HEIGHT_F,
    };
}

void expectPosition(const QPointF &actual, qreal x, qreal y)
{
    EXPECT_DOUBLE_EQ(actual.x(), x) << "actual position: (" << actual.x() << ", " << actual.y() << ")";
    EXPECT_DOUBLE_EQ(actual.y(), y) << "actual position: (" << actual.x() << ", " << actual.y() << ")";
}

/** @brief Asserts one column's positions sit at @p x and at the expected row @p y values. */
void expectColumn(const QList<QPointF> &positions, qreal x, const QList<qreal> &ys)
{
    ASSERT_EQ(positions.size(), ys.size());
    for (int row = 0; row < ys.size(); ++row) {
        expectPosition(positions[row], x, ys[row]);
    }
}

/** @brief Height a column needs at @p gap; mirrors the layout's own content measure. */
qreal columnHeight(const QList<SceneLayout::PlayerMetrics> &column, qreal gap)
{
    qreal height = 0;
    for (const SceneLayout::PlayerMetrics &metrics : column) {
        height += metrics.height;
    }
    return height + gap * std::max(0, static_cast<int>(column.size()) - 1);
}

/**
 * @brief Asserts the invariants every layout must satisfy, independently of the case's numbers.
 *
 * Covers the spec's guarantees: the scene never drops below the content minimum, matches the
 * viewport aspect (unless the viewport is unusable), the tallest column ends exactly at the
 * scene bottom (topBand is all the slack), rows are ordered top to bottom in every column, and
 * two columns share one width.
 */
void expectLayoutInvariants(const SceneLayout::Input &input, const SceneLayout::Output &output, bool expectAspect)
{
    ASSERT_EQ(output.columnWidth.size(), input.columns.size());
    ASSERT_EQ(output.columnX.size(), input.columns.size());
    ASSERT_EQ(output.positions.size(), input.columns.size());

    qreal columnsMinWidth = 0;
    qreal contentHeight = 0;
    for (const QList<SceneLayout::PlayerMetrics> &column : input.columns) {
        ASSERT_FALSE(column.isEmpty());
        qreal columnMinWidth = 0;
        for (const SceneLayout::PlayerMetrics &metrics : column) {
            columnMinWidth = std::max(columnMinWidth, metrics.minWidth);
        }
        columnsMinWidth += columnMinWidth;
        contentHeight = std::max(contentHeight, columnHeight(column, input.spacing));
    }

    const int columnCount = static_cast<int>(input.columns.size());
    const qreal toolbarWidth =
        input.phasesWidthForHeight ? input.phasesWidthForHeight(output.sceneSize.height()) : input.phasesWidth;
    const qreal minWidth = toolbarWidth + columnsMinWidth + input.spacing * std::max(0, columnCount - 1);

    EXPECT_GE(output.sceneSize.width(), minWidth) << "scene narrower than its content minimum";
    EXPECT_GE(output.sceneSize.height(), contentHeight) << "scene shorter than its content minimum";
    EXPECT_GE(output.topBand, 0) << "negative top band";

    if (expectAspect) {
        ASSERT_GT(output.sceneSize.height(), 0);
        EXPECT_NEAR(output.sceneSize.width() / output.sceneSize.height(),
                    input.viewport.width() / input.viewport.height(), 1e-9)
            << "scene aspect does not match the viewport aspect";
    }

    qreal tallestBottom = 0;
    for (int col = 0; col < columnCount; ++col) {
        ASSERT_EQ(output.positions[col].size(), input.columns[col].size());
        for (int row = 0; row < input.columns[col].size(); ++row) {
            EXPECT_DOUBLE_EQ(output.positions[col][row].x(), output.columnX[col])
                << "column " << col << " row " << row << " is not at its column's left edge";
            if (row > 0) {
                EXPECT_GT(output.positions[col][row].y(), output.positions[col][row - 1].y())
                    << "column " << col << " rows are not ordered top to bottom";
            }
        }
        const qreal columnBottom = output.positions[col].last().y() + input.columns[col].last().height;
        tallestBottom = std::max(tallestBottom, columnBottom);
    }
    EXPECT_DOUBLE_EQ(tallestBottom, output.sceneSize.height())
        << "the tallest column does not end at the scene bottom (topBand is the only slack)";

    if (columnCount == 2) {
        EXPECT_DOUBLE_EQ(output.columnWidth[0], output.columnWidth[1]) << "two-column widths are not symmetric";
    }
}
} // namespace

TEST(SceneLayoutTest, WideViewportIsUnchanged)
{
    const SceneLayout::Input input = makeInput(QSizeF(1200, 600), {{player(200, 300)}, {player(200, 300)}});
    const SceneLayout::Output output = SceneLayout::compute(input);

    EXPECT_DOUBLE_EQ(output.sceneSize.width(), 600);
    EXPECT_DOUBLE_EQ(output.sceneSize.height(), 300);
    EXPECT_DOUBLE_EQ(output.gap, 5);
    EXPECT_DOUBLE_EQ(output.topBand, 0);

    ASSERT_EQ(output.columnWidth.size(), 2);
    EXPECT_DOUBLE_EQ(output.columnWidth[0], 277.5);
    EXPECT_DOUBLE_EQ(output.columnWidth[1], 277.5);

    ASSERT_EQ(output.columnX.size(), 2);
    EXPECT_DOUBLE_EQ(output.columnX[0], 40);
    EXPECT_DOUBLE_EQ(output.columnX[1], 322.5);

    ASSERT_EQ(output.positions.size(), 2);
    expectColumn(output.positions[0], 40, {0});
    expectColumn(output.positions[1], 322.5, {0});

    expectLayoutInvariants(input, output, true);
}

TEST(SceneLayoutTest, WideViewportIsUnchangedWithConstantPhasesWidthForHeight)
{
    const SceneLayout::Input input =
        makeInput(QSizeF(1200, 600), {{player(200, 300)}, {player(200, 300)}}, [](qreal) { return phasesWidth; });
    const SceneLayout::Output output = SceneLayout::compute(input);

    EXPECT_DOUBLE_EQ(output.sceneSize.width(), 600);
    EXPECT_DOUBLE_EQ(output.sceneSize.height(), 300);
    EXPECT_DOUBLE_EQ(output.gap, 5);
    EXPECT_DOUBLE_EQ(output.topBand, 0);

    ASSERT_EQ(output.columnWidth.size(), 2);
    EXPECT_DOUBLE_EQ(output.columnWidth[0], 277.5);
    EXPECT_DOUBLE_EQ(output.columnWidth[1], 277.5);

    ASSERT_EQ(output.columnX.size(), 2);
    EXPECT_DOUBLE_EQ(output.columnX[0], 40);
    EXPECT_DOUBLE_EQ(output.columnX[1], 322.5);

    ASSERT_EQ(output.positions.size(), 2);
    expectColumn(output.positions[0], 40, {0});
    expectColumn(output.positions[1], 322.5, {0});

    expectLayoutInvariants(input, output, true);
}

TEST(SceneLayoutTest, TallViewportGrowsGaps)
{
    const SceneLayout::Input input =
        makeInput(QSizeF(600, 1200), {{player(200, 100), player(200, 100), player(200, 100)}});
    const SceneLayout::Output output = SceneLayout::compute(input);

    EXPECT_DOUBLE_EQ(output.sceneSize.width(), 240);
    EXPECT_DOUBLE_EQ(output.sceneSize.height(), 480);
    EXPECT_DOUBLE_EQ(output.gap, 90);
    EXPECT_DOUBLE_EQ(output.topBand, 0);

    ASSERT_EQ(output.columnWidth.size(), 1);
    EXPECT_DOUBLE_EQ(output.columnWidth[0], 200);

    ASSERT_EQ(output.columnX.size(), 1);
    EXPECT_DOUBLE_EQ(output.columnX[0], 40);

    ASSERT_EQ(output.positions.size(), 1);
    expectColumn(output.positions[0], 40, {0, 190, 380});

    expectLayoutInvariants(input, output, true);
}

TEST(SceneLayoutTest, TallViewportGrowsGapsWithConstantPhasesWidthForHeight)
{
    const SceneLayout::Input input = makeInput(
        QSizeF(600, 1200), {{player(200, 100), player(200, 100), player(200, 100)}}, [](qreal) { return phasesWidth; });
    const SceneLayout::Output output = SceneLayout::compute(input);

    EXPECT_DOUBLE_EQ(output.sceneSize.width(), 240);
    EXPECT_DOUBLE_EQ(output.sceneSize.height(), 480);
    EXPECT_DOUBLE_EQ(output.gap, 90);
    EXPECT_DOUBLE_EQ(output.topBand, 0);

    ASSERT_EQ(output.columnWidth.size(), 1);
    EXPECT_DOUBLE_EQ(output.columnWidth[0], 200);

    ASSERT_EQ(output.columnX.size(), 1);
    EXPECT_DOUBLE_EQ(output.columnX[0], 40);

    ASSERT_EQ(output.positions.size(), 1);
    expectColumn(output.positions[0], 40, {0, 190, 380});

    expectLayoutInvariants(input, output, true);
}

TEST(SceneLayoutTest, SinglePlayerStaysFlushBottom)
{
    const SceneLayout::Input input = makeInput(QSizeF(400, 900), {{player(100, 200)}});
    const SceneLayout::Output output = SceneLayout::compute(input);

    EXPECT_DOUBLE_EQ(output.sceneSize.width(), 140);
    EXPECT_DOUBLE_EQ(output.sceneSize.height(), 315);
    EXPECT_DOUBLE_EQ(output.topBand, 115);

    ASSERT_EQ(output.columnWidth.size(), 1);
    EXPECT_DOUBLE_EQ(output.columnWidth[0], 100);

    ASSERT_EQ(output.columnX.size(), 1);
    EXPECT_DOUBLE_EQ(output.columnX[0], 40);

    ASSERT_EQ(output.positions.size(), 1);
    expectColumn(output.positions[0], 40, {115});

    expectLayoutInvariants(input, output, true);
}

TEST(SceneLayoutTest, GapCapLeavesTopBand)
{
    const SceneLayout::Input input =
        makeInput(QSizeF(300, 3000), {{player(100, 100), player(100, 100), player(100, 100), player(100, 100)}});
    const SceneLayout::Output output = SceneLayout::compute(input);

    EXPECT_DOUBLE_EQ(output.sceneSize.width(), 140);
    EXPECT_DOUBLE_EQ(output.sceneSize.height(), 1400);
    EXPECT_DOUBLE_EQ(output.gap, 102);
    EXPECT_DOUBLE_EQ(output.topBand, 694);

    ASSERT_EQ(output.columnWidth.size(), 1);
    EXPECT_DOUBLE_EQ(output.columnWidth[0], 100);

    ASSERT_EQ(output.columnX.size(), 1);
    EXPECT_DOUBLE_EQ(output.columnX[0], 40);

    ASSERT_EQ(output.positions.size(), 1);
    expectColumn(output.positions[0], 40, {694, 896, 1098, 1300});

    expectLayoutInvariants(input, output, true);
}

TEST(SceneLayoutTest, AspectCandidateRespectsColumnSpacing)
{
    const SceneLayout::Input input = makeInput(QSizeF(1000, 3000), {{player(200, 100)}, {player(200, 100)}});
    const SceneLayout::Output output = SceneLayout::compute(input);

    EXPECT_DOUBLE_EQ(output.sceneSize.width(), 445);
    EXPECT_DOUBLE_EQ(output.sceneSize.height(), 1335);
    EXPECT_DOUBLE_EQ(output.topBand, 1235);

    ASSERT_EQ(output.columnWidth.size(), 2);
    EXPECT_DOUBLE_EQ(output.columnWidth[0], 200);
    EXPECT_DOUBLE_EQ(output.columnWidth[1], 200);

    ASSERT_EQ(output.columnX.size(), 2);
    EXPECT_DOUBLE_EQ(output.columnX[0], 40);
    EXPECT_DOUBLE_EQ(output.columnX[1], 245);

    ASSERT_EQ(output.positions.size(), 2);
    expectColumn(output.positions[0], 40, {1235});
    expectColumn(output.positions[1], 245, {1235});

    expectLayoutInvariants(input, output, true);
}

TEST(SceneLayoutTest, EmptyViewportUsesContentSize)
{
    const SceneLayout::Input input = makeInput(QSizeF(0, 0), {{player(200, 300)}, {player(200, 300)}});
    const SceneLayout::Output output = SceneLayout::compute(input);

    EXPECT_DOUBLE_EQ(output.sceneSize.width(), 445);
    EXPECT_DOUBLE_EQ(output.sceneSize.height(), 300);
    EXPECT_DOUBLE_EQ(output.gap, 5);
    EXPECT_DOUBLE_EQ(output.topBand, 0);

    ASSERT_EQ(output.columnWidth.size(), 2);
    EXPECT_DOUBLE_EQ(output.columnWidth[0], 200);
    EXPECT_DOUBLE_EQ(output.columnWidth[1], 200);

    ASSERT_EQ(output.columnX.size(), 2);
    EXPECT_DOUBLE_EQ(output.columnX[0], 40);
    EXPECT_DOUBLE_EQ(output.columnX[1], 245);

    ASSERT_EQ(output.positions.size(), 2);
    expectColumn(output.positions[0], 40, {0});
    expectColumn(output.positions[1], 245, {0});

    expectLayoutInvariants(input, output, false);
}
