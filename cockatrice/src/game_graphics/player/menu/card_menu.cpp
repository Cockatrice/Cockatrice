#include "card_menu.h"

#include "../../../client/settings/cache_settings.h"
#include "../../../client/settings/card_counter_settings.h"
#include "../../../client/settings/shortcuts_settings.h"
#include "../../board/card_item.h"
#include "../../game_scene.h"
#include "../action/card_action_executor.h"
#include "../player_graphics_item.h"
#include "libcockatrice/card/printing/exact_card.h"
#include "libcockatrice/utility/card_ref.h"
#include "move_menu.h"
#include "pt_menu.h"

#include <QAction>
#include <QColor>
#include <QIcon>
#include <QPainter>
#include <QPixmap>
#include <QStringList>
#include <libcockatrice/game/abstract_game.h>
#include <libcockatrice/game/player/card_menu_action_type.h>
#include <libcockatrice/game/player/player_actions.h>
#include <libcockatrice/game/player/player_info.h>
#include <libcockatrice/game/player/player_logic.h>
#include <libcockatrice/game/player/player_manager.h>
#include <libcockatrice/game/zones/card_zone_logic.h>
#include <libcockatrice/game/zones/view_zone_logic.h>

namespace
{
/** @brief Creates a circular icon filled with the specified colour. */
QIcon createCircleIcon(const QColor &color)
{
    QPixmap pixmap(32, 32);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(color);
    painter.drawEllipse(pixmap.rect());
    return QIcon(pixmap);
}

bool isMoveAction(const CardActionRef &ref)
{
    return CardActions::section(ref.id) == CardActionSection::Move && CardActions::page(ref.id) == CardActionPage::Move;
}

bool isPowerAction(const CardActionRef &ref)
{
    return CardActions::section(ref.id) == CardActionSection::PT &&
           CardActions::page(ref.id) == CardActionPage::Counter;
}

enum class MenuEntryKind
{
    MoveMenu,
    PowerMenu,
    CounterMenu,
    RevealMenu,
    RelatedViewMenu,
    RelatedTokenAction,
    DirectAction
};

struct MenuEntry
{
    MenuEntryKind kind;
    CardActionRef ref;
};
} // namespace

CardMenu::CardMenu(PlayerGraphicsItem *_player, CardItem *_card, bool _shortcutsActive)
    : player(_player), card(_card), shortcutsActive(_shortcutsActive)
{
    const QList<PlayerLogic *> &players = player->getLogic()->getGame()->getPlayerManager()->getPlayers().values();

    for (auto playerToAdd : players) {
        if (playerToAdd == player->getLogic()) {
            continue;
        }
        playersInfo.append(qMakePair(playerToAdd->getPlayerInfo().getName(), playerToAdd->getPlayerInfo().id));
    }

    connect(player->getLogic()->getGame()->getPlayerManager(), &PlayerManager::playerRemoved, this,
            &CardMenu::removePlayer);

    if (card != nullptr) {
        context.zone = CardActions::zoneKindForName(card->getZone() ? card->getZone()->getName() : QString());
        context.canModify = player->getLogic()->isControllable();
        context.faceDown = card->getFaceDown();
        context.attachedTo = card->getAttachedTo() != nullptr;
        context.counters = card->getCounters();
        if (auto *view = qobject_cast<ZoneViewZoneLogic *>(card->getZone())) {
            context.isViewZone = true;
            if (view->getRevealZone()) {
                if (view->getWriteableRevealZone()) {
                    context.canModify = true;
                } else {
                    context.isReveal = true;
                }
            }
        }
        context.related = RelatedCardEntry::resolve(card->getCard());

        for (const auto &playerInfo : playersInfo) {
            context.revealTargets.append({.name = playerInfo.first, .playerId = playerInfo.second});
        }
    }

    buildMenu();
}

void CardMenu::removePlayer(PlayerLogic *playerToRemove)
{
    for (auto it = playersInfo.begin(); it != playersInfo.end();) {
        if (it->second == playerToRemove->getPlayerInfo().id) {
            it = playersInfo.erase(it);
        } else {
            ++it;
        }
    }
}

QAction *CardMenu::actionFor(const CardActionRef &ref)
{
    auto *action = new QAction(this);
    action->setText(ref.label(context, CardActionLabelStyle::Menu));
    const bool isCounterAction = ref.id == CardActionId::AddCounter || ref.id == CardActionId::RemoveCounter ||
                                 ref.id == CardActionId::SetCounter;
    if (isCounterAction && ref.variant >= 0 && ref.variant < CARD_ACTION_COUNTER_COUNT) {
        action->setIcon(createCircleIcon(SettingsCache::instance().cardCounters().color(ref.variant)));
    }
    if (CardActions::isCheckable(ref.id) && card != nullptr) {
        action->setCheckable(true);
        action->setChecked(card->getDoesntUntap());
    }
    // Shortcuts are shown for every action except related-token creation, which
    // follows shortcutsActive like the other card menus' token actions.
    const bool relatedTokenAction =
        ref.id == CardActionId::CreateRelatedToken || ref.id == CardActionId::CreateAllRelatedTokens;
    if (shortcutsActive || !relatedTokenAction) {
        const QString shortcut = ref.shortcutKey();
        if (!shortcut.isEmpty()) {
            action->setShortcuts(SettingsCache::instance().shortcuts().getShortcut(shortcut));
        }
    }
    connect(action, &QAction::triggered, this, [this, ref] { performAction(ref); });
    return action;
}

void CardMenu::addMoveMenu(const QList<CardActionRef> &refs)
{
    addMenu(new MoveMenu(player, this, refs));
}

void CardMenu::addPowerMenu(const QList<CardActionRef> &refs)
{
    addMenu(new PtMenu(player, this, refs));
}

void CardMenu::addCounterMenu(const QList<CardActionRef> &refs)
{
    auto *menu = new QMenu(tr("Card counters"), this);
    int lastVariant = -1;
    for (const CardActionRef &ref : refs) {
        if (ref.variant != lastVariant) {
            menu->addSeparator();
            lastVariant = ref.variant;
        }
        menu->addAction(actionFor(ref));
    }
    addMenu(menu);
}

void CardMenu::addRevealMenu(const QList<CardActionRef> &refs)
{
    QMenu *menu = addMenu(tr("Reveal to..."));
    for (const CardActionRef &ref : refs) {
        menu->addAction(actionFor(ref));
        // "All players" stays its own block above the individual recipients.
        if (ref.id == CardActionId::RevealToAll && refs.size() > 1) {
            menu->addSeparator();
        }
    }
}

void CardMenu::addRelatedViewMenu(const QList<CardActionRef> &refs)
{
    if (refs.isEmpty() || card == nullptr) {
        return;
    }
    QMenu *menu = addMenu(tr("View related cards"));
    for (const CardActionRef &ref : refs) {
        menu->addAction(actionFor(ref));
    }
}

void CardMenu::buildMenu()
{
    if (card == nullptr) {
        return;
    }

    const QList<CardActionRef> refs = CardActionRef::actionsFor(context);

    QList<CardActionRef> moveRefs;
    QList<CardActionRef> powerRefs;
    QList<CardActionRef> counterRefs;
    QList<CardActionRef> revealRefs;
    QList<CardActionRef> relatedViewRefs;
    QList<MenuEntry> plan;
    for (const CardActionRef &ref : refs) {
        if (isMoveAction(ref)) {
            if (moveRefs.isEmpty()) {
                plan.append({.kind = MenuEntryKind::MoveMenu, .ref = {}});
            }
            moveRefs.append(ref);
        } else if (isPowerAction(ref)) {
            if (powerRefs.isEmpty()) {
                plan.append({.kind = MenuEntryKind::PowerMenu, .ref = {}});
            }
            powerRefs.append(ref);
        } else if (CardActions::section(ref.id) == CardActionSection::Counter) {
            if (counterRefs.isEmpty()) {
                plan.append({.kind = MenuEntryKind::CounterMenu, .ref = {}});
            }
            counterRefs.append(ref);
        } else if (CardActions::section(ref.id) == CardActionSection::Reveal) {
            if (revealRefs.isEmpty()) {
                plan.append({.kind = MenuEntryKind::RevealMenu, .ref = {}});
            }
            revealRefs.append(ref);
        } else if (ref.id == CardActionId::ViewRelatedCard) {
            if (relatedViewRefs.isEmpty()) {
                plan.append({.kind = MenuEntryKind::RelatedViewMenu, .ref = {}});
            }
            relatedViewRefs.append(ref);
        } else if (ref.id == CardActionId::CreateRelatedToken || ref.id == CardActionId::CreateAllRelatedTokens) {
            plan.append({.kind = MenuEntryKind::RelatedTokenAction, .ref = ref});
        } else {
            plan.append({.kind = MenuEntryKind::DirectAction, .ref = ref});
        }
    }

    bool hasItems = false;
    bool relatedTokensStarted = false;
    CardActionSection lastDirectSection = CardActionSection::Battle;
    bool hasDirectSection = false;

    auto addSeparatorIfNeeded = [this, &hasItems] {
        if (hasItems) {
            addSeparator();
        }
    };

    for (const MenuEntry &entry : plan) {
        switch (entry.kind) {
            case MenuEntryKind::MoveMenu:
                // Clone opens the Move block directly above the Move menu.
                if (!hasDirectSection || lastDirectSection != CardActionSection::Move) {
                    addSeparatorIfNeeded();
                }
                addMoveMenu(moveRefs);
                hasItems = true;
                lastDirectSection = CardActionSection::Move;
                hasDirectSection = true;
                break;
            case MenuEntryKind::PowerMenu:
                addSeparatorIfNeeded();
                addPowerMenu(powerRefs);
                hasItems = true;
                lastDirectSection = CardActionSection::PT;
                hasDirectSection = true;
                break;
            case MenuEntryKind::CounterMenu:
                addSeparatorIfNeeded();
                addCounterMenu(counterRefs);
                hasItems = true;
                break;
            case MenuEntryKind::RevealMenu:
                // Reveal sits directly under Play in the hand/custom-zone layout.
                if (!hasDirectSection || lastDirectSection != CardActionSection::Battle) {
                    addSeparatorIfNeeded();
                }
                addRevealMenu(revealRefs);
                hasItems = true;
                break;
            case MenuEntryKind::RelatedViewMenu:
                addSeparatorIfNeeded();
                addRelatedViewMenu(relatedViewRefs);
                hasItems = true;
                break;
            case MenuEntryKind::RelatedTokenAction:
                if (!relatedTokensStarted) {
                    addSeparatorIfNeeded();
                    relatedTokensStarted = true;
                    hasItems = true;
                }
                addAction(actionFor(entry.ref));
                break;
            case MenuEntryKind::DirectAction: {
                const CardActionSection section = CardActions::section(entry.ref.id);
                if (!hasDirectSection || section != lastDirectSection) {
                    addSeparatorIfNeeded();
                }
                lastDirectSection = section;
                hasDirectSection = true;
                addAction(actionFor(entry.ref));
                hasItems = true;
                break;
            }
        }
    }
}

void CardMenu::performAction(const CardActionRef &ref)
{
    if (ref.id == CardActionId::ViewRelatedCard) {
        if (card == nullptr) {
            return;
        }
        const RelatedCardEntry entry = context.related.value(ref.variant);
        emit cardInfoRequested({.name = entry.relation.name, .providerId = card->getCard().getPrinting().getUuid()});
        return;
    }

    GameScene *gameScene = player->getGameScene();
    const QList<CardState *> selection = gameScene ? gameScene->selectedCardStates() : QList<CardState *>{};
    CardActions::perform(ref, context, player, card, selection);
}
