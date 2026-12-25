#include "card_action_ref.h"

#include "../../../client/settings/cache_settings.h"
#include "../../../client/settings/card_counter_settings.h"

#include <QCoreApplication>
#include <QStringList>
#include <QtGlobal>

namespace
{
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
    for (int i = 0; i < CARD_ACTION_COUNTER_COUNT; ++i) {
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

QList<CardActionRef> CardActionRef::actionsFor(const CardActionContext &context)
{
    QList<CardActionRef> refs;

    // A read-only reveal window offers inspection only, whatever the role says.
    if (context.isReveal) {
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

QString CardActionRef::shortcutKey() const
{
    QString counterPrefix;
    switch (id) {
        case CardActionId::AddCounter:
            counterPrefix = QStringLiteral("Player/aCC");
            break;
        case CardActionId::RemoveCounter:
            counterPrefix = QStringLiteral("Player/aRC");
            break;
        case CardActionId::SetCounter:
            counterPrefix = QStringLiteral("Player/aSC");
            break;
        default:
            break;
    }
    if (!counterPrefix.isEmpty()) {
        const QString word = counterColorWords().value(variant);
        return word.isEmpty() ? QString() : counterPrefix + word;
    }
    const QString key = QLatin1String(CardActions::cardActionInfo(id).shortcut);
    return key.isEmpty() ? QString() : QStringLiteral("Player/") + key;
}

QString CardActionRef::label(const CardActionContext &context, CardActionLabelStyle style) const
{
    const ActionInfo info = CardActions::cardActionInfo(id);

    switch (id) {
        case CardActionId::RevealToPlayer:
            for (const RevealTarget &target : context.revealTargets) {
                if (target.playerId == variant) {
                    return target.name;
                }
            }
            return {};
        case CardActionId::AddCounter:
        case CardActionId::RemoveCounter:
        case CardActionId::SetCounter: {
            if (style == CardActionLabelStyle::Button) {
                return QCoreApplication::translate(CardActions::translationContext(info.context), info.shortText);
            }
            const QString name = variant >= 0 && variant < CARD_ACTION_COUNTER_COUNT
                                     ? SettingsCache::instance().cardCounters().displayName(variant)
                                     : QString();
            return QCoreApplication::translate(CardActions::translationContext(info.context), info.text).arg(name);
        }
        case CardActionId::CreateRelatedToken: {
            if (variant < 0 || variant >= context.related.size()) {
                return {};
            }
            const RelatedCardEntry &entry = context.related.at(variant);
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
            if (variant < 0 || variant >= context.related.size()) {
                return {};
            }
            return context.related.at(variant).relation.name;
        }
        default:
            break;
    }

    const char *source = style == CardActionLabelStyle::Button && info.shortText ? info.shortText : info.text;
    return QCoreApplication::translate(CardActions::translationContext(info.context), source);
}
