/**
 * @file pt_menu.h
 * @ingroup GameMenusCards
 * @brief The "Power / toughness" submenu, rendered from the shared card action catalog.
 */

#ifndef COCKATRICE_PT_MENU_H
#define COCKATRICE_PT_MENU_H

#include "card_action_catalog.h"

#include <QList>
#include <QMenu>
#include <qtmetamacros.h>

class PlayerGraphicsItem;

class PtMenu : public QMenu
{
    Q_OBJECT

public:
    PtMenu(PlayerGraphicsItem *player, QWidget *parent, const QList<card_actions::CardActionRef> &refs);

private:
    PlayerGraphicsItem *player;
};

#endif // COCKATRICE_PT_MENU_H
