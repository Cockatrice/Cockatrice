#include "pt_menu.h"

#include "../../../client/settings/cache_settings.h"
#include "../../../client/settings/shortcuts_settings.h"
#include "../../game_scene.h"
#include "../player_graphics_item.h"
#include "card_action_executor.h"

#include <QAction>

using namespace card_actions;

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
        connect(action, &QAction::triggered, this, [this, ref] {
            GameScene *gameScene = player->getGameScene();
            const QList<CardState *> selection =
                gameScene ? gameScene->selectedCardStates() : QList<CardState *>{};
            performCardAction(ref, CardActionContext(), player, nullptr, selection);
        });
        previous = ref.id;
        hasPrevious = true;
    }
}
