#include "table_zone.h"

#include "../../client/settings/cache_settings.h"
#include "../../interface/theme_manager.h"
#include "../board/abstract_card_item.h"
#include "../board/card_drag_item.h"
#include "../board/card_item.h"
#include "../game_scene.h"
#include "../z_values.h"
#include "libcockatrice/card/printing/exact_card.h"
#include "libcockatrice/protocol/pb/card_attributes.pb.h"

#include <QBrush>
#include <QColor>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QFontDatabase>
#include <QHash>
#include <QPen>
#include <QSettings>
#include <QStringList>
#include <QGradient>
#include <QGraphicsItem>
#include <QGraphicsScene>
#include <QLinearGradient>
#include <QList>
#include <QListIterator>
#include <QPainter>
#include <QRectF>
#include <QSharedPointer>
#include <QString>
#include <QtGlobal>
#include <algorithm>
#include <iterator>
#include <libcockatrice/card/card_info.h>
#include <libcockatrice/game/board/card_list.h>
#include <libcockatrice/game/player/player_actions.h>
#include <libcockatrice/game/player/player_info.h>
#include <libcockatrice/game/player/player_logic.h>
#include <libcockatrice/game/zones/card_zone_logic.h>
#include <libcockatrice/game/zones/table_zone_logic.h>
#include <libcockatrice/settings/interface_settings.h>
#include <libcockatrice/utility/zone_names.h>
#include <string>

namespace google
{
namespace protobuf
{
class Message;
} // namespace protobuf
} // namespace google

const QColor TableZone::BACKGROUND_COLOR = QColor(100, 100, 100);
const QColor TableZone::FADE_MASK = QColor(0, 0, 0, 80);
const QColor TableZone::GRADIENT_COLOR = QColor(255, 255, 255, 150);
const QColor TableZone::GRADIENT_COLORLESS = QColor(255, 255, 255, 0);

TableZone::TableZone(TableZoneLogic *_logic, bool _mirrored, QGraphicsItem *parent)
    : SelectZone(_logic, parent), active(false), mirrored(_mirrored)
{
    connect(_logic, &TableZoneLogic::contentSizeChanged, this, &TableZone::resizeToContents);
    connect(_logic, &TableZoneLogic::toggleTapped, this, &TableZone::toggleTapped);
    connect(themeManager, &ThemeManager::themeChanged, this, &TableZone::updateBg);
    connect(&SettingsCache::instance().userInterface(), &InterfaceSettings::invertVerticalCoordinateChanged, this,
            &TableZone::reorganizeCards);

    updateBg();

    height = MARGIN_TOP + MARGIN_BOTTOM + TableZoneLogic::ROW_COUNT * CardDimensions::HEIGHT +
             (TableZoneLogic::ROW_COUNT - 1) * PADDING_Y;
    width = MIN_WIDTH;
    currentMinimumWidth = width;

    setCacheMode(DeviceCoordinateCache);
    setAcceptHoverEvents(true);
}

void TableZone::updateBg()
{
    reloadBattlefieldAppearance();
    update();
}

void TableZone::triggerDamageShimmer()
{
    if (!SettingsCache::instance().userInterface().getBattlefieldFlashEnabled()) {
        damageShimmerAlpha = 0.0;
        return;
    }

    damageShimmerAlpha = 1.0;
    shimmerClock.start();
    if (scene()) {
        static_cast<GameScene *>(scene())->registerAnimationItem(this);
    }
}

bool TableZone::animationEvent()
{
    damageShimmerAlpha = 1.0 - shimmerClock.elapsed() / shimmerDurationMs;
    if (damageShimmerAlpha <= 0.0) {
        damageShimmerAlpha = 0.0;
        return false;
    }
    update();
    return true;
}

QRectF TableZone::boundingRect() const
{
    return QRectF(0, 0, width, height);
}

void TableZone::setMirrored(bool isMirrored)
{
    mirrored = isMirrored;
    update();
}

bool TableZone::isInverted() const
{
    return ((mirrored && !SettingsCache::instance().userInterface().getInvertVerticalCoordinate()) ||
            (!mirrored && SettingsCache::instance().userInterface().getInvertVerticalCoordinate()));
}

void TableZone::paint(QPainter *painter, const QStyleOptionGraphicsItem * /*option*/, QWidget * /*widget*/)
{
    if (playmatActive) {
        // Subtle overlay to distinguish table zone from stack zone
        painter->fillRect(boundingRect(), QColor(0, 0, 0, 60));
    } else {
        QBrush brush = themeManager->getExtraBgBrush(ThemeManager::Table, getLogic()->getPlayer()->getZoneId());
        painter->fillRect(boundingRect(), brush);
    }

    paintBattlefieldRows(painter);

    if (active) {
        paintZoneOutline(painter);
    } else {
        // inactive player gets a darker table zone with a semi transparent black mask
        // this means if the user provides a custom background or playmat it will fade
        painter->fillRect(boundingRect(), FADE_MASK);
    }

    // Decaying crimson wash from taking damage.
    if (damageShimmerAlpha > 0.0) {
        QColor shimmerColor(239, 68, 68);
        shimmerColor.setAlphaF(0.22 * damageShimmerAlpha);
        painter->fillRect(boundingRect(), shimmerColor);
    }

}

void TableZone::onPlaymatChanged(bool active)
{
    playmatActive = active;
    // While a playmat is shown the zone paints a translucent overlay over the
    // dynamic playmat behind it. Keep it out of the device cache so the cached
    // pixels are never stale relative to the playmat (and to avoid compositing
    // artifacts of cached translucent content on some platforms).
    setCacheMode(active ? QGraphicsItem::NoCache : QGraphicsItem::DeviceCoordinateCache);
    update();
}

/**
   Render a soft outline around the edge of the TableZone.

   @param painter QPainter object
 */
void TableZone::paintZoneOutline(QPainter *painter)
{
    QLinearGradient grad1(0, 0, 0, 1);
    grad1.setCoordinateMode(QGradient::ObjectBoundingMode);
    grad1.setColorAt(0, GRADIENT_COLOR);
    grad1.setColorAt(1, GRADIENT_COLORLESS);
    painter->fillRect(QRectF(0, 0, width, BOX_LINE_WIDTH), QBrush(grad1));

    grad1.setFinalStop(1, 0);
    painter->fillRect(QRectF(0, 0, BOX_LINE_WIDTH, height), QBrush(grad1));

    grad1.setStart(0, 1);
    grad1.setFinalStop(0, 0);
    painter->fillRect(QRectF(0, height - BOX_LINE_WIDTH, width, BOX_LINE_WIDTH), QBrush(grad1));

    grad1.setStart(1, 0);
    painter->fillRect(QRectF(width - BOX_LINE_WIDTH, 0, BOX_LINE_WIDTH, height), QBrush(grad1));
}


/**
 * Draw Front, Support, and Command on Cockatrice's existing three-row table.
 * This changes presentation only, not gameplay or network-zone identifiers.
 */
void TableZone::paintBattlefieldRows(QPainter *painter)
{
    painter->save();

    const qreal rowStride = CardDimensions::HEIGHT + PADDING_Y;
    const bool inverted = isInverted();
    QFont font(zoneLabelFontFamily);
    font.setPixelSize(18);
    painter->setFont(font);

    for (int visualRow = 0; visualRow < TableZoneLogic::ROW_COUNT; ++visualRow) {
        // Logical grid Y: 0 = Front, 1 = Support, 2 = Command.
        const int row = inverted ? TableZoneLogic::ROW_COUNT - 1 - visualRow : visualRow;
        QString label;
        QColor color;

        switch (row) {
            case 0:
                label = tr("FRONT ZONE");
                color = frontZoneColor;
                break;
            case 1:
                label = tr("SUPPORT ZONE");
                color = supportZoneColor;
                break;
            default:
                label = tr("COMMAND ZONE");
                color = commandZoneColor;
                break;
        }

        const qreal top = visualRow * rowStride;
        const qreal bottom = visualRow == TableZoneLogic::ROW_COUNT - 1 ? height : top + rowStride;
        painter->fillRect(QRectF(0, top, width, bottom - top), color);

        const QRectF labelRect(16, top + 3, qMax(0, width - 32), 24);
        painter->setPen(QColor(0, 0, 0, 210));
        painter->drawText(labelRect.translated(1, 1), Qt::AlignHCenter | Qt::AlignVCenter, label);
        painter->setPen(QColor(250, 248, 244));
        painter->drawText(labelRect, Qt::AlignHCenter | Qt::AlignVCenter, label);

        if (visualRow > 0) {
            painter->setPen(QPen(QColor(255, 255, 255, 95), 2));
            painter->drawLine(QPointF(0, top), QPointF(width, top));
        }
    }

    painter->restore();
}

/**
 * Each theme may provide a battlefield.ini and/or Continuumorphous font file.
 * Optional assets avoid build failures when the proprietary font is absent.
 */
void TableZone::reloadBattlefieldAppearance()
{
    // Canonical default battlefield palette. Theme battlefield.ini can override
    // these with #RRGGBB (opaque) or #AARRGGBB (alpha) values.
    frontZoneColor = QColor(QStringLiteral("#dc143c"));
    supportZoneColor = QColor(QStringLiteral("#c3b091"));
    commandZoneColor = QColor(QStringLiteral("#0a0e3f"));

    const QString themePath = themeManager->getCurrentThemePath();
    if (!themePath.isEmpty()) {
        const QString iniPath = QDir(themePath).filePath(QStringLiteral("battlefield.ini"));
        if (QFileInfo::exists(iniPath)) {
            QSettings settings(iniPath, QSettings::IniFormat);
            const auto readColor = [&settings](const QString &key, const QColor &fallback) {
                const QColor parsed(settings.value(key, fallback.name(QColor::HexArgb)).toString());
                return parsed.isValid() ? parsed : fallback;
            };
            frontZoneColor = readColor(QStringLiteral("Zones/Front"), frontZoneColor);
            supportZoneColor = readColor(QStringLiteral("Zones/Support"), supportZoneColor);
            commandZoneColor = readColor(QStringLiteral("Zones/Command"), commandZoneColor);
        }
    }

    QStringList fontPaths;
    if (!themePath.isEmpty()) {
        const QDir themeDir(themePath);
        fontPaths << themeDir.filePath(QStringLiteral("fonts/Continuumorphous-Regular.ttf"))
                  << themeDir.filePath(QStringLiteral("fonts/Continuumorphous-Regular.otf"));
    }
    const QDir binaryDir(QCoreApplication::applicationDirPath());
    fontPaths << binaryDir.filePath(QStringLiteral("fonts/Continuumorphous-Regular.ttf"))
              << binaryDir.filePath(QStringLiteral("fonts/Continuumorphous-Regular.otf"));

    static QHash<QString, QString> loadedFamilies;
    zoneLabelFontFamily.clear();
    for (const QString &path : fontPaths) {
        if (!QFileInfo(path).isFile()) {
            continue;
        }
        if (loadedFamilies.contains(path)) {
            zoneLabelFontFamily = loadedFamilies.value(path);
        } else {
            const int id = QFontDatabase::addApplicationFont(path);
            const QStringList families = QFontDatabase::applicationFontFamilies(id);
            if (!families.isEmpty()) {
                zoneLabelFontFamily = families.constFirst();
                loadedFamilies.insert(path, zoneLabelFontFamily);
            }
        }
        if (!zoneLabelFontFamily.isEmpty()) {
            break;
        }
    }

    if (zoneLabelFontFamily.isEmpty()) {
        const QStringList installed = QFontDatabase::families();
        if (installed.contains(QStringLiteral("Continuumorphous Regular"), Qt::CaseInsensitive)) {
            zoneLabelFontFamily = QStringLiteral("Continuumorphous Regular");
        } else if (installed.contains(QStringLiteral("Continuumorphous"), Qt::CaseInsensitive)) {
            zoneLabelFontFamily = QStringLiteral("Continuumorphous");
        } else {
            zoneLabelFontFamily = QFont().family();
        }
    }
}

void TableZone::handleDropEvent(const QList<CardDragItem *> &dragItems,
                                CardZoneLogic *startZone,
                                const QPoint &dropPoint)
{
    handleDropEventByGrid(dragItems, startZone, mapToGrid(dropPoint));
}

void TableZone::handleDropEventByGrid(const QList<CardDragItem *> &dragItems,
                                      CardZoneLogic *startZone,
                                      const QPoint &gridPoint)
{
    QList<CardMoveRequest> cards;
    cards.reserve(dragItems.size());
    for (const CardDragItem *item : dragItems) {
        CardMoveRequest card{item->getId(), item->isForceFaceDown()};
        if (startZone->getName() != getLogic()->getName() && !item->isForceFaceDown()) {
            const auto &cardInfo = item->getItem()->getCard();
            if (cardInfo) {
                card.pt = cardInfo.getInfo().getCombatStats();
            }
        }
        cards.append(card);
    }

    startZone->getPlayer()->getPlayerActions()->moveCards(startZone, getLogic(), gridPoint.x(), gridPoint.y(), cards);
}

void TableZone::reorganizeCards()
{
    // Calculate card stack widths so mapping functions work properly
    computeCardStackWidths();

    for (int i = 0; i < cardItems().size(); ++i) {
        QPoint gridPoint = cardItems()[i]->getGridPos();
        if (gridPoint.x() == -1) {
            continue;
        }

        QPointF mapPoint = mapFromGrid(gridPoint);
        qreal x = mapPoint.x();
        qreal y = mapPoint.y();

        int numberAttachedCards = cardItems()[i]->getAttachedCards().size();
        qreal actualX = x + numberAttachedCards * STACKED_CARD_OFFSET_X;
        qreal actualY = y;
        if (numberAttachedCards) {
            actualY += 15;
        }

        cardItems()[i]->setPos(actualX, actualY);
        cardItems()[i]->setRealZValue(ZValues::tableCardZValue(actualX, actualY));

        QListIterator<CardState *> attachedCardIterator(cardItems()[i]->getAttachedCards());
        int j = 0;
        while (attachedCardIterator.hasNext()) {
            ++j;
            CardItem *attachedCard = qobject_cast<CardItem *>(attachedCardIterator.next()->parent());
            if (attachedCard == nullptr) {
                continue;
            }
            qreal childX = actualX - j * STACKED_CARD_OFFSET_X;
            qreal childY = y + 5;
            attachedCard->setPos(childX, childY);
            attachedCard->setRealZValue(ZValues::tableCardZValue(childX, childY));
        }
    }

    resizeToContents();
    update();
}

void TableZone::toggleTapped()
{
    QList<CardState *> selectedCards;
    for (auto *item : scene()->selectedItems()) {
        auto *card = qgraphicsitem_cast<CardItem *>(item);
        if (card && card->getZone()->getName() == ZoneNames::TABLE) {
            selectedCards.append(card->getState());
        }
    }

    const bool tapAll = std::any_of(selectedCards.begin(), selectedCards.end(),
                                    [](const CardState *card) { return !card->getTapped(); });

    getLogic()->getPlayer()->getPlayerActions()->actToggleTapped(getLogic()->getName(), selectedCards, tapAll);
}

void TableZone::resizeToContents()
{
    int xMax = 0;

    // Find rightmost card position, which includes the left margin amount.
    for (int i = 0; i < cardItems().size(); ++i) {
        if (cardItems()[i]->pos().x() > xMax) {
            xMax = (int)cardItems()[i]->pos().x();
        }
    }

    // Minimum width is the rightmost card position plus enough room for
    // another card with padding, then margin.
    currentMinimumWidth = xMax + (2 * CardDimensions::WIDTH) + PADDING_X + MARGIN_RIGHT;

    if (currentMinimumWidth < MIN_WIDTH) {
        currentMinimumWidth = MIN_WIDTH;
    }

    if (currentMinimumWidth != width) {
        prepareGeometryChange();
        width = currentMinimumWidth;
        emit sizeChanged();
    }
}

CardItem *TableZone::getCardFromGrid(const QPoint &gridPoint) const
{
    for (int i = 0; i < cardItems().size(); i++) {
        if (cardItems().at(i)->getGridPoint() == gridPoint) {
            return cardItems().at(i);
        }
    }
    return 0;
}

CardItem *TableZone::getCardFromCoords(const QPointF &point) const
{
    QPoint gridPoint = mapToGrid(point);
    return getCardFromGrid(gridPoint);
}

void TableZone::computeCardStackWidths()
{
    // Each card stack is three grid points worth of card locations.
    // First pass: compute the number of cards at each card stack.
    QMap<int, int> cardStackCount;
    for (int i = 0; i < cardItems().size(); ++i) {
        const QPoint &gridPoint = cardItems()[i]->getGridPos();
        if (gridPoint.x() == -1) {
            continue;
        }

        const int key = getCardStackMapKey(gridPoint.x() / 3, gridPoint.y());
        cardStackCount.insert(key, cardStackCount.value(key, 0) + 1);
    }

    // Second pass: compute the width at each card stack.
    cardStackWidth.clear();
    for (int i = 0; i < cardItems().size(); ++i) {
        const QPoint &gridPoint = cardItems()[i]->getGridPos();
        if (gridPoint.x() == -1) {
            continue;
        }

        const int key = getCardStackMapKey(gridPoint.x() / 3, gridPoint.y());
        const int stackCount = cardStackCount.value(key, 0);
        if (stackCount == 1) {
            cardStackWidth.insert(key, CardDimensions::WIDTH +
                                           cardItems()[i]->getAttachedCards().size() * STACKED_CARD_OFFSET_X);
        } else {
            cardStackWidth.insert(key, CardDimensions::WIDTH + (stackCount - 1) * STACKED_CARD_OFFSET_X);
        }
    }
}

QPointF TableZone::mapFromGrid(QPoint gridPoint) const
{
    qreal x, y;

    // Start with margin plus stacked card offset
    x = MARGIN_LEFT + (gridPoint.x() % 3) * STACKED_CARD_OFFSET_X;

    // Add in width of card stack plus padding for each column
    for (int i = 0; i < gridPoint.x() / 3; ++i) {
        const int key = getCardStackMapKey(i, gridPoint.y());
        x += cardStackWidth.value(key, CardDimensions::WIDTH) + PADDING_X;
    }

    if (isInverted()) {
        gridPoint.setY(TableZoneLogic::ROW_COUNT - 1 - gridPoint.y());
    }

    // Start with margin plus stacked card offset
    y = MARGIN_TOP + (gridPoint.x() % 3) * STACKED_CARD_OFFSET_Y;

    // Add in card size and padding for each row
    for (int i = 0; i < gridPoint.y(); ++i) {
        y += CardDimensions::HEIGHT + PADDING_Y;
    }

    return QPointF(x, y);
}

QPoint TableZone::mapToGrid(const QPointF &mapPoint) const
{
    // Begin by calculating the y-coordinate of the grid space, which will be
    // used for the x-coordinate.

    // Offset point by the margin amount to reference point within grid area.
    int y = mapPoint.y() - MARGIN_TOP;

    // Below calculation effectively rounds to the nearest grid point.
    const int gridPointHeight = CardDimensions::HEIGHT + PADDING_Y;
    int gridPointY = (y + PADDING_Y / 2) / gridPointHeight;

    gridPointY = TableZoneLogic::clampValidTableRow(gridPointY);

    if (isInverted()) {
        gridPointY = TableZoneLogic::ROW_COUNT - 1 - gridPointY;
    }

    // Calculating the x-coordinate of the grid space requires adding up the
    // widths of each card stack along the row.

    // Offset point by the margin amount to reference point within grid area.
    int x = mapPoint.x() - MARGIN_LEFT + PADDING_X / 2;

    // Maximum value is a card width from the right margin, referenced to the
    // grid area.
    const int xMax = width - MARGIN_LEFT - MARGIN_RIGHT - CardDimensions::WIDTH;

    int xStack = 0;
    int xNextStack = 0;
    int nextStackCol = 0;
    while ((xNextStack <= x) && (xNextStack <= xMax)) {
        xStack = xNextStack;
        const int key = getCardStackMapKey(nextStackCol, gridPointY);
        xNextStack += cardStackWidth.value(key, CardDimensions::WIDTH) + PADDING_X;
        nextStackCol++;
    }
    int stackCol = qMax(nextStackCol - 1, 0);

    // Have the stack column, need to refine to the grid column.  Take the
    // difference between the point and the stack point and divide by stacked
    // card offsets.
    int xDiff = x - xStack;
    int gridPointX = stackCol * 3 + qMin(xDiff / STACKED_CARD_OFFSET_X, 2);

    return QPoint(gridPointX, gridPointY);
}

QPointF TableZone::closestGridPoint(const QPointF &point)
{
    QPoint gridPoint = mapToGrid(point);
    gridPoint.setX((gridPoint.x() / 3) * 3);
    if (getCardFromGrid(gridPoint)) {
        gridPoint.setX(gridPoint.x() + 1);
    }
    if (getCardFromGrid(gridPoint)) {
        gridPoint.setX(gridPoint.x() + 1);
    }
    return mapFromGrid(gridPoint);
}
