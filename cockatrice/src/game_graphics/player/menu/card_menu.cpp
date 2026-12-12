#include "card_menu.h"

#include "../../../client/settings/cache_settings.h"
#include "../../../client/settings/card_counter_settings.h"
#include "../../../client/settings/shortcuts_settings.h"
#include "../../board/card_item.h"
#include "../../game_scene.h"
#include "../player_graphics_item.h"
#include "libcockatrice/card/printing/exact_card.h"
#include "libcockatrice/utility/card_ref.h"
#include "move_menu.h"
#include "pt_menu.h"

#include <QAction>
#include <QColor>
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
quint64 actionKey(const CardActionRef &ref)
{
    return (static_cast<quint64>(static_cast<int>(ref.id)) << 32) | static_cast<quint32>(ref.variant);
}

bool isMoveAction(const CardActionRef &ref)
{
    return cardActionSection(ref.id) == CardActionSection::Move && cardActionPage(ref.id) == CardActionPage::Move;
}

bool isPowerAction(const CardActionRef &ref)
{
    return cardActionSection(ref.id) == CardActionSection::Power && cardActionPage(ref.id) == CardActionPage::Counter;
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
        context.zone = cardZoneKindForName(card->getZone() ? card->getZone()->getName() : QString());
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
        context.related = resolveRelatedCards(card->getCard());

        auto &cardCounters = SettingsCache::instance().cardCounters();
        for (int i = 0; i < CARD_ACTION_COUNTER_COUNT; ++i) {
            context.counterNames.append(cardCounters.displayName(i));
        }
        for (const auto &playerInfo : playersInfo) {
            context.revealTargets.append({playerInfo.first, playerInfo.second});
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
    action->setText(cardActionLabel(ref, context, CardActionLabelStyle::Menu));
    if (cardActionIsCheckable(ref.id) && card != nullptr) {
        action->setCheckable(true);
        action->setChecked(card->getDoesntUntap());
    }
    if (shortcutsActive) {
        const QString shortcut = cardActionShortcutKey(ref);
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
    auto *menu = new QMenu(tr("Ca&rd counters"), this);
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
    QMenu *menu = addMenu(tr("Reve&al to..."));
    for (const CardActionRef &ref : refs) {
        QAction *action = menu->addAction(cardActionLabel(ref, context, CardActionLabelStyle::Menu));
        connect(action, &QAction::triggered, this, [this, ref] { performAction(ref); });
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
        QAction *action = menu->addAction(cardActionLabel(ref, context, CardActionLabelStyle::Menu));
        connect(action, &QAction::triggered, this, [this, ref] { performAction(ref); });
    }
}

void CardMenu::buildMenu()
{
    if (card == nullptr) {
        return;
    }

    const QList<CardActionRef> refs = cardActionsFor(context);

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
        } else if (cardActionSection(ref.id) == CardActionSection::Counter) {
            counterRefs.append(ref);
        } else if (cardActionSection(ref.id) == CardActionSection::Reveal) {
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
                addSeparatorIfNeeded();
                addMoveMenu(moveRefs);
                moveAdded = true;
                hasItems = true;
            }
            continue;
        }
        if (isPowerAction(ref)) {
            if (!powerAdded) {
                addSeparatorIfNeeded();
                addPowerMenu(powerRefs);
                powerAdded = true;
                hasItems = true;
            }
            continue;
        }
        if (cardActionSection(ref.id) == CardActionSection::Counter) {
            if (!countersAdded) {
                addSeparatorIfNeeded();
                addCounterMenu(counterRefs);
                countersAdded = true;
                hasItems = true;
            }
            continue;
        }
        if (cardActionSection(ref.id) == CardActionSection::Reveal) {
            if (!revealAdded) {
                addSeparatorIfNeeded();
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

        const CardActionSection section = cardActionSection(ref.id);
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
    PlayerActions *playerActions = player->getLogic()->getPlayerActions();
    GameScene *gameScene = player->getGameScene();
    auto selection = [gameScene] { return gameScene->selectedCardStates(); };

    switch (ref.id) {
        case CardActionId::Tap:
            playerActions->cardMenuAction(selection(), cmTap);
            break;
        case CardActionId::DoesntUntap:
            playerActions->cardMenuAction(selection(), cmDoesntUntap);
            break;
        case CardActionId::Flip:
            playerActions->cardMenuAction(selection(), cmFlip);
            break;
        case CardActionId::Peek:
            playerActions->cardMenuAction(selection(), cmPeek);
            break;
        case CardActionId::Clone:
            playerActions->cardMenuAction(selection(), cmClone);
            break;
        case CardActionId::Play:
            playerActions->actPlay(selection());
            break;
        case CardActionId::PlayFacedown:
            playerActions->actPlayFacedown(selection());
            break;
        case CardActionId::Hide:
            playerActions->actHide(selection());
            break;
        case CardActionId::Attach:
            card->drawAttachArrow();
            break;
        case CardActionId::Unattach:
            playerActions->actUnattach(selection());
            break;
        case CardActionId::DrawArrow:
            card->drawArrow(Qt::red);
            break;
        case CardActionId::SetAnnotation:
            playerActions->actRequestSetAnnotationDialog(selection());
            break;
        case CardActionId::ReduceLifeByPower:
            playerActions->actReduceLifeByPower(selection());
            break;
        case CardActionId::SelectAll:
            gameScene->selectAllInZone(card);
            break;
        case CardActionId::SelectRow:
            gameScene->selectSameRow(card);
            break;
        case CardActionId::SelectColumn:
            gameScene->selectSameColumn(card);
            break;
        case CardActionId::RevealToAll:
            revealTo(-1);
            break;
        case CardActionId::RevealToPlayer:
            revealTo(ref.variant);
            break;
        case CardActionId::MoveToTopLibrary:
            playerActions->cardMenuAction(selection(), cmMoveToTopLibrary);
            break;
        case CardActionId::MoveToXFromTop:
            playerActions->actRequestMoveCardXCardsFromTopDialog();
            break;
        case CardActionId::MoveToBottomLibrary:
            playerActions->cardMenuAction(selection(), cmMoveToBottomLibrary);
            break;
        case CardActionId::MoveToTable:
            playerActions->cardMenuAction(selection(), cmMoveToTable);
            break;
        case CardActionId::MoveToHand:
            playerActions->cardMenuAction(selection(), cmMoveToHand);
            break;
        case CardActionId::MoveToGraveyard:
            playerActions->cardMenuAction(selection(), cmMoveToGraveyard);
            break;
        case CardActionId::MoveToExile:
            playerActions->cardMenuAction(selection(), cmMoveToExile);
            break;
        case CardActionId::PtIncreasePower:
            playerActions->actIncP(selection());
            break;
        case CardActionId::PtDecreasePower:
            playerActions->actDecP(selection());
            break;
        case CardActionId::PtIncreaseToughness:
            playerActions->actIncT(selection());
            break;
        case CardActionId::PtDecreaseToughness:
            playerActions->actDecT(selection());
            break;
        case CardActionId::PtIncreaseBoth:
            playerActions->actIncPT(selection());
            break;
        case CardActionId::PtDecreaseBoth:
            playerActions->actDecPT(selection());
            break;
        case CardActionId::PtFlowPowerToToughness:
            playerActions->actFlowP(selection());
            break;
        case CardActionId::PtFlowToughnessToPower:
            playerActions->actFlowT(selection());
            break;
        case CardActionId::PtSet:
            playerActions->actRequestSetPTDialog(selection());
            break;
        case CardActionId::PtReset:
            playerActions->actResetPT(selection());
            break;
        case CardActionId::AddCounter:
            playerActions->actAddCardCounter(selection(), ref.variant);
            break;
        case CardActionId::RemoveCounter:
            playerActions->actRemoveCardCounter(selection(), ref.variant);
            break;
        case CardActionId::SetCounter:
            playerActions->actRequestSetCardCounterDialog(selection(), ref.variant);
            break;
        case CardActionId::CreateRelatedToken: {
            const RelatedCardEntry entry = context.related.value(ref.variant);
            playerActions->actCreateRelatedCard(card->getState(), entry.relationIndex);
            break;
        }
        case CardActionId::CreateAllRelatedTokens:
            playerActions->actCreateAllRelatedCards(card->getState());
            break;
        case CardActionId::ViewRelatedCard: {
            const RelatedCardEntry entry = context.related.value(ref.variant);
            emit cardInfoRequested({entry.relation.name, card->getCard().getPrinting().getUuid()});
            break;
        }
    }
}

void CardMenu::revealTo(int playerId)
{
    QAction action;
    action.setData(playerId);
    player->getLogic()->getPlayerActions()->actReveal(player->getGameScene()->selectedCardStates(), &action);
}
