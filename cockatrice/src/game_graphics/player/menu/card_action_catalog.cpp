#include "card_action_catalog.h"

#include <QCoreApplication>
#include <QtGlobal>
#include <libcockatrice/card/card_info.h>
#include <libcockatrice/card/database/card_database_manager.h>
#include <libcockatrice/card/database/card_database_querier.h>
#include <libcockatrice/card/printing/printing_info.h>
#include <libcockatrice/utility/card_ref.h>
#include <libcockatrice/utility/zone_names.h>

namespace card_actions
{
namespace
{
struct ActionInfo
{
    const char *context;
    const char *text;
    const char *shortText; // nullptr: derive from text by dropping the '&'
    const char *icon;
    CardActionTint tint;
    CardActionSection section;
    CardActionPage page;
    const char *shortcut;
    bool checkable;
};

ActionInfo cardActionInfo(CardActionId id)
{
    switch (id) {
        case CardActionId::Tap:
            return {.context = "CardMenu",
                    .text = QT_TRANSLATE_NOOP("CardMenu", "&Tap / Untap"),
                    .shortText = nullptr,
                    .icon = "icons/sync",
                    .tint = CardActionTint::Informational,
                    .section = CardActionSection::Battle,
                    .page = CardActionPage::Main,
                    .shortcut = "aTap",
                    .checkable = false};
        case CardActionId::DoesntUntap:
            return {.context = "CardMenu",
                    .text = QT_TRANSLATE_NOOP("CardMenu", "Skip &untapping"),
                    .shortText = nullptr,
                    .icon = "icons/lock",
                    .tint = CardActionTint::Informational,
                    .section = CardActionSection::Battle,
                    .page = CardActionPage::Main,
                    .shortcut = "aDoesntUntap",
                    .checkable = true};
        case CardActionId::Flip:
            return {.context = "CardMenu",
                    .text = QT_TRANSLATE_NOOP("CardMenu", "T&urn Over"),
                    .shortText = nullptr,
                    .icon = "icons/swap",
                    .tint = CardActionTint::Hidden,
                    .section = CardActionSection::Battle,
                    .page = CardActionPage::Main,
                    .shortcut = "aFlip",
                    .checkable = false};
        case CardActionId::Peek:
            return {.context = "CardMenu",
                    .text = QT_TRANSLATE_NOOP("CardMenu", "&Peek at card face"),
                    .shortText = nullptr,
                    .icon = "icons/view",
                    .tint = CardActionTint::Hidden,
                    .section = CardActionSection::Battle,
                    .page = CardActionPage::Main,
                    .shortcut = "aPeek",
                    .checkable = false};
        case CardActionId::Clone:
            return {.context = "CardMenu",
                    .text = QT_TRANSLATE_NOOP("CardMenu", "&Clone"),
                    .shortText = nullptr,
                    .icon = "icons/increment",
                    .tint = CardActionTint::Positive,
                    .section = CardActionSection::Move,
                    .page = CardActionPage::Main,
                    .shortcut = "aClone",
                    .checkable = false};
        case CardActionId::Play:
            return {.context = "CardMenu",
                    .text = QT_TRANSLATE_NOOP("CardMenu", "&Play"),
                    .shortText = nullptr,
                    .icon = "icons/arrow_right",
                    .tint = CardActionTint::Positive,
                    .section = CardActionSection::Battle,
                    .page = CardActionPage::Main,
                    .shortcut = "aPlay",
                    .checkable = false};
        case CardActionId::PlayFacedown:
            return {.context = "CardMenu",
                    .text = QT_TRANSLATE_NOOP("CardMenu", "Play &Face Down"),
                    .shortText = nullptr,
                    .icon = "icons/arrow_right",
                    .tint = CardActionTint::Hidden,
                    .section = CardActionSection::Battle,
                    .page = CardActionPage::Main,
                    .shortcut = "aPlayFacedown",
                    .checkable = false};
        case CardActionId::Hide:
            return {.context = "CardMenu",
                    .text = QT_TRANSLATE_NOOP("CardMenu", "&Hide"),
                    .shortText = nullptr,
                    .icon = "icons/arrow_left",
                    .tint = CardActionTint::Informational,
                    .section = CardActionSection::Battle,
                    .page = CardActionPage::Main,
                    .shortcut = "aHide",
                    .checkable = false};
        case CardActionId::Attach:
            return {.context = "CardMenu",
                    .text = QT_TRANSLATE_NOOP("CardMenu", "Attac&h to card..."),
                    .shortText = nullptr,
                    .icon = "icons/pin",
                    .tint = CardActionTint::Positive,
                    .section = CardActionSection::Attach,
                    .page = CardActionPage::Main,
                    .shortcut = "aAttach",
                    .checkable = false};
        case CardActionId::Unattach:
            return {.context = "CardMenu",
                    .text = QT_TRANSLATE_NOOP("CardMenu", "Unattac&h"),
                    .shortText = nullptr,
                    .icon = "icons/arrow_undo",
                    .tint = CardActionTint::Negative,
                    .section = CardActionSection::Attach,
                    .page = CardActionPage::Main,
                    .shortcut = "aUnattach",
                    .checkable = false};
        case CardActionId::DrawArrow:
            return {.context = "CardMenu",
                    .text = QT_TRANSLATE_NOOP("CardMenu", "&Draw arrow..."),
                    .shortText = nullptr,
                    .icon = "icons/share",
                    .tint = CardActionTint::Marked,
                    .section = CardActionSection::Attach,
                    .page = CardActionPage::Main,
                    .shortcut = "aDrawArrow",
                    .checkable = false};
        case CardActionId::SetAnnotation:
            return {.context = "CardMenu",
                    .text = QT_TRANSLATE_NOOP("CardMenu", "&Set annotation..."),
                    .shortText = nullptr,
                    .icon = "icons/pencil",
                    .tint = CardActionTint::Marked,
                    .section = CardActionSection::Power,
                    .page = CardActionPage::Main,
                    .shortcut = "aSetAnnotation",
                    .checkable = false};
        case CardActionId::ReduceLifeByPower:
            return {.context = "CardMenu",
                    .text = QT_TRANSLATE_NOOP("CardMenu", "Reduce life by power"),
                    .shortText = QT_TRANSLATE_NOOP("CardMenu", "Reduce life"),
                    .icon = "icons/arrow_down",
                    .tint = CardActionTint::Negative,
                    .section = CardActionSection::Life,
                    .page = CardActionPage::Main,
                    .shortcut = "aReduceLifeByPower",
                    .checkable = false};
        case CardActionId::SelectAll:
            return {.context = "CardMenu",
                    .text = QT_TRANSLATE_NOOP("CardMenu", "&Select All"),
                    .shortText = nullptr,
                    .icon = "icons/search",
                    .tint = CardActionTint::Informational,
                    .section = CardActionSection::Select,
                    .page = CardActionPage::Main,
                    .shortcut = "aSelectAll",
                    .checkable = false};
        case CardActionId::SelectRow:
            return {.context = "CardMenu",
                    .text = QT_TRANSLATE_NOOP("CardMenu", "S&elect Row"),
                    .shortText = nullptr,
                    .icon = "icons/filter",
                    .tint = CardActionTint::Informational,
                    .section = CardActionSection::Select,
                    .page = CardActionPage::Main,
                    .shortcut = "aSelectRow",
                    .checkable = false};
        case CardActionId::SelectColumn:
            return {.context = "CardMenu",
                    .text = QT_TRANSLATE_NOOP("CardMenu", "S&elect Column"),
                    .shortText = nullptr,
                    .icon = "icons/filter",
                    .tint = CardActionTint::Informational,
                    .section = CardActionSection::Select,
                    .page = CardActionPage::Main,
                    .shortcut = "aSelectColumn",
                    .checkable = false};
        case CardActionId::RevealToAll:
            return {.context = "CardMenu",
                    .text = QT_TRANSLATE_NOOP("CardMenu", "&All players"),
                    .shortText = nullptr,
                    .icon = "icons/share",
                    .tint = CardActionTint::Informational,
                    .section = CardActionSection::Reveal,
                    .page = CardActionPage::Move,
                    .shortcut = "aRevealToAll",
                    .checkable = false};
        case CardActionId::RevealToPlayer:
            return {.context = "CardMenu",
                    .text = "",
                    .shortText = nullptr,
                    .icon = "icons/player",
                    .tint = CardActionTint::Informational,
                    .section = CardActionSection::Reveal,
                    .page = CardActionPage::Move,
                    .shortcut = "",
                    .checkable = false};
        case CardActionId::MoveToTopLibrary:
            return {.context = "MoveMenu",
                    .text = QT_TRANSLATE_NOOP("MoveMenu", "&Top of library in random order"),
                    .shortText = QT_TRANSLATE_NOOP("MoveMenu", "Top of library"),
                    .icon = "icons/arrow_to_top",
                    .tint = CardActionTint::Movement,
                    .section = CardActionSection::Move,
                    .page = CardActionPage::Move,
                    .shortcut = "aMoveToTopLibrary",
                    .checkable = false};
        case CardActionId::MoveToXFromTop:
            return {.context = "MoveMenu",
                    .text = QT_TRANSLATE_NOOP("MoveMenu", "X cards from the top of library..."),
                    .shortText = QT_TRANSLATE_NOOP("MoveMenu", "X from top..."),
                    .icon = "icons/search",
                    .tint = CardActionTint::Movement,
                    .section = CardActionSection::Move,
                    .page = CardActionPage::Move,
                    .shortcut = "",
                    .checkable = false};
        case CardActionId::MoveToBottomLibrary:
            return {.context = "MoveMenu",
                    .text = QT_TRANSLATE_NOOP("MoveMenu", "&Bottom of library in random order"),
                    .shortText = QT_TRANSLATE_NOOP("MoveMenu", "Bottom of library"),
                    .icon = "icons/arrow_to_bottom",
                    .tint = CardActionTint::Movement,
                    .section = CardActionSection::Move,
                    .page = CardActionPage::Move,
                    .shortcut = "aMoveToBottomLibrary",
                    .checkable = false};
        case CardActionId::MoveToTable:
            return {.context = "MoveMenu",
                    .text = QT_TRANSLATE_NOOP("MoveMenu", "T&able"),
                    .shortText = QT_TRANSLATE_NOOP("MoveMenu", "Table"),
                    .icon = "icons/player",
                    .tint = CardActionTint::Positive,
                    .section = CardActionSection::Move,
                    .page = CardActionPage::Move,
                    .shortcut = "aMoveToTable",
                    .checkable = false};
        case CardActionId::MoveToHand:
            return {.context = "MoveMenu",
                    .text = QT_TRANSLATE_NOOP("MoveMenu", "&Hand"),
                    .shortText = QT_TRANSLATE_NOOP("MoveMenu", "Hand"),
                    .icon = "icons/arrow_left",
                    .tint = CardActionTint::Positive,
                    .section = CardActionSection::Move,
                    .page = CardActionPage::Move,
                    .shortcut = "aMoveToHand",
                    .checkable = false};
        case CardActionId::MoveToGraveyard:
            return {.context = "MoveMenu",
                    .text = QT_TRANSLATE_NOOP("MoveMenu", "&Graveyard"),
                    .shortText = QT_TRANSLATE_NOOP("MoveMenu", "Graveyard"),
                    .icon = "icons/arrow_down",
                    .tint = CardActionTint::Negative,
                    .section = CardActionSection::Move,
                    .page = CardActionPage::Move,
                    .shortcut = "aMoveToGraveyard",
                    .checkable = false};
        case CardActionId::MoveToExile:
            return {.context = "MoveMenu",
                    .text = QT_TRANSLATE_NOOP("MoveMenu", "&Exile"),
                    .shortText = QT_TRANSLATE_NOOP("MoveMenu", "Exile"),
                    .icon = "icons/arrow_right",
                    .tint = CardActionTint::Informational,
                    .section = CardActionSection::Move,
                    .page = CardActionPage::Move,
                    .shortcut = "aMoveToExile",
                    .checkable = false};
        case CardActionId::PtIncreasePower:
            return {.context = "PtMenu",
                    .text = QT_TRANSLATE_NOOP("PtMenu", "&Increase power"),
                    .shortText = nullptr,
                    .icon = "icons/increment",
                    .tint = CardActionTint::Positive,
                    .section = CardActionSection::Power,
                    .page = CardActionPage::Counter,
                    .shortcut = "aIncP",
                    .checkable = false};
        case CardActionId::PtDecreasePower:
            return {.context = "PtMenu",
                    .text = QT_TRANSLATE_NOOP("PtMenu", "&Decrease power"),
                    .shortText = nullptr,
                    .icon = "icons/decrement",
                    .tint = CardActionTint::Negative,
                    .section = CardActionSection::Power,
                    .page = CardActionPage::Counter,
                    .shortcut = "aDecP",
                    .checkable = false};
        case CardActionId::PtIncreaseToughness:
            return {.context = "PtMenu",
                    .text = QT_TRANSLATE_NOOP("PtMenu", "I&ncrease toughness"),
                    .shortText = nullptr,
                    .icon = "icons/increment",
                    .tint = CardActionTint::Positive,
                    .section = CardActionSection::Power,
                    .page = CardActionPage::Counter,
                    .shortcut = "aIncT",
                    .checkable = false};
        case CardActionId::PtDecreaseToughness:
            return {.context = "PtMenu",
                    .text = QT_TRANSLATE_NOOP("PtMenu", "D&ecrease toughness"),
                    .shortText = nullptr,
                    .icon = "icons/decrement",
                    .tint = CardActionTint::Negative,
                    .section = CardActionSection::Power,
                    .page = CardActionPage::Counter,
                    .shortcut = "aDecT",
                    .checkable = false};
        case CardActionId::PtIncreaseBoth:
            return {.context = "PtMenu",
                    .text = QT_TRANSLATE_NOOP("PtMenu", "In&crease power and toughness"),
                    .shortText = nullptr,
                    .icon = "icons/increment",
                    .tint = CardActionTint::Positive,
                    .section = CardActionSection::Power,
                    .page = CardActionPage::Counter,
                    .shortcut = "aIncPT",
                    .checkable = false};
        case CardActionId::PtDecreaseBoth:
            return {.context = "PtMenu",
                    .text = QT_TRANSLATE_NOOP("PtMenu", "Dec&rease power and toughness"),
                    .shortText = nullptr,
                    .icon = "icons/decrement",
                    .tint = CardActionTint::Negative,
                    .section = CardActionSection::Power,
                    .page = CardActionPage::Counter,
                    .shortcut = "aDecPT",
                    .checkable = false};
        case CardActionId::PtFlowPowerToToughness:
            return {.context = "PtMenu",
                    .text = QT_TRANSLATE_NOOP("PtMenu", "Increase power and decrease toughness"),
                    .shortText = nullptr,
                    .icon = "icons/swap",
                    .tint = CardActionTint::Movement,
                    .section = CardActionSection::Power,
                    .page = CardActionPage::Counter,
                    .shortcut = "aFlowP",
                    .checkable = false};
        case CardActionId::PtFlowToughnessToPower:
            return {.context = "PtMenu",
                    .text = QT_TRANSLATE_NOOP("PtMenu", "Decrease power and increase toughness"),
                    .shortText = nullptr,
                    .icon = "icons/swap",
                    .tint = CardActionTint::Movement,
                    .section = CardActionSection::Power,
                    .page = CardActionPage::Counter,
                    .shortcut = "aFlowT",
                    .checkable = false};
        case CardActionId::PtSet:
            return {.context = "PtMenu",
                    .text = QT_TRANSLATE_NOOP("PtMenu", "Set &power and toughness..."),
                    .shortText = QT_TRANSLATE_NOOP("PtMenu", "Set power and toughness..."),
                    .icon = "icons/pencil",
                    .tint = CardActionTint::Marked,
                    .section = CardActionSection::Power,
                    .page = CardActionPage::Counter,
                    .shortcut = "aSetPT",
                    .checkable = false};
        case CardActionId::PtReset:
            return {.context = "PtMenu",
                    .text = QT_TRANSLATE_NOOP("PtMenu", "Reset p&ower and toughness"),
                    .shortText = QT_TRANSLATE_NOOP("PtMenu", "Reset power and toughness"),
                    .icon = "icons/reload",
                    .tint = CardActionTint::Informational,
                    .section = CardActionSection::Power,
                    .page = CardActionPage::Counter,
                    .shortcut = "aResetPT",
                    .checkable = false};
        case CardActionId::AddCounter:
            // The counter name is inserted by cardActionLabel; the short form is the panel button.
            return {.context = "CardMenu",
                    .text = QT_TRANSLATE_NOOP("CardMenu", "&Add counter (%1)"),
                    .shortText = QT_TRANSLATE_NOOP("CardMenu", "Add"),
                    .icon = "",
                    .tint = CardActionTint::Neutral,
                    .section = CardActionSection::Counter,
                    .page = CardActionPage::Counter,
                    .shortcut = "",
                    .checkable = false};
        case CardActionId::RemoveCounter:
            return {.context = "CardMenu",
                    .text = QT_TRANSLATE_NOOP("CardMenu", "&Remove counter (%1)"),
                    .shortText = QT_TRANSLATE_NOOP("CardMenu", "Remove"),
                    .icon = "",
                    .tint = CardActionTint::Neutral,
                    .section = CardActionSection::Counter,
                    .page = CardActionPage::Counter,
                    .shortcut = "",
                    .checkable = false};
        case CardActionId::SetCounter:
            return {.context = "CardMenu",
                    .text = QT_TRANSLATE_NOOP("CardMenu", "&Set counters (%1)..."),
                    .shortText = QT_TRANSLATE_NOOP("CardMenu", "Set..."),
                    .icon = "",
                    .tint = CardActionTint::Neutral,
                    .section = CardActionSection::Counter,
                    .page = CardActionPage::Counter,
                    .shortcut = "",
                    .checkable = false};
        case CardActionId::CreateRelatedToken:
            return {.context = "CardMenu",
                    .text = QT_TRANSLATE_NOOP("CardMenu", "Token: %1"),
                    .shortText = nullptr,
                    .icon = "icons/dragon",
                    .tint = CardActionTint::Positive,
                    .section = CardActionSection::Related,
                    .page = CardActionPage::Token,
                    .shortcut = "",
                    .checkable = false};
        case CardActionId::CreateAllRelatedTokens:
            return {.context = "CardMenu",
                    .text = QT_TRANSLATE_NOOP("CardMenu", "All tokens"),
                    .shortText = nullptr,
                    .icon = "icons/dragon",
                    .tint = CardActionTint::Positive,
                    .section = CardActionSection::Related,
                    .page = CardActionPage::Token,
                    .shortcut = "aCreateRelatedTokens",
                    .checkable = false};
        case CardActionId::ViewRelatedCard:
            return {.context = "CardMenu",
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

const QStringList &counterColorWords()
{
    static const QStringList words = {QStringLiteral("Red"),  QStringLiteral("Yellow"), QStringLiteral("Green"),
                                      QStringLiteral("Cyan"), QStringLiteral("Purple"), QStringLiteral("Magenta")};
    return words;
}

void appendMoveActions(QList<CardActionRef> &refs)
{
    refs.append({CardActionId::MoveToTopLibrary});
    refs.append({CardActionId::MoveToXFromTop});
    refs.append({CardActionId::MoveToBottomLibrary});
    refs.append({CardActionId::MoveToTable});
    refs.append({CardActionId::MoveToHand});
    refs.append({CardActionId::MoveToGraveyard});
    refs.append({CardActionId::MoveToExile});
}

void appendRevealActions(QList<CardActionRef> &refs, const CardActionContext &context)
{
    refs.append({CardActionId::RevealToAll});
    for (const RevealTarget &target : context.revealTargets) {
        refs.append({.id = CardActionId::RevealToPlayer, .variant = target.playerId});
    }
}

void appendPowerActions(QList<CardActionRef> &refs)
{
    refs.append({CardActionId::PtIncreasePower});
    refs.append({CardActionId::PtDecreasePower});
    refs.append({CardActionId::PtFlowPowerToToughness});
    refs.append({CardActionId::PtIncreaseToughness});
    refs.append({CardActionId::PtDecreaseToughness});
    refs.append({CardActionId::PtFlowToughnessToPower});
    refs.append({CardActionId::PtIncreaseBoth});
    refs.append({CardActionId::PtDecreaseBoth});
    refs.append({CardActionId::PtSet});
    refs.append({CardActionId::PtReset});
}

void appendCounterActions(QList<CardActionRef> &refs, const CardActionContext &context)
{
    for (int i = 0; i < context.counterNames.size(); ++i) {
        refs.append({.id = CardActionId::AddCounter, .variant = i});
        if (context.counters.contains(i)) {
            refs.append({.id = CardActionId::RemoveCounter, .variant = i});
        }
        refs.append({.id = CardActionId::SetCounter, .variant = i});
    }
}

void appendRelatedViewActions(QList<CardActionRef> &refs, const CardActionContext &context)
{
    for (int i = 0; i < context.related.size(); ++i) {
        refs.append({.id = CardActionId::ViewRelatedCard, .variant = i});
    }
}

void appendRelatedTokenActions(QList<CardActionRef> &refs, const CardActionContext &context)
{
    if (context.related.isEmpty()) {
        return;
    }
    if (context.related.size() == 1) {
        // A single relation uses the "all tokens" action so it keeps the
        // Player/aCreateRelatedTokens shortcut, as the menu always did.
        refs.append({.id = CardActionId::CreateAllRelatedTokens, .variant = 0});
        return;
    }
    for (int i = 0; i < context.related.size(); ++i) {
        refs.append({.id = CardActionId::CreateRelatedToken, .variant = i});
    }
    refs.append({CardActionId::CreateAllRelatedTokens});
}

QString relationTokenLabel(const CardRelation &relation, const QString &displayName)
{
    if (relation.doesAttach()) {
        return relation.doesTransform()
                   ? QCoreApplication::translate("CardMenu", "Token: Transform into \"%1\"").arg(displayName)
                   : QCoreApplication::translate("CardMenu", "Token: Attach to \"%1\"").arg(displayName);
    }
    if (relation.isVariableCount) {
        return QCoreApplication::translate("CardMenu", "Token: X %1").arg(displayName);
    }
    if (relation.defaultCount != 1) {
        return QCoreApplication::translate("CardMenu", "Token: %1x %2").arg(relation.defaultCount).arg(displayName);
    }
    return QCoreApplication::translate("CardMenu", "Token: %1").arg(displayName);
}
} // namespace

CardZoneKind cardZoneKindForName(const QString &zoneName)
{
    if (zoneName.isEmpty()) {
        return CardZoneKind::NoZone;
    }
    if (zoneName == QLatin1String(ZoneNames::TABLE)) {
        return CardZoneKind::Table;
    }
    if (zoneName == QLatin1String(ZoneNames::STACK)) {
        return CardZoneKind::Stack;
    }
    if (zoneName == QLatin1String(ZoneNames::GRAVE) || zoneName == QLatin1String(ZoneNames::EXILE)) {
        return CardZoneKind::GraveOrExile;
    }
    if (zoneName == QLatin1String(ZoneNames::HAND)) {
        return CardZoneKind::Hand;
    }
    return CardZoneKind::OtherZone;
}

QList<RelatedCardEntry> resolveRelatedCards(const ExactCard &card)
{
    QList<RelatedCardEntry> resolved;
    if (card.isEmpty()) {
        return resolved;
    }

    const QList<CardRelation> relations = card.getInfo().getAllRelatedCards();
    for (int i = 0; i < relations.size(); ++i) {
        ExactCard related = CardDatabaseManager::query()->getCardFromSameSet(relations[i].name, card.getPrinting());
        if (!related) {
            related = CardDatabaseManager::query()->getCard(CardRef{relations[i].name});
        }
        if (!related) {
            continue;
        }
        const QString displayName = related.getInfo().getPowTough().isEmpty()
                                        ? related.getName()
                                        : related.getInfo().getPowTough() + " " + related.getName();
        resolved.append({.relationIndex = i, .relation = relations[i], .displayName = displayName});
    }
    return resolved;
}

QList<CardActionRef> cardActionsFor(const CardActionContext &context)
{
    QList<CardActionRef> refs;

    // A read-only reveal window offers inspection only, whatever the role says.
    if (context.revealed) {
        refs.append({CardActionId::Hide});
        refs.append({CardActionId::Clone});
        refs.append({CardActionId::SelectAll});
        refs.append({CardActionId::SelectColumn});
        appendRelatedViewActions(refs, context);
        return refs;
    }

    // A card without a zone has no zone actions; its menu is only the move list.
    if (context.zone == CardZoneKind::NoZone) {
        if (context.canModify) {
            appendMoveActions(refs);
        }
        return refs;
    }

    if (!context.canModify) {
        // Someone else's card: the same inspect-only set, without Hide.
        refs.append({CardActionId::DrawArrow});
        refs.append({CardActionId::Clone});
        if (context.zone == CardZoneKind::Table) {
            refs.append({CardActionId::ReduceLifeByPower});
        }
        refs.append({CardActionId::SelectAll});
        if (context.zone == CardZoneKind::Table) {
            refs.append({CardActionId::SelectRow});
        }
        if (context.zone == CardZoneKind::GraveOrExile || context.isViewZone) {
            refs.append({CardActionId::SelectColumn});
        }
        appendRelatedViewActions(refs, context);
        appendRelatedTokenActions(refs, context);
        return refs;
    }

    switch (context.zone) {
        case CardZoneKind::Table:
            refs.append({CardActionId::Tap});
            refs.append({CardActionId::DoesntUntap});
            refs.append({CardActionId::Flip});
            if (context.faceDown) {
                refs.append({CardActionId::Peek});
            }
            refs.append({CardActionId::Clone});
            appendMoveActions(refs);
            refs.append({CardActionId::Attach});
            if (context.attachedTo) {
                refs.append({CardActionId::Unattach});
            }
            refs.append({CardActionId::DrawArrow});
            appendPowerActions(refs);
            refs.append({CardActionId::SetAnnotation});
            refs.append({CardActionId::ReduceLifeByPower});
            refs.append({CardActionId::SelectAll});
            refs.append({CardActionId::SelectRow});
            appendCounterActions(refs, context);
            appendRelatedViewActions(refs, context);
            appendRelatedTokenActions(refs, context);
            break;
        case CardZoneKind::Stack:
            refs.append({CardActionId::Play});
            refs.append({CardActionId::PlayFacedown});
            refs.append({CardActionId::Clone});
            appendMoveActions(refs);
            refs.append({CardActionId::Attach});
            refs.append({CardActionId::DrawArrow});
            refs.append({CardActionId::SelectAll});
            appendRelatedViewActions(refs, context);
            appendRelatedTokenActions(refs, context);
            break;
        case CardZoneKind::GraveOrExile:
            refs.append({CardActionId::Play});
            refs.append({CardActionId::PlayFacedown});
            refs.append({CardActionId::Clone});
            appendMoveActions(refs);
            refs.append({CardActionId::Attach});
            refs.append({CardActionId::DrawArrow});
            refs.append({CardActionId::SelectAll});
            refs.append({CardActionId::SelectColumn});
            appendRelatedViewActions(refs, context);
            appendRelatedTokenActions(refs, context);
            break;
        case CardZoneKind::Hand:
            refs.append({CardActionId::Play});
            refs.append({CardActionId::PlayFacedown});
            appendRevealActions(refs, context);
            refs.append({CardActionId::Clone});
            appendMoveActions(refs);
            refs.append({CardActionId::Attach});
            refs.append({CardActionId::DrawArrow});
            refs.append({CardActionId::SelectAll});
            if (context.isViewZone) {
                refs.append({CardActionId::SelectColumn});
            }
            appendRelatedViewActions(refs, context);
            appendRelatedTokenActions(refs, context);
            break;
        case CardZoneKind::OtherZone:
            refs.append({CardActionId::Play});
            refs.append({CardActionId::PlayFacedown});
            appendRevealActions(refs, context);
            refs.append({CardActionId::Clone});
            appendMoveActions(refs);
            refs.append({CardActionId::SelectAll});
            if (context.isViewZone) {
                refs.append({CardActionId::SelectColumn});
            }
            appendRelatedViewActions(refs, context);
            break;
        case CardZoneKind::NoZone:
            // Handled before the switch: a zoneless card only gets its move list.
            break;
    }
    return refs;
}

CardActionSection cardActionSection(CardActionId id)
{
    return cardActionInfo(id).section;
}

CardActionPage cardActionPage(CardActionId id)
{
    return cardActionInfo(id).page;
}

bool cardActionIsCheckable(CardActionId id)
{
    return cardActionInfo(id).checkable;
}

bool cardActionIsPanelAction(CardActionId id)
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

bool cardActionOpensDialog(CardActionId id)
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

QString cardActionShortcutKey(const CardActionRef &ref)
{
    switch (ref.id) {
        case CardActionId::AddCounter: {
            const QStringList &words = counterColorWords();
            return words.value(ref.variant).isEmpty() ? QString()
                                                      : QStringLiteral("Player/aCC") + words.value(ref.variant);
        }
        case CardActionId::RemoveCounter: {
            const QStringList &words = counterColorWords();
            return words.value(ref.variant).isEmpty() ? QString()
                                                      : QStringLiteral("Player/aRC") + words.value(ref.variant);
        }
        case CardActionId::SetCounter: {
            const QStringList &words = counterColorWords();
            return words.value(ref.variant).isEmpty() ? QString()
                                                      : QStringLiteral("Player/aSC") + words.value(ref.variant);
        }
        default:
            break;
    }
    const QString key = QLatin1String(cardActionInfo(ref.id).shortcut);
    return key.isEmpty() ? QString() : QStringLiteral("Player/") + key;
}

QString cardActionIconKey(CardActionId id)
{
    return QLatin1String(cardActionInfo(id).icon);
}

CardActionTint cardActionTint(CardActionId id)
{
    return cardActionInfo(id).tint;
}

QString cardActionLabel(const CardActionRef &ref, const CardActionContext &context, CardActionLabelStyle style)
{
    const ActionInfo info = cardActionInfo(ref.id);

    switch (ref.id) {
        case CardActionId::RevealToPlayer:
            for (const RevealTarget &target : context.revealTargets) {
                if (target.playerId == ref.variant) {
                    return target.name;
                }
            }
            return {};
        case CardActionId::AddCounter:
        case CardActionId::RemoveCounter:
        case CardActionId::SetCounter: {
            if (style == CardActionLabelStyle::Button) {
                return QCoreApplication::translate(info.context, info.shortText);
            }
            const QString name = context.counterNames.value(ref.variant);
            return QCoreApplication::translate(info.context, info.text).arg(name);
        }
        case CardActionId::CreateRelatedToken: {
            if (ref.variant < 0 || ref.variant >= context.related.size()) {
                return {};
            }
            const RelatedCardEntry &entry = context.related.at(ref.variant);
            return relationTokenLabel(entry.relation, entry.displayName);
        }
        case CardActionId::CreateAllRelatedTokens: {
            if (context.related.size() == 1) {
                const RelatedCardEntry &entry = context.related.first();
                return relationTokenLabel(entry.relation, entry.displayName);
            }
            break;
        }
        case CardActionId::ViewRelatedCard: {
            if (ref.variant < 0 || ref.variant >= context.related.size()) {
                return {};
            }
            return context.related.at(ref.variant).relation.name;
        }
        default:
            break;
    }

    const char *source = style == CardActionLabelStyle::Button && info.shortText ? info.shortText : info.text;
    QString label = QCoreApplication::translate(info.context, source);
    if (style == CardActionLabelStyle::Button) {
        label.remove(QLatin1Char('&'));
    }
    return label;
}

const QList<CardActionId> &allCardActionIds()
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
} // namespace card_actions
