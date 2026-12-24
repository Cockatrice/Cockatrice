/**
 * @file hand_menu.h
 * @ingroup GameMenusZones
 */
//! \todo Document this file.

#ifndef COCKATRICE_HAND_MENU_H
#define COCKATRICE_HAND_MENU_H

#include "../../../interface/widgets/menus/tearoff_menu.h"
#include "abstract_player_component.h"

#include <qtmetamacros.h>

class PlayerGraphicsItem;
class QAction;
class QMenu;
class QWidget;

class HandMenu : public TearOffMenu, public AbstractPlayerComponent
{
    Q_OBJECT

public:
    HandMenu(PlayerGraphicsItem *player, QWidget *parent = nullptr);

    QMenu *revealHandMenu() const
    {
        return mRevealHand;
    }
    QMenu *revealRandomHandCardMenu() const
    {
        return mRevealRandomHandCard;
    }

    void retranslateUi() override;
    void setShortcutsActive() override;
    void setShortcutsInactive() override;

private slots:
    void onMoveRandomCardsTriggered();
    void populateRevealHandMenuWithActivePlayers();
    void populateRevealRandomHandCardMenuWithActivePlayers();
    void onRevealHandTriggered();
    void onRevealRandomHandCardTriggered();
    void populateRevealRandomHandCardsMenuWithActivePlayers();
    void onRevealRandomHandCardsTriggered();

private:
    QWidget *dialogParent() const;
    PlayerGraphicsItem *player;

    QAction *aViewHand = nullptr;
    QAction *aMulligan = nullptr;
    QAction *aMulliganSame = nullptr;
    QAction *aMulliganMinusOne = nullptr;

    QMenu *mSortHand = nullptr;
    QAction *aSortHandByName = nullptr;
    QAction *aSortHandByType = nullptr;
    QAction *aSortHandByManaValue = nullptr;

    QMenu *mRevealHand = nullptr;
    QAction *aRevealHandToAll = nullptr;

    QMenu *mRevealRandomHandCard = nullptr;
    QAction *aRevealRandomHandCardToAll = nullptr;

    QMenu *mRevealRandomHandCards = nullptr;
    QAction *aRevealRandomHandCardsToAll = nullptr;

    QMenu *mMoveRandomCardsMenu = nullptr;
    QAction *aMoveRandomCardsToTopLibrary = nullptr;
    QAction *aMoveRandomCardsToBottomLibrary = nullptr;
    QAction *aMoveRandomCardsToGrave = nullptr;
    QAction *aMoveRandomCardsToRfg = nullptr;

    QMenu *mMoveHandMenu = nullptr;
    QAction *aMoveHandToTopLibrary = nullptr;
    QAction *aMoveHandToBottomLibrary = nullptr;
    QAction *aMoveHandToGrave = nullptr;
    QAction *aMoveHandToRfg = nullptr;
};

#endif // COCKATRICE_HAND_MENU_H
