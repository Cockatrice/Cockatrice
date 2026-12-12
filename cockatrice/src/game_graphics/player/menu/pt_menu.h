/**
 * @file pt_menu.h
 * @ingroup GameMenusCards
 */
//! \todo Document this file.

#ifndef COCKATRICE_PT_MENU_H
#define COCKATRICE_PT_MENU_H
#include "card_action_catalog.h"

#include <QList>
#include <QMenu>
#include <qtmetamacros.h>

class PlayerGraphicsItem;

/// The "Power / toughness" submenu, rendered from the shared card action catalog.
class PtMenu : public QMenu
{
    Q_OBJECT

public:
    PtMenu(PlayerGraphicsItem *player, QWidget *parent, const QList<CardActionRef> &refs);

private:
    void perform(const CardActionRef &ref);

    PlayerGraphicsItem *player;
};

#endif // COCKATRICE_PT_MENU_H
