#include "pt_menu.h"

#include "../../../client/settings/cache_settings.h"
#include "../../../client/settings/shortcuts_settings.h"
#include "../../game_scene.h"
#include "../player_graphics_item.h"

#include <QAction>
#include <libcockatrice/game/player/player_actions.h>
#include <libcockatrice/game/player/player_logic.h>

namespace
{
bool endsBlock(CardActionId id)
{
    return id == CardActionId::PtFlowPowerToToughness || id == CardActionId::PtFlowToughnessToPower ||
           id == CardActionId::PtDecreaseBoth;
}
} // namespace

PtMenu::PtMenu(PlayerGraphicsItem *_player, QWidget *parent, const QList<CardActionRef> &refs)
    : QMenu(tr("Power / toughness"), parent), player(_player)
{
    bool hasPrevious = false;
    CardActionId previous = CardActionId::PtIncreasePower;
    for (const CardActionRef &ref : refs) {
        if (hasPrevious && endsBlock(previous)) {
            addSeparator();
        }
        QAction *action = addAction(cardActionLabel(ref, CardActionContext(), CardActionLabelStyle::Menu));
        const QString shortcut = cardActionShortcutKey(ref);
        if (!shortcut.isEmpty()) {
            action->setShortcuts(SettingsCache::instance().shortcuts().getShortcut(shortcut));
        }
        connect(action, &QAction::triggered, this, [this, ref] { perform(ref); });
        previous = ref.id;
        hasPrevious = true;
    }
}

void PtMenu::perform(const CardActionRef &ref)
{
    PlayerActions *actions = player->getLogic()->getPlayerActions();
    auto selection = [this] { return player->getGameScene()->selectedCardStates(); };

    switch (ref.id) {
        case CardActionId::PtIncreasePower:
            actions->actIncP(selection());
            break;
        case CardActionId::PtDecreasePower:
            actions->actDecP(selection());
            break;
        case CardActionId::PtIncreaseToughness:
            actions->actIncT(selection());
            break;
        case CardActionId::PtDecreaseToughness:
            actions->actDecT(selection());
            break;
        case CardActionId::PtIncreaseBoth:
            actions->actIncPT(selection());
            break;
        case CardActionId::PtDecreaseBoth:
            actions->actDecPT(selection());
            break;
        case CardActionId::PtFlowPowerToToughness:
            actions->actFlowP(selection());
            break;
        case CardActionId::PtFlowToughnessToPower:
            actions->actFlowT(selection());
            break;
        case CardActionId::PtSet:
            actions->actRequestSetPTDialog(selection());
            break;
        case CardActionId::PtReset:
            actions->actResetPT(selection());
            break;
        default:
            // The catalog only puts power/toughness actions in this menu.
            Q_UNREACHABLE();
    }
}
