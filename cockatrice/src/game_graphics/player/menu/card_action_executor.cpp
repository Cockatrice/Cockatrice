#include "card_action_executor.h"

#include "../../board/card_item.h"
#include "../../game_scene.h"
#include "../player_graphics_item.h"

#include <QAction>
#include <libcockatrice/game/board/card_state.h>
#include <libcockatrice/game/player/card_menu_action_type.h>
#include <libcockatrice/game/player/player_actions.h>
#include <libcockatrice/game/player/player_logic.h>

namespace card_actions
{
void performCardAction(const CardActionRef &ref,
                       const CardActionContext &context,
                       PlayerGraphicsItem *player,
                       CardItem *card,
                       const QList<CardState *> &targets)
{
    if (!player || !player->getLogic()) {
        return;
    }
    PlayerActions *actions = player->getLogic()->getPlayerActions();
    GameScene *gameScene = player->getGameScene();
    if (!actions) {
        return;
    }

    switch (ref.id) {
        case CardActionId::Tap:
            actions->cardMenuAction(targets, cmTap);
            break;
        case CardActionId::DoesntUntap:
            actions->cardMenuAction(targets, cmDoesntUntap);
            break;
        case CardActionId::Flip:
            actions->cardMenuAction(targets, cmFlip);
            break;
        case CardActionId::Peek:
            actions->cardMenuAction(targets, cmPeek);
            break;
        case CardActionId::Clone:
            actions->cardMenuAction(targets, cmClone);
            break;
        case CardActionId::Play:
            actions->actPlay(targets);
            break;
        case CardActionId::PlayFacedown:
            actions->actPlayFacedown(targets);
            break;
        case CardActionId::Hide:
            actions->actHide(targets);
            break;
        case CardActionId::Attach:
            if (card) {
                card->drawAttachArrow();
            }
            break;
        case CardActionId::Unattach:
            actions->actUnattach(targets);
            break;
        case CardActionId::DrawArrow:
            if (card) {
                card->drawArrow(Qt::red);
            }
            break;
        case CardActionId::SetAnnotation:
            actions->actRequestSetAnnotationDialog(targets);
            break;
        case CardActionId::ReduceLifeByPower:
            actions->actReduceLifeByPower(targets);
            break;
        case CardActionId::SelectAll:
            if (gameScene && card) {
                gameScene->selectAllInZone(card);
            }
            break;
        case CardActionId::SelectRow:
            if (gameScene && card) {
                gameScene->selectSameRow(card);
            }
            break;
        case CardActionId::SelectColumn:
            if (gameScene && card) {
                gameScene->selectSameColumn(card);
            }
            break;
        case CardActionId::RevealToAll: {
            QAction action;
            action.setData(-1);
            actions->actReveal(targets, &action);
            break;
        }
        case CardActionId::RevealToPlayer: {
            QAction action;
            action.setData(ref.variant);
            actions->actReveal(targets, &action);
            break;
        }
        case CardActionId::MoveToTopLibrary:
            actions->cardMenuAction(targets, cmMoveToTopLibrary);
            break;
        case CardActionId::MoveToXFromTop:
            actions->actRequestMoveCardXCardsFromTopDialog();
            break;
        case CardActionId::MoveToBottomLibrary:
            actions->cardMenuAction(targets, cmMoveToBottomLibrary);
            break;
        case CardActionId::MoveToTable:
            actions->cardMenuAction(targets, cmMoveToTable);
            break;
        case CardActionId::MoveToHand:
            actions->cardMenuAction(targets, cmMoveToHand);
            break;
        case CardActionId::MoveToGraveyard:
            actions->cardMenuAction(targets, cmMoveToGraveyard);
            break;
        case CardActionId::MoveToExile:
            actions->cardMenuAction(targets, cmMoveToExile);
            break;
        case CardActionId::PtIncreasePower:
            actions->actIncP(targets);
            break;
        case CardActionId::PtDecreasePower:
            actions->actDecP(targets);
            break;
        case CardActionId::PtIncreaseToughness:
            actions->actIncT(targets);
            break;
        case CardActionId::PtDecreaseToughness:
            actions->actDecT(targets);
            break;
        case CardActionId::PtIncreaseBoth:
            actions->actIncPT(targets);
            break;
        case CardActionId::PtDecreaseBoth:
            actions->actDecPT(targets);
            break;
        case CardActionId::PtFlowPowerToToughness:
            actions->actFlowP(targets);
            break;
        case CardActionId::PtFlowToughnessToPower:
            actions->actFlowT(targets);
            break;
        case CardActionId::PtSet:
            actions->actRequestSetPTDialog(targets);
            break;
        case CardActionId::PtReset:
            actions->actResetPT(targets);
            break;
        case CardActionId::AddCounter:
            actions->actAddCardCounter(targets, ref.variant);
            break;
        case CardActionId::RemoveCounter:
            actions->actRemoveCardCounter(targets, ref.variant);
            break;
        case CardActionId::SetCounter:
            actions->actRequestSetCardCounterDialog(targets, ref.variant);
            break;
        case CardActionId::CreateRelatedToken: {
            if (!card || ref.variant < 0 || ref.variant >= context.related.size()) {
                break;
            }
            const RelatedCardEntry &entry = context.related.at(ref.variant);
            actions->actCreateRelatedCard(card->getState(), entry.relationIndex);
            break;
        }
        case CardActionId::CreateAllRelatedTokens:
            if (card) {
                actions->actCreateAllRelatedCards(card->getState());
            }
            break;
        case CardActionId::ViewRelatedCard:
            // Presentation-only; the surface shows the related card before calling the dispatcher.
            break;
    }
}
} // namespace card_actions
