/**
 * @file card_menu.h
 * @ingroup GameMenusCards
 * @brief Card right-click menu rendered from the shared card action catalog.
 */

#ifndef COCKATRICE_CARD_MENU_H
#define COCKATRICE_CARD_MENU_H

#include "card_action_catalog.h"

#include <QHash>
#include <QList>
#include <QMenu>
#include <QPair>
#include <QString>
#include <qtmetamacros.h>

class CardItem;
class PlayerGraphicsItem;
class PlayerLogic;
class QAction;
struct CardRef;

class CardMenu : public QMenu
{
    Q_OBJECT

signals:
    void cardInfoRequested(const CardRef &cardRef);

public:
    explicit CardMenu(PlayerGraphicsItem *player, CardItem *card, bool shortcutsActive);
    void removePlayer(PlayerLogic *playerToRemove);

private:
    void buildMenu();
    void addMoveMenu(const QList<card_actions::CardActionRef> &refs);
    void addPowerMenu(const QList<card_actions::CardActionRef> &refs);
    void addCounterMenu(const QList<card_actions::CardActionRef> &refs);
    void addRevealMenu(const QList<card_actions::CardActionRef> &refs);
    void addRelatedViewMenu(const QList<card_actions::CardActionRef> &refs);
    QAction *actionFor(const card_actions::CardActionRef &ref);
    void performAction(const card_actions::CardActionRef &ref);

    PlayerGraphicsItem *player;
    CardItem *card;
    QList<QPair<QString, int>> playersInfo;
    bool shortcutsActive;
    card_actions::CardActionContext context;
    QHash<quint64, QAction *> actions;
};

#endif // COCKATRICE_CARD_MENU_H
