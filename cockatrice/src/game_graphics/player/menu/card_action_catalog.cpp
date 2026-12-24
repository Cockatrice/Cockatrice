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
            return {"CardMenu",
                    "&Tap / Untap",
                    nullptr,
                    "icons/sync",
                    CardActionTint::Informational,
                    CardActionSection::Battle,
                    CardActionPage::Main,
                    "aTap",
                    false};
        case CardActionId::DoesntUntap:
            return {"CardMenu",
                    "Skip &untapping",
                    nullptr,
                    "icons/lock",
                    CardActionTint::Informational,
                    CardActionSection::Battle,
                    CardActionPage::Main,
                    "aDoesntUntap",
                    true};
        case CardActionId::Flip:
            return {"CardMenu",
                    "T&urn Over",
                    nullptr,
                    "icons/swap",
                    CardActionTint::Hidden,
                    CardActionSection::Battle,
                    CardActionPage::Main,
                    "aFlip",
                    false};
        case CardActionId::Peek:
            return {"CardMenu",
                    "&Peek at card face",
                    nullptr,
                    "icons/view",
                    CardActionTint::Hidden,
                    CardActionSection::Battle,
                    CardActionPage::Main,
                    "aPeek",
                    false};
        case CardActionId::Clone:
            return {"CardMenu",
                    "&Clone",
                    nullptr,
                    "icons/increment",
                    CardActionTint::Positive,
                    CardActionSection::Move,
                    CardActionPage::Main,
                    "aClone",
                    false};
        case CardActionId::Play:
            return {"CardMenu",
                    "&Play",
                    nullptr,
                    "icons/arrow_right",
                    CardActionTint::Positive,
                    CardActionSection::Battle,
                    CardActionPage::Main,
                    "aPlay",
                    false};
        case CardActionId::PlayFacedown:
            return {"CardMenu",           "Play &Face Down",      nullptr,
                    "icons/arrow_right",  CardActionTint::Hidden, CardActionSection::Battle,
                    CardActionPage::Main, "aPlayFacedown",        false};
        case CardActionId::Hide:
            return {"CardMenu",
                    "&Hide",
                    nullptr,
                    "icons/arrow_left",
                    CardActionTint::Informational,
                    CardActionSection::Battle,
                    CardActionPage::Main,
                    "aHide",
                    false};
        case CardActionId::Attach:
            return {"CardMenu",
                    "Attac&h to card...",
                    nullptr,
                    "icons/pin",
                    CardActionTint::Positive,
                    CardActionSection::Attach,
                    CardActionPage::Main,
                    "aAttach",
                    false};
        case CardActionId::Unattach:
            return {"CardMenu",
                    "Unattac&h",
                    nullptr,
                    "icons/arrow_undo",
                    CardActionTint::Negative,
                    CardActionSection::Attach,
                    CardActionPage::Main,
                    "aUnattach",
                    false};
        case CardActionId::DrawArrow:
            return {"CardMenu",           "&Draw arrow...",       nullptr,
                    "icons/share",        CardActionTint::Marked, CardActionSection::Attach,
                    CardActionPage::Main, "aDrawArrow",           false};
        case CardActionId::SetAnnotation:
            return {"CardMenu",           "&Set annotation...",   nullptr,
                    "icons/pencil",       CardActionTint::Marked, CardActionSection::Power,
                    CardActionPage::Main, "aSetAnnotation",       false};
        case CardActionId::ReduceLifeByPower:
            return {"CardMenu",           "Reduce life by power",   nullptr,
                    "icons/arrow_down",   CardActionTint::Negative, CardActionSection::Life,
                    CardActionPage::Main, "aReduceLifeByPower",     false};
        case CardActionId::SelectAll:
            return {"CardMenu",
                    "&Select All",
                    nullptr,
                    "icons/search",
                    CardActionTint::Informational,
                    CardActionSection::Select,
                    CardActionPage::Main,
                    "aSelectAll",
                    false};
        case CardActionId::SelectRow:
            return {"CardMenu",
                    "S&elect Row",
                    nullptr,
                    "icons/filter",
                    CardActionTint::Informational,
                    CardActionSection::Select,
                    CardActionPage::Main,
                    "aSelectRow",
                    false};
        case CardActionId::SelectColumn:
            return {"CardMenu",
                    "S&elect Column",
                    nullptr,
                    "icons/filter",
                    CardActionTint::Informational,
                    CardActionSection::Select,
                    CardActionPage::Main,
                    "aSelectColumn",
                    false};
        case CardActionId::RevealToAll:
            return {"CardMenu",
                    "&All players",
                    nullptr,
                    "icons/share",
                    CardActionTint::Informational,
                    CardActionSection::Reveal,
                    CardActionPage::Move,
                    "aRevealToAll",
                    false};
        case CardActionId::RevealToPlayer:
            return {"CardMenu",
                    "",
                    nullptr,
                    "icons/player",
                    CardActionTint::Informational,
                    CardActionSection::Reveal,
                    CardActionPage::Move,
                    "",
                    false};
        case CardActionId::MoveToTopLibrary:
            return {"MoveMenu",
                    "&Top of library in random order",
                    nullptr,
                    "icons/arrow_to_top",
                    CardActionTint::Movement,
                    CardActionSection::Move,
                    CardActionPage::Move,
                    "aMoveToTopLibrary",
                    false};
        case CardActionId::MoveToXFromTop:
            return {"MoveMenu",
                    "X cards from the top of library...",
                    "X from top...",
                    "icons/search",
                    CardActionTint::Movement,
                    CardActionSection::Move,
                    CardActionPage::Move,
                    "",
                    false};
        case CardActionId::MoveToBottomLibrary:
            return {"MoveMenu",
                    "&Bottom of library in random order",
                    "Bottom of library",
                    "icons/arrow_to_bottom",
                    CardActionTint::Movement,
                    CardActionSection::Move,
                    CardActionPage::Move,
                    "aMoveToBottomLibrary",
                    false};
        case CardActionId::MoveToTable:
            return {"MoveMenu",
                    "T&able",
                    "Table",
                    "icons/player",
                    CardActionTint::Positive,
                    CardActionSection::Move,
                    CardActionPage::Move,
                    "aMoveToTable",
                    false};
        case CardActionId::MoveToHand:
            return {"MoveMenu",
                    "&Hand",
                    "Hand",
                    "icons/arrow_left",
                    CardActionTint::Positive,
                    CardActionSection::Move,
                    CardActionPage::Move,
                    "aMoveToHand",
                    false};
        case CardActionId::MoveToGraveyard:
            return {"MoveMenu",
                    "&Graveyard",
                    "Graveyard",
                    "icons/arrow_down",
                    CardActionTint::Negative,
                    CardActionSection::Move,
                    CardActionPage::Move,
                    "aMoveToGraveyard",
                    false};
        case CardActionId::MoveToExile:
            return {"MoveMenu",
                    "&Exile",
                    "Exile",
                    "icons/arrow_right",
                    CardActionTint::Informational,
                    CardActionSection::Move,
                    CardActionPage::Move,
                    "aMoveToExile",
                    false};
        case CardActionId::PtIncreasePower:
            return {"PtMenu",
                    "&Increase power",
                    nullptr,
                    "icons/increment",
                    CardActionTint::Positive,
                    CardActionSection::Power,
                    CardActionPage::Counter,
                    "aIncP",
                    false};
        case CardActionId::PtDecreasePower:
            return {"PtMenu",
                    "&Decrease power",
                    nullptr,
                    "icons/decrement",
                    CardActionTint::Negative,
                    CardActionSection::Power,
                    CardActionPage::Counter,
                    "aDecP",
                    false};
        case CardActionId::PtIncreaseToughness:
            return {"PtMenu",
                    "I&ncrease toughness",
                    nullptr,
                    "icons/increment",
                    CardActionTint::Positive,
                    CardActionSection::Power,
                    CardActionPage::Counter,
                    "aIncT",
                    false};
        case CardActionId::PtDecreaseToughness:
            return {"PtMenu",
                    "D&ecrease toughness",
                    nullptr,
                    "icons/decrement",
                    CardActionTint::Negative,
                    CardActionSection::Power,
                    CardActionPage::Counter,
                    "aDecT",
                    false};
        case CardActionId::PtIncreaseBoth:
            return {"PtMenu",
                    "In&crease power and toughness",
                    nullptr,
                    "icons/increment",
                    CardActionTint::Positive,
                    CardActionSection::Power,
                    CardActionPage::Counter,
                    "aIncPT",
                    false};
        case CardActionId::PtDecreaseBoth:
            return {"PtMenu",
                    "Dec&rease power and toughness",
                    nullptr,
                    "icons/decrement",
                    CardActionTint::Negative,
                    CardActionSection::Power,
                    CardActionPage::Counter,
                    "aDecPT",
                    false};
        case CardActionId::PtFlowPowerToToughness:
            return {"PtMenu",
                    "Increase power and decrease toughness",
                    nullptr,
                    "icons/swap",
                    CardActionTint::Movement,
                    CardActionSection::Power,
                    CardActionPage::Counter,
                    "aFlowP",
                    false};
        case CardActionId::PtFlowToughnessToPower:
            return {"PtMenu",
                    "Decrease power and increase toughness",
                    nullptr,
                    "icons/swap",
                    CardActionTint::Movement,
                    CardActionSection::Power,
                    CardActionPage::Counter,
                    "aFlowT",
                    false};
        case CardActionId::PtSet:
            return {"PtMenu",
                    "Set &power and toughness...",
                    "Set power and toughness...",
                    "icons/pencil",
                    CardActionTint::Marked,
                    CardActionSection::Power,
                    CardActionPage::Counter,
                    "aSetPT",
                    false};
        case CardActionId::PtReset:
            return {"PtMenu",
                    "Reset p&ower and toughness",
                    "Reset power and toughness",
                    "icons/reload",
                    CardActionTint::Informational,
                    CardActionSection::Power,
                    CardActionPage::Counter,
                    "aResetPT",
                    false};
        case CardActionId::AddCounter:
            // The counter name is inserted by cardActionLabel; the short form is the panel button.
            return {"CardMenu",
                    "&Add counter (%1)",
                    "Add",
                    "",
                    CardActionTint::Neutral,
                    CardActionSection::Counter,
                    CardActionPage::Counter,
                    "",
                    false};
        case CardActionId::RemoveCounter:
            return {"CardMenu",
                    "&Remove counter (%1)",
                    "Remove",
                    "",
                    CardActionTint::Neutral,
                    CardActionSection::Counter,
                    CardActionPage::Counter,
                    "",
                    false};
        case CardActionId::SetCounter:
            return {"CardMenu",
                    "&Set counters (%1)...",
                    "Set...",
                    "",
                    CardActionTint::Neutral,
                    CardActionSection::Counter,
                    CardActionPage::Counter,
                    "",
                    false};
        case CardActionId::CreateRelatedToken:
            return {"CardMenu",
                    "Token: %1",
                    nullptr,
                    "icons/dragon",
                    CardActionTint::Positive,
                    CardActionSection::Related,
                    CardActionPage::Token,
                    "",
                    false};
        case CardActionId::CreateAllRelatedTokens:
            return {"CardMenu",
                    "All tokens",
                    nullptr,
                    "icons/dragon",
                    CardActionTint::Positive,
                    CardActionSection::Related,
                    CardActionPage::Token,
                    "aCreateRelatedTokens",
                    false};
        case CardActionId::ViewRelatedCard:
            return {"CardMenu",
                    "",
                    nullptr,
                    "icons/info",
                    CardActionTint::Informational,
                    CardActionSection::Related,
                    CardActionPage::Token,
                    "",
                    false};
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
        refs.append({CardActionId::RevealToPlayer, target.playerId});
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
        refs.append({CardActionId::AddCounter, i});
        if (context.counters.contains(i)) {
            refs.append({CardActionId::RemoveCounter, i});
        }
        refs.append({CardActionId::SetCounter, i});
    }
}

void appendRelatedViewActions(QList<CardActionRef> &refs, const CardActionContext &context)
{
    for (int i = 0; i < context.related.size(); ++i) {
        refs.append({CardActionId::ViewRelatedCard, i});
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
        refs.append({CardActionId::CreateAllRelatedTokens, 0});
        return;
    }
    for (int i = 0; i < context.related.size(); ++i) {
        refs.append({CardActionId::CreateRelatedToken, i});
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
        resolved.append({i, relations[i], displayName});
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
