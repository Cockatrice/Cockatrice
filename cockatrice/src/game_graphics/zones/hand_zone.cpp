#include "hand_zone.h"

#include "../../client/settings/cache_settings.h"
#include "../../interface/theme_manager.h"
#include "../board/card_drag_item.h"
#include "../board/card_item.h"
#include "../card_dimensions.h"
#include "../hand_layout_policy.h"

#include <QBrush>
#include <QList>
#include <QPainter>
#include <QPoint>
#include <QPointF>
#include <QRectF>
#include <QString>
#include <libcockatrice/game/player/player_actions.h>
#include <libcockatrice/game/player/player_info.h>
#include <libcockatrice/game/player/player_logic.h>
#include <libcockatrice/game/zones/card_zone_logic.h>
#include <libcockatrice/game/zones/hand_zone_logic.h>
#include <libcockatrice/settings/interface_settings.h>
#include <string>

class QGraphicsItem;

HandZone::HandZone(HandZoneLogic *_logic, int _zoneHeight, QGraphicsItem *parent)
    : SelectZone(_logic, parent), zoneHeight(_zoneHeight)
{
    connect(themeManager, &ThemeManager::themeChanged, this, &HandZone::updateBg);
    auto &interface = SettingsCache::instance().userInterface();
    connect(&interface, &InterfaceSettings::fanHandChanged, this, &HandZone::updateOrientation);
    connect(&interface, &InterfaceSettings::fanHandAngleChanged, this, &HandZone::updateOrientation);
    connect(&interface, &InterfaceSettings::fanHandOverlapChanged, this, &HandZone::updateOrientation);
    connect(&interface, &InterfaceSettings::floatingHandChanged, this, &HandZone::updateBg);
    connect(&interface, &InterfaceSettings::floatingHandOpacityChanged, this, &HandZone::updateBg);
    updateBg();
    setCacheMode(DeviceCoordinateCache);
}

void HandZone::updateBg()
{
    update();
}

void HandZone::handleDropEvent(const QList<CardDragItem *> &dragItems,
                               CardZoneLogic *startZone,
                               const QPoint &dropPoint)
{
    if (startZone == nullptr || startZone->getPlayer() == nullptr || dragItems.isEmpty()) {
        return;
    }

    QPoint point = dropPoint + scenePos().toPoint();
    int x = -1;
    if (SettingsCache::instance().userInterface().getHorizontalHand()) {
        for (x = 0; x < cardItems().size(); x++) {
            if (point.x() < cardItems().at(x)->scenePos().x()) {
                break;
            }
        }
    } else {
        bool sameZone = startZone == getLogic();
        x = calcDropIndexFromY(dropPoint.y(), !sameZone);
    }

    QList<CardMoveRequest> cards;
    cards.reserve(dragItems.size());
    for (const CardDragItem *item : dragItems) {
        cards.append(CardMoveRequest{item->getId()});
    }

    getLogic()->getPlayer()->getPlayerActions()->moveCards(startZone, getLogic(), x, -1, cards);
}

QRectF HandZone::boundingRect() const
{
    if (SettingsCache::instance().userInterface().getHorizontalHand()) {
        return QRectF(0, 0, width, CardDimensions::HEIGHT_F + 10);
    } else {
        return QRectF(0, 0, CardDimensions::WIDTH_F * 1.5, zoneHeight);
    }
}

void HandZone::paint(QPainter *painter, const QStyleOptionGraphicsItem * /*option*/, QWidget * /*widget*/)
{
    QBrush brush = themeManager->getExtraBgBrush(ThemeManager::Hand, getLogic()->getPlayer()->getZoneId());
    const auto &interface = SettingsCache::instance().userInterface();
    // The floating local hand fades its strip so the board stays readable under it; the
    // cards themselves are painted by their own items and stay opaque.
    const bool floating = interface.getHorizontalHand() && interface.getFloatingHand() &&
                          getLogic()->getPlayer()->getPlayerInfo().isLocal;
    if (floating) {
        painter->save();
        painter->setOpacity(interface.getFloatingHandOpacity() / 100.0);
        painter->fillRect(boundingRect(), brush);
        painter->restore();
    } else {
        painter->fillRect(boundingRect(), brush);
    }
}

void HandZone::reorganizeCards()
{
    if (!cardItems().isEmpty()) {
        const int cardCount = cardItems().size();
        if (SettingsCache::instance().userInterface().getHorizontalHand()) {
            // Only the local hand floats and fans; revealed opponent hands keep the row.
            const bool fanLocalHand = SettingsCache::instance().userInterface().getFanHand() &&
                                      getLogic()->getPlayer()->getPlayerInfo().isLocal;
            if (fanLocalHand) {
                const QRectF cardRect = cardItems().at(0)->boundingRect();
                const auto placements = HandLayoutPolicy::fanPlacements(
                    {.areaWidth = boundingRect().width(),
                     .areaHeight = boundingRect().height(),
                     .cardWidth = cardRect.width(),
                     .cardHeight = cardRect.height(),
                     .cardCount = cardCount,
                     .overlap = SettingsCache::instance().userInterface().getFanHandOverlap() / 100.0,
                     .maxAngle = static_cast<qreal>(SettingsCache::instance().userInterface().getFanHandAngle())});
                for (int i = 0; i < cardCount; i++) {
                    CardItem *c = cardItems().at(i);
                    c->setTransformOriginPoint(cardRect.width() / 2.0, cardRect.height() / 2.0);
                    c->setRotation(placements.at(i).rotation);
                    c->setPos(placements.at(i).pos);
                    c->setRealZValue(i);
                }
            } else {
                bool leftJustified = SettingsCache::instance().userInterface().getLeftJustified();
                qreal cardWidth = cardItems().at(0)->boundingRect().width();
                const auto positions = HandLayoutPolicy::horizontalPositions({.areaWidth = boundingRect().width(),
                                                                              .cardWidth = cardWidth,
                                                                              .cardCount = cardCount,
                                                                              .leftJustified = leftJustified});
                for (int i = 0; i < cardCount; i++) {
                    CardItem *c = cardItems().at(i);
                    c->setRotation(0);
                    c->setPos(positions.at(i));
                    c->setRealZValue(i);
                }
            }
        } else {
            // No clip container: hand cards should always be visible to the player.
            for (CardItem *c : cardItems()) {
                c->setRotation(0);
            }
            const auto params = buildStackParams();
            layoutCardsVertically(params);
        }
    }
    update();
}

void HandZone::sortHand(const QList<CardList::SortOption> &options)
{
    if (cardItems().isEmpty()) {
        return;
    }

    getLogic()->sortCards(options);
    reorganizeCards();
}

void HandZone::setWidth(qreal _width)
{
    if (SettingsCache::instance().userInterface().getHorizontalHand()) {
        prepareGeometryChange();
        width = _width;
        reorganizeCards();
    }
}

void HandZone::updateOrientation()
{
    prepareGeometryChange();
    reorganizeCards();
}
