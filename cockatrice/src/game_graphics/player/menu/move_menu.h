/**
 * @file move_menu.h
 * @ingroup GameMenusZones
 */
//! \todo Document this file.

#ifndef COCKATRICE_MOVE_MENU_H
#define COCKATRICE_MOVE_MENU_H
#include "card_action_catalog.h"

#include <QList>
#include <QMenu>
#include <qtmetamacros.h>

class PlayerGraphicsItem;

/// The "Move to" submenu, rendered from the shared card action catalog.
class MoveMenu : public QMenu
{
    Q_OBJECT

public:
    MoveMenu(PlayerGraphicsItem *player, QWidget *parent, const QList<CardActionRef> &refs);

private:
    void perform(const CardActionRef &ref);

    PlayerGraphicsItem *player;
};

#endif // COCKATRICE_MOVE_MENU_H
