#include "card_action_catalog.h"

#include <QCoreApplication>
#include <QtGlobal>

ActionInfo ActionInfo::fromId(CardActionId id)
{
    switch (id) {
        case CardActionId::Tap:
            return {.context = CardActionTranslationContext::CardMenu,
                    .text = QT_TRANSLATE_NOOP("CardMenu", "Tap / Untap"),
                    .shortText = nullptr,
                    .icon = "icons/sync",
                    .tint = CardActionTint::Informational,
                    .section = CardActionSection::Battle,
                    .page = CardActionPage::Main,
                    .shortcut = "aTap",
                    .checkable = false};
        case CardActionId::DoesntUntap:
            return {.context = CardActionTranslationContext::CardMenu,
                    .text = QT_TRANSLATE_NOOP("CardMenu", "Skip untapping"),
                    .shortText = nullptr,
                    .icon = "icons/lock",
                    .tint = CardActionTint::Informational,
                    .section = CardActionSection::Battle,
                    .page = CardActionPage::Main,
                    .shortcut = "aDoesntUntap",
                    .checkable = true};
        case CardActionId::Flip:
            return {.context = CardActionTranslationContext::CardMenu,
                    .text = QT_TRANSLATE_NOOP("CardMenu", "Turn Over"),
                    .shortText = nullptr,
                    .icon = "icons/swap",
                    .tint = CardActionTint::Hidden,
                    .section = CardActionSection::Battle,
                    .page = CardActionPage::Main,
                    .shortcut = "aFlip",
                    .checkable = false};
        case CardActionId::Peek:
            return {.context = CardActionTranslationContext::CardMenu,
                    .text = QT_TRANSLATE_NOOP("CardMenu", "Peek at card face"),
                    .shortText = nullptr,
                    .icon = "icons/view",
                    .tint = CardActionTint::Hidden,
                    .section = CardActionSection::Battle,
                    .page = CardActionPage::Main,
                    .shortcut = "aPeek",
                    .checkable = false};
        case CardActionId::Clone:
            return {.context = CardActionTranslationContext::CardMenu,
                    .text = QT_TRANSLATE_NOOP("CardMenu", "Clone"),
                    .shortText = nullptr,
                    .icon = "icons/increment",
                    .tint = CardActionTint::Positive,
                    .section = CardActionSection::Move,
                    .page = CardActionPage::Main,
                    .shortcut = "aClone",
                    .checkable = false};
        case CardActionId::Play:
            return {.context = CardActionTranslationContext::CardMenu,
                    .text = QT_TRANSLATE_NOOP("CardMenu", "Play"),
                    .shortText = nullptr,
                    .icon = "icons/arrow_right",
                    .tint = CardActionTint::Positive,
                    .section = CardActionSection::Battle,
                    .page = CardActionPage::Main,
                    .shortcut = "aPlay",
                    .checkable = false};
        case CardActionId::PlayFacedown:
            return {.context = CardActionTranslationContext::CardMenu,
                    .text = QT_TRANSLATE_NOOP("CardMenu", "Play Face Down"),
                    .shortText = nullptr,
                    .icon = "icons/arrow_right",
                    .tint = CardActionTint::Hidden,
                    .section = CardActionSection::Battle,
                    .page = CardActionPage::Main,
                    .shortcut = "aPlayFacedown",
                    .checkable = false};
        case CardActionId::Hide:
            return {.context = CardActionTranslationContext::CardMenu,
                    .text = QT_TRANSLATE_NOOP("CardMenu", "Hide"),
                    .shortText = nullptr,
                    .icon = "icons/arrow_left",
                    .tint = CardActionTint::Informational,
                    .section = CardActionSection::Battle,
                    .page = CardActionPage::Main,
                    .shortcut = "aHide",
                    .checkable = false};
        case CardActionId::Attach:
            return {.context = CardActionTranslationContext::CardMenu,
                    .text = QT_TRANSLATE_NOOP("CardMenu", "Attach to card..."),
                    .shortText = nullptr,
                    .icon = "icons/pin",
                    .tint = CardActionTint::Positive,
                    .section = CardActionSection::Attach,
                    .page = CardActionPage::Main,
                    .shortcut = "aAttach",
                    .checkable = false};
        case CardActionId::Unattach:
            return {.context = CardActionTranslationContext::CardMenu,
                    .text = QT_TRANSLATE_NOOP("CardMenu", "Unattach"),
                    .shortText = nullptr,
                    .icon = "icons/arrow_undo",
                    .tint = CardActionTint::Negative,
                    .section = CardActionSection::Attach,
                    .page = CardActionPage::Main,
                    .shortcut = "aUnattach",
                    .checkable = false};
        case CardActionId::DrawArrow:
            return {.context = CardActionTranslationContext::CardMenu,
                    .text = QT_TRANSLATE_NOOP("CardMenu", "Draw arrow..."),
                    .shortText = nullptr,
                    .icon = "icons/share",
                    .tint = CardActionTint::Marked,
                    .section = CardActionSection::Attach,
                    .page = CardActionPage::Main,
                    .shortcut = "aDrawArrow",
                    .checkable = false};
        case CardActionId::SetAnnotation:
            return {.context = CardActionTranslationContext::CardMenu,
                    .text = QT_TRANSLATE_NOOP("CardMenu", "Set annotation..."),
                    .shortText = nullptr,
                    .icon = "icons/pencil",
                    .tint = CardActionTint::Marked,
                    .section = CardActionSection::PT,
                    .page = CardActionPage::Main,
                    .shortcut = "aSetAnnotation",
                    .checkable = false};
        case CardActionId::ReduceLifeByPower:
            return {.context = CardActionTranslationContext::CardMenu,
                    .text = QT_TRANSLATE_NOOP("CardMenu", "Reduce life by power"),
                    .shortText = QT_TRANSLATE_NOOP("CardMenu", "Reduce life"),
                    .icon = "icons/arrow_down",
                    .tint = CardActionTint::Negative,
                    .section = CardActionSection::Life,
                    .page = CardActionPage::Main,
                    .shortcut = "aReduceLifeByPower",
                    .checkable = false};
        case CardActionId::SelectAll:
            return {.context = CardActionTranslationContext::CardMenu,
                    .text = QT_TRANSLATE_NOOP("CardMenu", "Select All"),
                    .shortText = nullptr,
                    .icon = "icons/search",
                    .tint = CardActionTint::Informational,
                    .section = CardActionSection::Select,
                    .page = CardActionPage::Main,
                    .shortcut = "aSelectAll",
                    .checkable = false};
        case CardActionId::SelectRow:
            return {.context = CardActionTranslationContext::CardMenu,
                    .text = QT_TRANSLATE_NOOP("CardMenu", "Select Row"),
                    .shortText = nullptr,
                    .icon = "icons/filter",
                    .tint = CardActionTint::Informational,
                    .section = CardActionSection::Select,
                    .page = CardActionPage::Main,
                    .shortcut = "aSelectRow",
                    .checkable = false};
        case CardActionId::SelectColumn:
            return {.context = CardActionTranslationContext::CardMenu,
                    .text = QT_TRANSLATE_NOOP("CardMenu", "Select Column"),
                    .shortText = nullptr,
                    .icon = "icons/filter",
                    .tint = CardActionTint::Informational,
                    .section = CardActionSection::Select,
                    .page = CardActionPage::Main,
                    .shortcut = "aSelectColumn",
                    .checkable = false};
        case CardActionId::RevealToAll:
            return {.context = CardActionTranslationContext::CardMenu,
                    .text = QT_TRANSLATE_NOOP("CardMenu", "All players"),
                    .shortText = nullptr,
                    .icon = "icons/share",
                    .tint = CardActionTint::Informational,
                    .section = CardActionSection::Reveal,
                    .page = CardActionPage::Move,
                    .shortcut = "aRevealToAll",
                    .checkable = false};
        case CardActionId::RevealToPlayer:
            return {.context = CardActionTranslationContext::CardMenu,
                    .text = "",
                    .shortText = nullptr,
                    .icon = "icons/player",
                    .tint = CardActionTint::Informational,
                    .section = CardActionSection::Reveal,
                    .page = CardActionPage::Move,
                    .shortcut = "",
                    .checkable = false};
        case CardActionId::MoveToTopLibrary:
            return {.context = CardActionTranslationContext::MoveMenu,
                    .text = QT_TRANSLATE_NOOP("MoveMenu", "Top of library in random order"),
                    .shortText = QT_TRANSLATE_NOOP("MoveMenu", "Top of library"),
                    .icon = "icons/arrow_to_top",
                    .tint = CardActionTint::Movement,
                    .section = CardActionSection::Move,
                    .page = CardActionPage::Move,
                    .shortcut = "aMoveToTopLibrary",
                    .checkable = false};
        case CardActionId::MoveToXFromTop:
            return {.context = CardActionTranslationContext::MoveMenu,
                    .text = QT_TRANSLATE_NOOP("MoveMenu", "X cards from the top of library..."),
                    .shortText = QT_TRANSLATE_NOOP("MoveMenu", "X from top..."),
                    .icon = "icons/search",
                    .tint = CardActionTint::Movement,
                    .section = CardActionSection::Move,
                    .page = CardActionPage::Move,
                    .shortcut = "",
                    .checkable = false};
        case CardActionId::MoveToBottomLibrary:
            return {.context = CardActionTranslationContext::MoveMenu,
                    .text = QT_TRANSLATE_NOOP("MoveMenu", "Bottom of library in random order"),
                    .shortText = QT_TRANSLATE_NOOP("MoveMenu", "Bottom of library"),
                    .icon = "icons/arrow_to_bottom",
                    .tint = CardActionTint::Movement,
                    .section = CardActionSection::Move,
                    .page = CardActionPage::Move,
                    .shortcut = "aMoveToBottomLibrary",
                    .checkable = false};
        case CardActionId::MoveToTable:
            return {.context = CardActionTranslationContext::MoveMenu,
                    .text = QT_TRANSLATE_NOOP("MoveMenu", "Table"),
                    .shortText = QT_TRANSLATE_NOOP("MoveMenu", "Table"),
                    .icon = "icons/player",
                    .tint = CardActionTint::Positive,
                    .section = CardActionSection::Move,
                    .page = CardActionPage::Move,
                    .shortcut = "aMoveToTable",
                    .checkable = false};
        case CardActionId::MoveToHand:
            return {.context = CardActionTranslationContext::MoveMenu,
                    .text = QT_TRANSLATE_NOOP("MoveMenu", "Hand"),
                    .shortText = QT_TRANSLATE_NOOP("MoveMenu", "Hand"),
                    .icon = "icons/arrow_left",
                    .tint = CardActionTint::Positive,
                    .section = CardActionSection::Move,
                    .page = CardActionPage::Move,
                    .shortcut = "aMoveToHand",
                    .checkable = false};
        case CardActionId::MoveToGraveyard:
            return {.context = CardActionTranslationContext::MoveMenu,
                    .text = QT_TRANSLATE_NOOP("MoveMenu", "Graveyard"),
                    .shortText = QT_TRANSLATE_NOOP("MoveMenu", "Graveyard"),
                    .icon = "icons/arrow_down",
                    .tint = CardActionTint::Negative,
                    .section = CardActionSection::Move,
                    .page = CardActionPage::Move,
                    .shortcut = "aMoveToGraveyard",
                    .checkable = false};
        case CardActionId::MoveToExile:
            return {.context = CardActionTranslationContext::MoveMenu,
                    .text = QT_TRANSLATE_NOOP("MoveMenu", "Exile"),
                    .shortText = QT_TRANSLATE_NOOP("MoveMenu", "Exile"),
                    .icon = "icons/arrow_right",
                    .tint = CardActionTint::Informational,
                    .section = CardActionSection::Move,
                    .page = CardActionPage::Move,
                    .shortcut = "aMoveToExile",
                    .checkable = false};
        case CardActionId::PtIncreasePower:
            return {.context = CardActionTranslationContext::PtMenu,
                    .text = QT_TRANSLATE_NOOP("PtMenu", "Increase power"),
                    .shortText = nullptr,
                    .icon = "icons/increment",
                    .tint = CardActionTint::Positive,
                    .section = CardActionSection::PT,
                    .page = CardActionPage::Counter,
                    .shortcut = "aIncP",
                    .checkable = false};
        case CardActionId::PtDecreasePower:
            return {.context = CardActionTranslationContext::PtMenu,
                    .text = QT_TRANSLATE_NOOP("PtMenu", "Decrease power"),
                    .shortText = nullptr,
                    .icon = "icons/decrement",
                    .tint = CardActionTint::Negative,
                    .section = CardActionSection::PT,
                    .page = CardActionPage::Counter,
                    .shortcut = "aDecP",
                    .checkable = false};
        case CardActionId::PtIncreaseToughness:
            return {.context = CardActionTranslationContext::PtMenu,
                    .text = QT_TRANSLATE_NOOP("PtMenu", "Increase toughness"),
                    .shortText = nullptr,
                    .icon = "icons/increment",
                    .tint = CardActionTint::Positive,
                    .section = CardActionSection::PT,
                    .page = CardActionPage::Counter,
                    .shortcut = "aIncT",
                    .checkable = false};
        case CardActionId::PtDecreaseToughness:
            return {.context = CardActionTranslationContext::PtMenu,
                    .text = QT_TRANSLATE_NOOP("PtMenu", "Decrease toughness"),
                    .shortText = nullptr,
                    .icon = "icons/decrement",
                    .tint = CardActionTint::Negative,
                    .section = CardActionSection::PT,
                    .page = CardActionPage::Counter,
                    .shortcut = "aDecT",
                    .checkable = false};
        case CardActionId::PtIncreaseBoth:
            return {.context = CardActionTranslationContext::PtMenu,
                    .text = QT_TRANSLATE_NOOP("PtMenu", "Increase power and toughness"),
                    .shortText = nullptr,
                    .icon = "icons/increment",
                    .tint = CardActionTint::Positive,
                    .section = CardActionSection::PT,
                    .page = CardActionPage::Counter,
                    .shortcut = "aIncPT",
                    .checkable = false};
        case CardActionId::PtDecreaseBoth:
            return {.context = CardActionTranslationContext::PtMenu,
                    .text = QT_TRANSLATE_NOOP("PtMenu", "Decrease power and toughness"),
                    .shortText = nullptr,
                    .icon = "icons/decrement",
                    .tint = CardActionTint::Negative,
                    .section = CardActionSection::PT,
                    .page = CardActionPage::Counter,
                    .shortcut = "aDecPT",
                    .checkable = false};
        case CardActionId::PtFlowPowerToToughness:
            return {.context = CardActionTranslationContext::PtMenu,
                    .text = QT_TRANSLATE_NOOP("PtMenu", "Increase power and decrease toughness"),
                    .shortText = nullptr,
                    .icon = "icons/swap",
                    .tint = CardActionTint::Movement,
                    .section = CardActionSection::PT,
                    .page = CardActionPage::Counter,
                    .shortcut = "aFlowP",
                    .checkable = false};
        case CardActionId::PtFlowToughnessToPower:
            return {.context = CardActionTranslationContext::PtMenu,
                    .text = QT_TRANSLATE_NOOP("PtMenu", "Decrease power and increase toughness"),
                    .shortText = nullptr,
                    .icon = "icons/swap",
                    .tint = CardActionTint::Movement,
                    .section = CardActionSection::PT,
                    .page = CardActionPage::Counter,
                    .shortcut = "aFlowT",
                    .checkable = false};
        case CardActionId::PtSet:
            return {.context = CardActionTranslationContext::PtMenu,
                    .text = QT_TRANSLATE_NOOP("PtMenu", "Set power and toughness..."),
                    .shortText = QT_TRANSLATE_NOOP("PtMenu", "Set power and toughness..."),
                    .icon = "icons/pencil",
                    .tint = CardActionTint::Marked,
                    .section = CardActionSection::PT,
                    .page = CardActionPage::Counter,
                    .shortcut = "aSetPT",
                    .checkable = false};
        case CardActionId::PtReset:
            return {.context = CardActionTranslationContext::PtMenu,
                    .text = QT_TRANSLATE_NOOP("PtMenu", "Reset power and toughness"),
                    .shortText = QT_TRANSLATE_NOOP("PtMenu", "Reset power and toughness"),
                    .icon = "icons/reload",
                    .tint = CardActionTint::Informational,
                    .section = CardActionSection::PT,
                    .page = CardActionPage::Counter,
                    .shortcut = "aResetPT",
                    .checkable = false};
        case CardActionId::AddCounter:
            // The counter name is inserted by CardActionRef::label; the short form is the panel button.
            return {.context = CardActionTranslationContext::CardMenu,
                    .text = QT_TRANSLATE_NOOP("CardMenu", "Add counter (%1)"),
                    .shortText = QT_TRANSLATE_NOOP("CardMenu", "Add"),
                    .icon = "",
                    .tint = CardActionTint::Neutral,
                    .section = CardActionSection::Counter,
                    .page = CardActionPage::Counter,
                    .shortcut = "",
                    .checkable = false};
        case CardActionId::RemoveCounter:
            return {.context = CardActionTranslationContext::CardMenu,
                    .text = QT_TRANSLATE_NOOP("CardMenu", "Remove counter (%1)"),
                    .shortText = QT_TRANSLATE_NOOP("CardMenu", "Remove"),
                    .icon = "",
                    .tint = CardActionTint::Neutral,
                    .section = CardActionSection::Counter,
                    .page = CardActionPage::Counter,
                    .shortcut = "",
                    .checkable = false};
        case CardActionId::SetCounter:
            return {.context = CardActionTranslationContext::CardMenu,
                    .text = QT_TRANSLATE_NOOP("CardMenu", "Set counters (%1)..."),
                    .shortText = QT_TRANSLATE_NOOP("CardMenu", "Set..."),
                    .icon = "",
                    .tint = CardActionTint::Neutral,
                    .section = CardActionSection::Counter,
                    .page = CardActionPage::Counter,
                    .shortcut = "",
                    .checkable = false};
        case CardActionId::CreateRelatedToken:
            return {.context = CardActionTranslationContext::CardMenu,
                    .text = QT_TRANSLATE_NOOP("CardMenu", "Token: %1"),
                    .shortText = nullptr,
                    .icon = "icons/dragon",
                    .tint = CardActionTint::Positive,
                    .section = CardActionSection::Related,
                    .page = CardActionPage::Token,
                    .shortcut = "",
                    .checkable = false};
        case CardActionId::CreateAllRelatedTokens:
            return {.context = CardActionTranslationContext::CardMenu,
                    .text = QT_TRANSLATE_NOOP("CardMenu", "All tokens"),
                    .shortText = nullptr,
                    .icon = "icons/dragon",
                    .tint = CardActionTint::Positive,
                    .section = CardActionSection::Related,
                    .page = CardActionPage::Token,
                    .shortcut = "aCreateRelatedTokens",
                    .checkable = false};
        case CardActionId::ViewRelatedCard:
            return {.context = CardActionTranslationContext::CardMenu,
                    .text = "",
                    .shortText = nullptr,
                    .icon = "icons/info",
                    .tint = CardActionTint::Informational,
                    .section = CardActionSection::Related,
                    .page = CardActionPage::Token,
                    .shortcut = "",
                    .checkable = false};
    }
    return {};
}

namespace CardActions
{
const char *translationContext(CardActionTranslationContext context)
{
    switch (context) {
        case CardActionTranslationContext::CardMenu:
            return "CardMenu";
        case CardActionTranslationContext::MoveMenu:
            return "MoveMenu";
        case CardActionTranslationContext::PtMenu:
            return "PtMenu";
    }
    return "CardMenu";
}

CardActionSection section(CardActionId id)
{
    return ActionInfo::fromId(id).section;
}

CardActionPage page(CardActionId id)
{
    return ActionInfo::fromId(id).page;
}

bool isCheckable(CardActionId id)
{
    return ActionInfo::fromId(id).checkable;
}

bool isPanelAction(CardActionId id)
{
    switch (id) {
        case CardActionId::PtIncreasePower:
        case CardActionId::PtDecreasePower:
        case CardActionId::PtIncreaseToughness:
        case CardActionId::PtDecreaseToughness:
        case CardActionId::PtIncreaseBoth:
        case CardActionId::PtDecreaseBoth:
        case CardActionId::PtFlowPowerToToughness:
        case CardActionId::PtFlowToughnessToPower:
            return false;
        default:
            return true;
    }
}

bool opensDialog(CardActionId id)
{
    switch (id) {
        case CardActionId::SetAnnotation:
        case CardActionId::MoveToXFromTop:
        case CardActionId::PtSet:
        case CardActionId::SetCounter:
        case CardActionId::CreateRelatedToken:
        case CardActionId::CreateAllRelatedTokens:
            return true;
        default:
            return false;
    }
}

QString iconKey(CardActionId id)
{
    return QLatin1String(ActionInfo::fromId(id).icon);
}

CardActionTint tint(CardActionId id)
{
    return ActionInfo::fromId(id).tint;
}

const QList<CardActionId> &allIds()
{
    static const QList<CardActionId> ids = {
        CardActionId::Tap,
        CardActionId::DoesntUntap,
        CardActionId::Flip,
        CardActionId::Peek,
        CardActionId::Clone,
        CardActionId::Play,
        CardActionId::PlayFacedown,
        CardActionId::Hide,
        CardActionId::Attach,
        CardActionId::Unattach,
        CardActionId::DrawArrow,
        CardActionId::SetAnnotation,
        CardActionId::ReduceLifeByPower,
        CardActionId::SelectAll,
        CardActionId::SelectRow,
        CardActionId::SelectColumn,
        CardActionId::RevealToAll,
        CardActionId::RevealToPlayer,
        CardActionId::MoveToTopLibrary,
        CardActionId::MoveToXFromTop,
        CardActionId::MoveToBottomLibrary,
        CardActionId::MoveToTable,
        CardActionId::MoveToHand,
        CardActionId::MoveToGraveyard,
        CardActionId::MoveToExile,
        CardActionId::PtIncreasePower,
        CardActionId::PtDecreasePower,
        CardActionId::PtIncreaseToughness,
        CardActionId::PtDecreaseToughness,
        CardActionId::PtIncreaseBoth,
        CardActionId::PtDecreaseBoth,
        CardActionId::PtFlowPowerToToughness,
        CardActionId::PtFlowToughnessToPower,
        CardActionId::PtSet,
        CardActionId::PtReset,
        CardActionId::AddCounter,
        CardActionId::RemoveCounter,
        CardActionId::SetCounter,
        CardActionId::CreateRelatedToken,
        CardActionId::CreateAllRelatedTokens,
        CardActionId::ViewRelatedCard,
    };
    return ids;
}
} // namespace CardActions
