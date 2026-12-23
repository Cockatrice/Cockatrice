#include "card_zone.h"

#include "../board/abstract_graphics_item.h"
#include "../board/card_item.h"

#include <QAction>
#include <QGraphicsSceneMouseEvent>
#include <QMenu>
#include <libcockatrice/game/board/card_list.h>
#include <libcockatrice/game/zones/card_zone_logic.h>
#include <qnamespace.h>

class QGraphicsItem;
class QPoint;
class QPointF;

CardZone::CardZone(CardZoneLogic *_logic, QGraphicsItem *parent)
    : AbstractGraphicsItem(parent), menu(nullptr), doubleClickAction(nullptr), logic(_logic)
{
    connect(logic, &CardZoneLogic::retranslateUi, this, &CardZone::retranslateUi);
    // Invalidation is connected before any consumer so a handler that reads cardItems()
    // during the same signal emission always sees a stale flag and rebuilds.
    connect(logic, &CardZoneLogic::cardAdded, this, &CardZone::invalidateItems);
    connect(logic, &CardZoneLogic::cardCountChanged, this, &CardZone::invalidateItems);
    connect(logic, &CardZoneLogic::reorganizeCards, this, &CardZone::invalidateItems);
    connect(logic, &CardZoneLogic::cardAdded, this, &CardZone::onCardAdded);
    connect(logic, &CardZoneLogic::createCardRequested, this, &CardZone::onCreateCardRequested);
    connect(logic, &CardZoneLogic::setGraphicsVisibility, this, [this](bool v) { this->setVisible(v); });
    connect(logic, &CardZoneLogic::updateGraphics, this, [this]() { update(); });
    connect(logic, &CardZoneLogic::reorganizeCards, this, &CardZone::reorganizeCards);
}

void CardZone::invalidateItems()
{
    itemsDirty = true;
}

const QList<CardItem *> &CardZone::cardItems() const
{
    if (itemsDirty) {
        items.clear();
        for (auto *cardState : getLogic()->getCards()) {
            if (auto *cardItem = qobject_cast<CardItem *>(cardState->parent())) {
                items.append(cardItem);
            }
        }
        itemsDirty = false;
    }
    return items;
}

void CardZone::onCardAdded(CardState *addedCard)
{
    auto *addedItem = addedCard == nullptr ? nullptr : qobject_cast<CardItem *>(addedCard->parent());
    if (addedItem == nullptr) {
        return;
    }
    addedItem->setParentItem(this);
    // A card leaving a fanned hand keeps its item rotation unless reset here; tap uses
    // setTransform(), so this does not disturb a tapped card.
    addedItem->setRotation(0);
    addedItem->setVisible(true);
    addedItem->update();
}

void CardZone::onCreateCardRequested(const ServerInfo_Card &cardInfo, bool reorganize)
{
    CardRef cardRef = {QString::fromStdString(cardInfo.name()), QString::fromStdString(cardInfo.provider_id())};
    auto *card = new CardItem(getLogic()->getPlayer(), nullptr, cardRef, cardInfo.id());
    card->processCardInfo(cardInfo);
    getLogic()->addCard(card->getState(), reorganize, cardInfo.x(), cardInfo.y());
}

void CardZone::retranslateUi()
{
    for (auto *card : cardItems()) {
        card->retranslateUi();
    }
}

void CardZone::mouseDoubleClickEvent(QGraphicsSceneMouseEvent * /*event*/)
{
    if (doubleClickAction) {
        doubleClickAction->trigger();
    }
}

bool CardZone::showContextMenu(const QPoint &screenPos)
{
    if (menu) {
        menu->popup(screenPos);
        return true;
    }
    return false;
}

void CardZone::mousePressEvent(QGraphicsSceneMouseEvent *event)
{
    if (event->button() == Qt::RightButton) {
        if (showContextMenu(event->screenPos())) {
            event->accept();
        } else {
            event->ignore();
        }
    } else {
        event->ignore();
    }
}

QPointF CardZone::closestGridPoint(const QPointF &point)
{
    return point;
}
