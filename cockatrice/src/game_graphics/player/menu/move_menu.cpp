#include "move_menu.h"

#include "../../../client/settings/cache_settings.h"
#include "../../../client/settings/shortcuts_settings.h"
#include "../../game_scene.h"
#include "../player_graphics_item.h"
#include "card_action_executor.h"

#include <QAction>

using namespace card_actions;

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
        connect(action, &QAction::triggered, this, [this, ref] {
            GameScene *gameScene = player->getGameScene();
            const QList<CardState *> selection =
                gameScene ? gameScene->selectedCardStates() : QList<CardState *>{};
            performCardAction(ref, CardActionContext(), player, nullptr, selection);
        });
        // Library moves stay one block; every zone move gets its own, as before.
        needSeparator = ref.id != CardActionId::MoveToTopLibrary && ref.id != CardActionId::MoveToXFromTop;
    }
}
