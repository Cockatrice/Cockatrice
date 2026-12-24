/**
 * @file move_menu.h
 * @ingroup GameMenusCards
 * @brief The "Move to" submenu, rendered from the shared card action catalog.
 */

#ifndef COCKATRICE_MOVE_MENU_H
#define COCKATRICE_MOVE_MENU_H

#include "card_action_catalog.h"

#include <QList>
#include <QMenu>
#include <qtmetamacros.h>

class PlayerGraphicsItem;

class MoveMenu : public QMenu
{
    Q_OBJECT

public:
    MoveMenu(PlayerGraphicsItem *player, QWidget *parent, const QList<card_actions::CardActionRef> &refs);

private:
    PlayerGraphicsItem *player;
};

#endif // COCKATRICE_MOVE_MENU_H
