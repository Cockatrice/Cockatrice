#include "card_menu.h"

#include "../../../client/settings/cache_settings.h"
#include "../../../client/settings/card_counter_settings.h"
#include "../../../client/settings/shortcuts_settings.h"
#include "../../board/card_item.h"
#include "../../game_scene.h"
#include "../player_graphics_item.h"
#include "card_action_executor.h"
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

quint64 actionKey(const CardActionRef &ref)
{
    return (static_cast<quint64>(static_cast<int>(ref.id)) << 32) | static_cast<quint32>(ref.variant);
}

bool isMoveAction(const CardActionRef &ref)
{
    return CardActions::section(ref.id) == CardActionSection::Move && CardActions::page(ref.id) == CardActionPage::Move;
}

bool isPowerAction(const CardActionRef &ref)
{
    return CardActions::section(ref.id) == CardActionSection::Power &&
           CardActions::page(ref.id) == CardActionPage::Counter;
}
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
                    context.revealed = true;
                }
            }
        }
        context.related = RelatedCardEntry::resolve(card->getCard());

        auto &cardCounters = SettingsCache::instance().cardCounters();
        for (int i = 0; i < CARD_ACTION_COUNTER_COUNT; ++i) {
            context.counterNames.append(cardCounters.displayName(i));
        }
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
    const quint64 key = actionKey(ref);
    if (QAction *existing = actions.value(key)) {
        return existing;
    }

    auto *action = new QAction(this);
    action->setText(CardActions::label(ref, context, CardActionLabelStyle::Menu));
    if ((ref.id == CardActionId::AddCounter || ref.id == CardActionId::RemoveCounter ||
         ref.id == CardActionId::SetCounter) &&
        ref.variant >= 0 && ref.variant < CARD_ACTION_COUNTER_COUNT) {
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
        const QString shortcut = CardActions::shortcutKey(ref);
        if (!shortcut.isEmpty()) {
            action->setShortcuts(SettingsCache::instance().shortcuts().getShortcut(shortcut));
        }
    }
    connect(action, &QAction::triggered, this, [this, ref] { performAction(ref); });
    actions.insert(key, action);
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
    for (const CardActionRef &ref : refs) {
        if (isMoveAction(ref)) {
            moveRefs.append(ref);
        } else if (isPowerAction(ref)) {
            powerRefs.append(ref);
        } else if (CardActions::section(ref.id) == CardActionSection::Counter) {
            counterRefs.append(ref);
        } else if (CardActions::section(ref.id) == CardActionSection::Reveal) {
            revealRefs.append(ref);
        } else if (ref.id == CardActionId::ViewRelatedCard) {
            relatedViewRefs.append(ref);
        }
    }

    bool hasItems = false;
    bool moveAdded = false;
    bool powerAdded = false;
    bool countersAdded = false;
    bool revealAdded = false;
    bool relatedViewAdded = false;
    bool relatedTokensStarted = false;
    CardActionSection lastDirectSection = CardActionSection::Battle;
    bool hasDirectSection = false;

    auto addSeparatorIfNeeded = [this, &hasItems] {
        if (hasItems) {
            addSeparator();
        }
    };

    for (const CardActionRef &ref : refs) {
        if (isMoveAction(ref)) {
            if (!moveAdded) {
                // Clone opens the Move block directly above the Move menu.
                if (!hasDirectSection || lastDirectSection != CardActionSection::Move) {
                    addSeparatorIfNeeded();
                }
                addMoveMenu(moveRefs);
                moveAdded = true;
                hasItems = true;
                lastDirectSection = CardActionSection::Move;
                hasDirectSection = true;
            }
            continue;
        }
        if (isPowerAction(ref)) {
            if (!powerAdded) {
                addSeparatorIfNeeded();
                addPowerMenu(powerRefs);
                powerAdded = true;
                hasItems = true;
                lastDirectSection = CardActionSection::Power;
                hasDirectSection = true;
            }
            continue;
        }
        if (CardActions::section(ref.id) == CardActionSection::Counter) {
            if (!countersAdded) {
                addSeparatorIfNeeded();
                addCounterMenu(counterRefs);
                countersAdded = true;
                hasItems = true;
            }
            continue;
        }
        if (CardActions::section(ref.id) == CardActionSection::Reveal) {
            if (!revealAdded) {
                // Reveal sits directly under Play in the hand/custom-zone layout.
                if (!hasDirectSection || lastDirectSection != CardActionSection::Battle) {
                    addSeparatorIfNeeded();
                }
                addRevealMenu(revealRefs);
                revealAdded = true;
                hasItems = true;
            }
            continue;
        }
        if (ref.id == CardActionId::ViewRelatedCard) {
            if (!relatedViewAdded) {
                addSeparatorIfNeeded();
                addRelatedViewMenu(relatedViewRefs);
                relatedViewAdded = true;
                hasItems = true;
            }
            continue;
        }
        if (ref.id == CardActionId::CreateRelatedToken || ref.id == CardActionId::CreateAllRelatedTokens) {
            if (!relatedTokensStarted) {
                addSeparatorIfNeeded();
                relatedTokensStarted = true;
                hasItems = true;
            }
            addAction(actionFor(ref));
            continue;
        }

        const CardActionSection section = CardActions::section(ref.id);
        if (!hasDirectSection || section != lastDirectSection) {
            addSeparatorIfNeeded();
        }
        lastDirectSection = section;
        hasDirectSection = true;
        addAction(actionFor(ref));
        hasItems = true;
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
    CardActions::performCardAction(ref, context, player, card, selection);
}
