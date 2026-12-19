#include "player_graphics_item.h"

#include "../../client/settings/cache_settings.h"
#include "../board/abstract_counter.h"
#include "../board/counter_general.h"
#include "../card_dimensions.h"
#include "../hand_counter.h"
#include "../zones/hand_zone.h"
#include "../zones/pile_zone.h"
#include "../zones/stack_zone.h"
#include "../zones/table_zone.h"
#include "libcockatrice/game/player/player_actions.h"
#include "libcockatrice/game/player/player_info.h"
#include "libcockatrice/game/player/player_logic.h"
#include "libcockatrice/game/zones/card_zone_logic.h"
#include "libcockatrice/game/zones/hand_zone_logic.h"
#include "libcockatrice/game/zones/pile_zone_logic.h"
#include "libcockatrice/game/zones/stack_zone_logic.h"
#include "libcockatrice/game/zones/table_zone_logic.h"
#include "libcockatrice/settings/interface_settings.h"
#include "menu/player_menu.h"
#include "player_area.h"
#include "player_board_layout.h"
#include "player_dialogs.h"
#include "player_playmat.h"
#include "player_target.h"

#include <QList>
#include <QMapIterator>
#include <QMenu>
#include <QPainter>
#include <QPoint>
#include <QPointF>
#include <QRect>
#include <QSharedPointer>
#include <QTransform>
#include <QtGlobal>
#include <libcockatrice/game/board/counter_state.h>
#include <qnamespace.h>
#include <qnumeric.h>

PlayerGraphicsItem::PlayerGraphicsItem(PlayerLogic *_player) : player(_player)
{
    playmat = new PlayerPlaymat(player, this);

    connect(&SettingsCache::instance().userInterface(), &InterfaceSettings::horizontalHandChanged, this,
            &PlayerGraphicsItem::rearrangeZones);
    connect(&SettingsCache::instance().userInterface(), &InterfaceSettings::handJustificationChanged, this,
            &PlayerGraphicsItem::rearrangeZones);
    connect(player, &PlayerLogic::rearrangeCounters, this, &PlayerGraphicsItem::rearrangeCounters);
    connect(player, &PlayerLogic::activeChanged, this, &PlayerGraphicsItem::onPlayerActiveChanged);
    connect(player, &PlayerLogic::concededChanged, this, [this](int, bool c) { setVisible(!c); });
    connect(player, &PlayerLogic::zoneIdChanged, this, [this](int id) { playerArea->setPlayerZoneId(id); });

    connect(player, &PlayerLogic::counterAdded, this, &PlayerGraphicsItem::onCounterAdded);
    connect(player, &PlayerLogic::counterRemoved, this, &PlayerGraphicsItem::onCounterRemoved);
    connect(player, &PlayerLogic::deckChanged, playmat, &PlayerPlaymat::refresh);
    connect(player, &PlayerLogic::playmatChanged, playmat, &PlayerPlaymat::refresh);
    connect(&SettingsCache::instance().userInterface(), &InterfaceSettings::playmatVisibilityChanged, playmat,
            [this](int) { playmat->refresh(); });
    connect(playmat, &PlayerPlaymat::playmatChanged, this, &PlayerGraphicsItem::playmatChanged);
    connect(playmat, &PlayerPlaymat::paintRequested, this, [this]() { update(); });

    playerMenu = new PlayerMenu(this);

    connect(playerMenu, &PlayerMenu::shortcutsActivated, this, [this]() {
        for (auto *ctr : counterWidgets) {
            ctr->setShortcutsActive();
        }
    });
    connect(playerMenu, &PlayerMenu::shortcutsDeactivated, this, [this]() {
        for (auto *ctr : counterWidgets) {
            ctr->setShortcutsInactive();
        }
    });
    connect(playerMenu, &PlayerMenu::retranslateRequested, this, [this]() {
        for (auto *ctr : counterWidgets) {
            ctr->retranslateUi();
        }
    });

    playerDialogs = new PlayerDialogs(this, player->getPlayerActions());

    connect(playerDialogs, &PlayerDialogs::requestDialogSemaphore, player, &PlayerLogic::setDialogSemaphore);

    playerArea = new PlayerArea(this);

    playerTarget = new PlayerTarget(player, playerArea);
    playerTarget->setPos(PlayerBoardLayout::avatarPosition(playerTarget->boundingRect().width()));

    initializeZones();

    connect(player, &PlayerLogic::addViewCustomZoneActionToCustomZoneMenu, this,
            &PlayerGraphicsItem::onCustomZoneAdded);

    playerMenu->setMenusForGraphicItems();

    connect(tableZoneGraphicsItem, &TableZone::sizeChanged, this, &PlayerGraphicsItem::updateBoundingRect);

    connect(this, &PlayerGraphicsItem::playmatChanged, tableZoneGraphicsItem, &TableZone::onPlaymatChanged);
    connect(this, &PlayerGraphicsItem::playmatChanged, stackZoneGraphicsItem, &StackZone::onPlaymatChanged);

    updateBoundingRect();

    rearrangeZones();
    retranslateUi();
}

void PlayerGraphicsItem::retranslateUi()
{
    playerMenu->retranslateUi();

    QMapIterator<QString, CardZoneLogic *> zoneIterator(player->getZones());
    while (zoneIterator.hasNext()) {
        emit zoneIterator.next().value()->retranslateUi();
    }
}

void PlayerGraphicsItem::onPlayerActiveChanged(bool _active)
{
    tableZoneGraphicsItem->setActive(_active);
}

void PlayerGraphicsItem::initializeZones()
{
    deckZoneGraphicsItem = new PileZone(player->getDeckZone(), this);

    sideboardGraphicsItem = new PileZone(player->getSideboardZone(), this);
    player->getSideboardZone()->setGraphicsVisibility(false);

    auto *handCounter = new HandCounter(playerArea);

    const auto piles = PlayerBoardLayout::pilePositions(playerTarget->boundingRect().height(),
                                                        deckZoneGraphicsItem->boundingRect().width(),
                                                        handCounter->boundingRect().height());

    deckZoneGraphicsItem->setPos(piles.deckBase);
    handCounter->setPos(piles.handCounter);

    graveyardZoneGraphicsItem = new PileZone(player->getGraveZone(), this);
    graveyardZoneGraphicsItem->setPos(piles.graveyard);

    rfgZoneGraphicsItem = new PileZone(player->getRfgZone(), this);
    rfgZoneGraphicsItem->setPos(piles.exile);

    tableZoneGraphicsItem = new TableZone(player->getTableZone(), mirrored, this);
    connect(this, &PlayerGraphicsItem::mirroredChanged, tableZoneGraphicsItem, &TableZone::setMirrored);

    stackZoneGraphicsItem =
        new StackZone(player->getStackZone(), static_cast<int>(tableZoneGraphicsItem->boundingRect().height()), this);

    handZoneGraphicsItem =
        new HandZone(player->getHandZone(), static_cast<int>(tableZoneGraphicsItem->boundingRect().height()));
    connect(player->getPlayerActions(), &PlayerActions::requestSortHand, handZoneGraphicsItem, &HandZone::sortHand);

    connect(handZoneGraphicsItem->getLogic(), &HandZoneLogic::cardCountChanged, handCounter,
            &HandCounter::updateNumber);
    connect(handCounter, &HandCounter::showContextMenu, handZoneGraphicsItem, &HandZone::showContextMenu);

    zoneGraphicsItems.insert(player->getDeckZone()->getName(), deckZoneGraphicsItem);
    zoneGraphicsItems.insert(player->getGraveZone()->getName(), graveyardZoneGraphicsItem);
    zoneGraphicsItems.insert(player->getRfgZone()->getName(), rfgZoneGraphicsItem);
    zoneGraphicsItems.insert(player->getSideboardZone()->getName(), sideboardGraphicsItem);
    zoneGraphicsItems.insert(player->getTableZone()->getName(), tableZoneGraphicsItem);
    zoneGraphicsItems.insert(player->getStackZone()->getName(), stackZoneGraphicsItem);
    zoneGraphicsItems.insert(player->getHandZone()->getName(), handZoneGraphicsItem);
}

void PlayerGraphicsItem::onCustomZoneAdded(QString customZoneName)
{
    // Custom zones have no board view, but their cards still need a graphics owner.
    // Without one, PileZone::onCardAdded never runs and cards moved from the table
    // or hand into a custom zone stay drawn at their old spot. Give them a hidden
    // pile zone so added cards are reparented to (0, 0) and hidden.
    CardZoneLogic *logic = player->getZone(customZoneName);
    if (auto *pileLogic = qobject_cast<PileZoneLogic *>(logic)) {
        auto *hiddenZone = new PileZone(pileLogic, this);
        hiddenZone->setVisible(false);
        hiddenZone->setPos(0, 0);
        zoneGraphicsItems.insert(customZoneName, hiddenZone);
        // Hide any cards that arrived before the graphics item existed.
        for (CardState *state : pileLogic->getCards()) {
            hiddenZone->onCardAdded(state);
        }
        return;
    }
    zoneGraphicsItems.insert(customZoneName, nullptr); // Custom zone view goes here, if we ever implement it.
}

QRectF PlayerGraphicsItem::boundingRect() const
{
    return bRect;
}

qreal PlayerGraphicsItem::getMinimumWidth() const
{
    qreal result = tableZoneGraphicsItem->getMinimumWidth() + CardDimensions::HEIGHT_F + 15 +
                   PlayerBoardLayout::counterAreaWidth + stackZoneGraphicsItem->boundingRect().width();
    if (!SettingsCache::instance().userInterface().getHorizontalHand()) {
        result += handZoneGraphicsItem->boundingRect().width();
    }
    return result;
}

void PlayerGraphicsItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *, QWidget *)
{
    if (!playmat->hasArt()) {
        return;
    }
    playmat->paint(painter, PlayerBoardLayout::playmatArea(
                                stackZoneGraphicsItem->pos(), stackZoneGraphicsItem->boundingRect().size(),
                                tableZoneGraphicsItem->pos(), tableZoneGraphicsItem->boundingRect().size()));
}

void PlayerGraphicsItem::processSceneSizeChange(int newPlayerWidth)
{
    // Extend table (and hand, if horizontal) to accommodate the new player width.
    qreal tableWidth = newPlayerWidth - CardDimensions::HEIGHT_F - 15 - PlayerBoardLayout::counterAreaWidth -
                       stackZoneGraphicsItem->boundingRect().width();
    if (!SettingsCache::instance().userInterface().getHorizontalHand()) {
        tableWidth -= handZoneGraphicsItem->boundingRect().width();
    }

    tableZoneGraphicsItem->setWidth(tableWidth);
    handZoneGraphicsItem->setWidth(tableWidth + stackZoneGraphicsItem->boundingRect().width());
}

void PlayerGraphicsItem::setMirrored(bool _mirrored)
{
    if (mirrored != _mirrored) {
        mirrored = _mirrored;
        emit mirroredChanged(mirrored);
        rearrangeZones();
    }
}

void PlayerGraphicsItem::onCounterAdded(CounterState *state)
{
    AbstractCounter *widget;
    if (state->getName() == "life") {
        widget = playerTarget->addCounter(state);
        connect(state, &CounterState::valueChanged, this, [this](int oldValue, int newValue, bool skipDamageAnimation) {
            if (newValue < oldValue && !skipDamageAnimation) {
                tableZoneGraphicsItem->triggerDamageShimmer();
            }
        });
    } else {
        widget = new GeneralCounter(state, player, true, this);
    }
    counterWidgets.insert(state->getId(), widget);

    if (playerMenu->getCountersMenu() && widget->getMenu()) {
        playerMenu->getCountersMenu()->addMenu(widget->getMenu());
    }

    if (playerMenu->getShortcutsActive()) {
        widget->setShortcutsActive();
    }

    rearrangeCounters();
}

void PlayerGraphicsItem::onCounterRemoved(int counterId)
{
    auto *widget = counterWidgets.take(counterId);
    if (!widget) {
        return;
    }
    if (playerMenu->getCountersMenu() && widget->getMenu()) {
        playerMenu->getCountersMenu()->removeAction(widget->getMenu()->menuAction());
    }
    widget->delCounter();
    rearrangeCounters();
}

void PlayerGraphicsItem::rearrangeCounters()
{
    QList<AbstractCounter *> shownCounters;
    QList<QSizeF> counterSizes;
    for (auto *ctr : counterWidgets.values()) {
        if (!ctr->getShownInCounterArea()) {
            continue;
        }
        shownCounters.append(ctr);
        counterSizes.append(ctr->boundingRect().size());
    }

    const auto positions = PlayerBoardLayout::counterColumnPositions(counterSizes, boundingRect().y() + 80);
    for (int i = 0; i < shownCounters.size(); ++i) {
        shownCounters.at(i)->setPos(positions.at(i));
    }
}

void PlayerGraphicsItem::rearrangeZones()
{
    const bool horizontalHand = SettingsCache::instance().userInterface().getHorizontalHand();
    const bool handContentsKnown = player->getHandZone()->contentsKnown();

    const auto zonePos = PlayerBoardLayout::zonePositions(
        horizontalHand, mirrored, handContentsKnown, stackZoneGraphicsItem->boundingRect().width(),
        handZoneGraphicsItem->boundingRect().width(), handZoneGraphicsItem->boundingRect().height(),
        tableZoneGraphicsItem->boundingRect().height());
    handVisible = zonePos.handVisible;

    if (horizontalHand) {
        if (mirrored) {
            if (handContentsKnown) {
                handZoneGraphicsItem->setPos(zonePos.hand);
            }
            stackZoneGraphicsItem->setPos(zonePos.stack);
            tableZoneGraphicsItem->setPos(zonePos.table);
        } else {
            stackZoneGraphicsItem->setPos(zonePos.stack);
            tableZoneGraphicsItem->setPos(zonePos.table);
            if (handContentsKnown) {
                handZoneGraphicsItem->setPos(zonePos.hand);
            }
        }
        handZoneGraphicsItem->setWidth(tableZoneGraphicsItem->getWidth() +
                                       stackZoneGraphicsItem->boundingRect().width());
    } else {
        handZoneGraphicsItem->setPos(zonePos.hand);
        stackZoneGraphicsItem->setPos(zonePos.stack);
        tableZoneGraphicsItem->setPos(zonePos.table);
    }
    handZoneGraphicsItem->setVisible(handVisible);
    handZoneGraphicsItem->updateOrientation();
    tableZoneGraphicsItem->reorganizeCards();
    updateBoundingRect();
    rearrangeCounters();
}

void PlayerGraphicsItem::updateBoundingRect()
{
    prepareGeometryChange();
    qreal width = CardDimensions::HEIGHT_F + 15 + PlayerBoardLayout::counterAreaWidth +
                  stackZoneGraphicsItem->boundingRect().width();
    if (SettingsCache::instance().userInterface().getHorizontalHand()) {
        qreal handHeight = handVisible ? handZoneGraphicsItem->boundingRect().height() : 0;
        bRect = QRectF(0, 0, width + tableZoneGraphicsItem->boundingRect().width(),
                       tableZoneGraphicsItem->boundingRect().height() + handHeight);
    } else {
        bRect = QRectF(
            0, 0, width + handZoneGraphicsItem->boundingRect().width() + tableZoneGraphicsItem->boundingRect().width(),
            tableZoneGraphicsItem->boundingRect().height());
    }
    playerArea->setSize(CardDimensions::HEIGHT_F + PlayerBoardLayout::counterAreaWidth + 15, bRect.height());

    emit sizeChanged();
}
