#include "pt_menu.h"

#include "../../../client/settings/cache_settings.h"
#include "../../../client/settings/shortcuts_settings.h"
#include "../../game_scene.h"
#include "../player_graphics_item.h"

#include <QAction>
#include <QInputDialog>
#include <libcockatrice/game/player/player_actions.h>
#include <libcockatrice/game/player/player_logic.h>

PtMenu::PtMenu(PlayerGraphicsItem *player, QWidget *parent) : QMenu(tr("Combat stats"), parent)
{
    PlayerActions *playerActions = player->getLogic()->getPlayerActions();

    aIncP = new QAction(this);
    connect(aIncP, &QAction::triggered, playerActions,
            [player, playerActions] { playerActions->actIncP(player->getGameScene()->selectedCardStates()); });
    aDecP = new QAction(this);
    connect(aDecP, &QAction::triggered, playerActions,
            [player, playerActions] { playerActions->actDecP(player->getGameScene()->selectedCardStates()); });
    aIncT = new QAction(this);
    connect(aIncT, &QAction::triggered, playerActions,
            [player, playerActions] { playerActions->actIncT(player->getGameScene()->selectedCardStates()); });
    aDecT = new QAction(this);
    connect(aDecT, &QAction::triggered, playerActions,
            [player, playerActions] { playerActions->actDecT(player->getGameScene()->selectedCardStates()); });
    aIncPT = new QAction(this);
    connect(aIncPT, &QAction::triggered, playerActions,
            [player, playerActions] { playerActions->actIncPT(player->getGameScene()->selectedCardStates()); });
    aDecPT = new QAction(this);
    connect(aDecPT, &QAction::triggered, playerActions,
            [player, playerActions] { playerActions->actDecPT(player->getGameScene()->selectedCardStates()); });
    aFlowP = new QAction(this);
    connect(aFlowP, &QAction::triggered, playerActions,
            [player, playerActions] { playerActions->actFlowP(player->getGameScene()->selectedCardStates()); });
    aFlowT = new QAction(this);
    connect(aFlowT, &QAction::triggered, playerActions,
            [player, playerActions] { playerActions->actFlowT(player->getGameScene()->selectedCardStates()); });
    aSetPT = new QAction(this);
    connect(aSetPT, &QAction::triggered, playerActions, [player, playerActions] {
        playerActions->actRequestSetPTDialog(player->getGameScene()->selectedCardStates());
    });
    aResetPT = new QAction(this);
    connect(aResetPT, &QAction::triggered, playerActions,
            [player, playerActions] { playerActions->actResetPT(player->getGameScene()->selectedCardStates()); });
    aDamage = new QAction(this);
    connect(aDamage, &QAction::triggered, this, [this, player, playerActions] {
        bool accepted = false;
        const int damage = QInputDialog::getInt(this, tr("Deal damage"), tr("Damage to subtract from Health:"),
                                                 1, 1, 9999, 1, &accepted);
        if (accepted) {
            playerActions->actDamage(player->getGameScene()->selectedCardStates(), damage);
        }
    });

    addAction(aIncP);
    addAction(aDecP);
    addSeparator();
    addAction(aIncT);
    addAction(aDecT);
    addSeparator();
    addAction(aIncPT);
    addAction(aDecPT);
    addAction(aDamage);
    addSeparator();
    addAction(aSetPT);
    addAction(aResetPT);

    setShortcutsActive();

    retranslateUi();
}

void PtMenu::retranslateUi()
{
    aIncP->setText(tr("&Increase attack"));
    aDecP->setText(tr("&Decrease attack"));
    aIncT->setText(tr("I&ncrease armour"));
    aDecT->setText(tr("D&ecrease armour"));
    aIncPT->setText(tr("&Heal 1 Health"));
    aDecPT->setText(tr("&Deal 1 damage"));
    aDamage->setText(tr("Deal damage..."));
    aSetPT->setText(tr("Set attack / armour / health..."));
    aResetPT->setText(tr("Reset attack / armour / health"));
}

void PtMenu::setShortcutsActive()
{
    ShortcutsSettings &shortcuts = SettingsCache::instance().shortcuts();

    aIncP->setShortcuts(shortcuts.getShortcut("Player/aIncP"));
    aDecP->setShortcuts(shortcuts.getShortcut("Player/aDecP"));
    aIncT->setShortcuts(shortcuts.getShortcut("Player/aIncT"));
    aDecT->setShortcuts(shortcuts.getShortcut("Player/aDecT"));
    aIncPT->setShortcuts(shortcuts.getShortcut("Player/aIncPT"));
    aDecPT->setShortcuts(shortcuts.getShortcut("Player/aDecPT"));
    aFlowP->setShortcuts(shortcuts.getShortcut("Player/aFlowP"));
    aFlowT->setShortcuts(shortcuts.getShortcut("Player/aFlowT"));
    aSetPT->setShortcuts(shortcuts.getShortcut("Player/aSetPT"));
    aResetPT->setShortcuts(shortcuts.getShortcut("Player/aResetPT"));
}
