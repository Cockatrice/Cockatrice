#include "move_menu.h"

#include "../../../client/settings/cache_settings.h"
#include "../../../client/settings/shortcuts_settings.h"
#include "../../game_scene.h"
#include "../player_graphics_item.h"

#include <QAction>
#include <libcockatrice/game/player/card_menu_action_type.h>
#include <libcockatrice/game/player/player_actions.h>
#include <libcockatrice/game/player/player_logic.h>

MoveMenu::MoveMenu(PlayerGraphicsItem *_player, QWidget *parent, const QList<CardActionRef> &refs)
    : QMenu(tr("Move to"), parent), player(_player)
{
    bool needSeparator = false;
    for (const CardActionRef &ref : refs) {
        if (needSeparator) {
            addSeparator();
        }
        QAction *action = addAction(cardActionLabel(ref, CardActionContext(), CardActionLabelStyle::Menu));
        const QString shortcut = cardActionShortcutKey(ref);
        if (!shortcut.isEmpty()) {
            action->setShortcuts(SettingsCache::instance().shortcuts().getShortcut(shortcut));
        }
        connect(action, &QAction::triggered, this, [this, ref] { perform(ref); });
        // Library moves stay one block; every zone move gets its own, as before.
        needSeparator = ref.id != CardActionId::MoveToTopLibrary && ref.id != CardActionId::MoveToXFromTop;
    }
}

void MoveMenu::perform(const CardActionRef &ref)
{
    PlayerActions *actions = player->getLogic()->getPlayerActions();
    auto selection = [this] { return player->getGameScene()->selectedCardStates(); };

    switch (ref.id) {
        case CardActionId::MoveToTopLibrary:
            actions->cardMenuAction(selection(), cmMoveToTopLibrary);
            break;
        case CardActionId::MoveToXFromTop:
            actions->actRequestMoveCardXCardsFromTopDialog();
            break;
        case CardActionId::MoveToBottomLibrary:
            actions->cardMenuAction(selection(), cmMoveToBottomLibrary);
            break;
        case CardActionId::MoveToTable:
            actions->cardMenuAction(selection(), cmMoveToTable);
            break;
        case CardActionId::MoveToHand:
            actions->cardMenuAction(selection(), cmMoveToHand);
            break;
        case CardActionId::MoveToGraveyard:
            actions->cardMenuAction(selection(), cmMoveToGraveyard);
            break;
        case CardActionId::MoveToExile:
            actions->cardMenuAction(selection(), cmMoveToExile);
            break;
        default:
            // The catalog only puts move actions in this menu; anything else is a caller bug.
            Q_UNREACHABLE();
    }
}
