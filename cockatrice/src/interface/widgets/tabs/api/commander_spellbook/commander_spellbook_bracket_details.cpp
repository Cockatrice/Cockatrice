#include "commander_spellbook_bracket_details.h"

#include <QCoreApplication>
#include <QUrl>

namespace
{
QString bracketTagLabel(const QString &tag)
{
    if (tag == QStringLiteral("B")) {
        return QCoreApplication::translate("CommanderSpellbook", "Banned (B)");
    }
    if (tag == QStringLiteral("R")) {
        return QCoreApplication::translate("CommanderSpellbook", "Ruthless (R)");
    }
    if (tag == QStringLiteral("S")) {
        return QCoreApplication::translate("CommanderSpellbook", "Spicy (S)");
    }
    if (tag == QStringLiteral("P")) {
        return QCoreApplication::translate("CommanderSpellbook", "Powerful (P)");
    }
    if (tag == QStringLiteral("O")) {
        return QCoreApplication::translate("CommanderSpellbook", "Oddball (O)");
    }
    if (tag == QStringLiteral("C")) {
        return QCoreApplication::translate("CommanderSpellbook", "Core (C)");
    }
    if (tag == QStringLiteral("E")) {
        return QCoreApplication::translate("CommanderSpellbook", "Exhibition (E)");
    }
    return tag;
}

QString comboUrl(const QString &id)
{
    if (id.isEmpty()) {
        return {};
    }
    return QStringLiteral("https://commanderspellbook.com/combo/%1")
        .arg(QString::fromLatin1(QUrl::toPercentEncoding(id)));
}

QString zoneLocationsLabel(const QStringList &zoneLocations)
{
    QStringList names;
    for (const QString &zone : zoneLocations) {
        const QString trimmed = zone.trimmed();
        if (trimmed.isEmpty()) {
            continue;
        }
        const QString code = trimmed.toUpper();
        if (code == QStringLiteral("B")) {
            names.append(QCoreApplication::translate("CommanderSpellbook", "Battlefield"));
        } else if (code == QStringLiteral("C")) {
            names.append(QCoreApplication::translate("CommanderSpellbook", "Command zone"));
        } else if (code == QStringLiteral("E")) {
            names.append(QCoreApplication::translate("CommanderSpellbook", "Exile"));
        } else if (code == QStringLiteral("G")) {
            names.append(QCoreApplication::translate("CommanderSpellbook", "Graveyard"));
        } else if (code == QStringLiteral("H")) {
            names.append(QCoreApplication::translate("CommanderSpellbook", "Hand"));
        } else if (code == QStringLiteral("L")) {
            names.append(QCoreApplication::translate("CommanderSpellbook", "Library"));
        } else if (code == QStringLiteral("S")) {
            names.append(QCoreApplication::translate("CommanderSpellbook", "Stack"));
        } else {
            names.append(trimmed);
        }
    }
    return names.join(QCoreApplication::translate("CommanderSpellbook", " or "));
}

QString ingredientLine(const QString &name,
                       const QString &missingName,
                       int quantity,
                       const QStringList &zones,
                       bool mustBeCommander)
{
    QStringList parts;
    QString label = name.isEmpty() ? missingName : name;
    if (quantity > 0) {
        label += QStringLiteral(" ×%1").arg(quantity);
    }
    parts.append(label);

    const QString zoneText = zoneLocationsLabel(zones);
    if (!zoneText.isEmpty()) {
        parts.append(zoneText);
    }
    if (mustBeCommander) {
        parts.append(QCoreApplication::translate("CommanderSpellbook", "must be commander"));
    }
    return parts.join(QStringLiteral(" — "));
}

QString useLine(const CommanderSpellbookVariantUse &use)
{
    return ingredientLine(use.card.name, QCoreApplication::translate("CommanderSpellbook", "Unknown card"),
                          use.quantity, use.zoneLocations, use.mustBeCommander);
}

QString requirementLine(const CommanderSpellbookVariantRequirement &requirement)
{
    return ingredientLine(requirement.templateResult.name,
                          QCoreApplication::translate("CommanderSpellbook", "Unknown template"), requirement.quantity,
                          requirement.zoneLocations, requirement.mustBeCommander);
}

QString produceLine(const CommanderSpellbookVariantProduce &produce)
{
    QString label = produce.feature.name.isEmpty()
                        ? QCoreApplication::translate("CommanderSpellbook", "Unknown feature")
                        : produce.feature.name;
    if (produce.quantity > 1) {
        label += QStringLiteral(" ×%1").arg(produce.quantity);
    }
    return label;
}

void appendTextLine(QStringList &lines, const QString &label, const QString &value)
{
    if (!value.trimmed().isEmpty()) {
        lines.append(QStringLiteral("%1: %2").arg(label, value));
    }
}

QStringList variantFields(const CommanderSpellbookVariantResult &variant)
{
    QStringList fields;

    if (!variant.manaNeeded.trimmed().isEmpty()) {
        fields.append(QCoreApplication::translate("CommanderSpellbook", "Mana needed: %1").arg(variant.manaNeeded));
    }
    if (variant.manaValueNeeded.has_value()) {
        fields.append(
            QCoreApplication::translate("CommanderSpellbook", "Mana value needed: %1").arg(*variant.manaValueNeeded));
    }
    appendTextLine(fields, QCoreApplication::translate("CommanderSpellbook", "Easy prerequisites"),
                   variant.easyPrerequisites);
    appendTextLine(fields, QCoreApplication::translate("CommanderSpellbook", "Notable prerequisites"),
                   variant.notablePrerequisites);
    appendTextLine(fields, QCoreApplication::translate("CommanderSpellbook", "Description"), variant.description);
    appendTextLine(fields, QCoreApplication::translate("CommanderSpellbook", "Notes"), variant.notes);
    if (variant.popularity.has_value()) {
        fields.append(QCoreApplication::translate("CommanderSpellbook", "Popularity: %1").arg(*variant.popularity));
    }
    if (variant.salt.has_value()) {
        QString saltText = QString::number(*variant.salt, 'f', 2);
        if (variant.saltVoteCount > 0) {
            const QString votes =
                variant.saltVoteCount == 1
                    ? QCoreApplication::translate("CommanderSpellbook", "1 vote")
                    : QCoreApplication::translate("CommanderSpellbook", "%1 votes").arg(variant.saltVoteCount);
            saltText = QCoreApplication::translate("CommanderSpellbook", "%1 (%2)").arg(saltText, votes);
        }
        fields.append(QCoreApplication::translate("CommanderSpellbook", "Salt: %1").arg(saltText));
    }
    if (!variant.bracketTag.trimmed().isEmpty()) {
        fields.append(
            QCoreApplication::translate("CommanderSpellbook", "Bracket: %1").arg(bracketTagLabel(variant.bracketTag)));
    }
    fields.append(QCoreApplication::translate("CommanderSpellbook", "Color identity: %1")
                      .arg(variant.identity.isEmpty() ? QCoreApplication::translate("CommanderSpellbook", "Colorless")
                                                      : variant.identity));

    return fields;
}

QStringList cardFlags(const CommanderSpellbookClassifiedCard &card)
{
    QStringList flags;
    if (card.banned) {
        flags.append(QCoreApplication::translate("CommanderSpellbook", "Banned"));
    }
    if (card.gameChanger) {
        flags.append(QCoreApplication::translate("CommanderSpellbook", "Game changer"));
    }
    if (card.massLandDenial) {
        flags.append(QCoreApplication::translate("CommanderSpellbook", "Mass land denial"));
    }
    if (card.extraTurn) {
        flags.append(QCoreApplication::translate("CommanderSpellbook", "Extra turn"));
    }
    return flags;
}

QString cardEvidenceText(const CommanderSpellbookClassifiedCard &card)
{
    QString label =
        card.card.name.isEmpty() ? QCoreApplication::translate("CommanderSpellbook", "Unknown card") : card.card.name;
    if (card.quantity > 0) {
        label += QStringLiteral(" ×%1").arg(card.quantity);
    }
    const QString flags = cardFlags(card).join(QStringLiteral(" · "));
    return flags.isEmpty() ? label : label + QStringLiteral(" — ") + flags;
}

template <typename Predicate>
void appendCardGroup(QList<BracketDetailsCardGroup> &groups,
                     const EstimateBracketResult &result,
                     const QString &title,
                     Predicate predicate)
{
    QStringList cards;
    for (const CommanderSpellbookClassifiedCard &card : result.cards) {
        if (predicate(card)) {
            cards.append(cardEvidenceText(card));
        }
    }
    if (!cards.isEmpty()) {
        groups.append(BracketDetailsCardGroup{.title = title, .cards = cards});
    }
}

QString comboTitle(const CommanderSpellbookClassifiedCombo &combo)
{
    QStringList names;
    for (const auto &use : combo.combo.uses) {
        if (use.card.name.isEmpty()) {
            continue;
        }
        QString name = use.card.name;
        if (use.quantity > 1) {
            name += QStringLiteral(" ×%1").arg(use.quantity);
        }
        names.append(name);
    }
    if (names.isEmpty()) {
        for (const auto &requirement : combo.combo.requirements) {
            if (requirement.templateResult.name.isEmpty()) {
                continue;
            }
            QString name = requirement.templateResult.name;
            if (requirement.quantity > 1) {
                name += QStringLiteral(" ×%1").arg(requirement.quantity);
            }
            names.append(name);
        }
    }
    if (!names.isEmpty()) {
        return names.join(QStringLiteral(" + "));
    }
    if (!combo.combo.id.isEmpty()) {
        return QCoreApplication::translate("CommanderSpellbook", "Combo %1").arg(combo.combo.id);
    }
    return QCoreApplication::translate("CommanderSpellbook", "Unnamed combo");
}

QString comboFlags(const CommanderSpellbookClassifiedCombo &combo)
{
    QStringList flags;
    if (combo.speed > 0) {
        flags.append(QCoreApplication::translate("CommanderSpellbook", "Speed %1").arg(combo.speed));
    }
    if (combo.relevant) {
        flags.append(QCoreApplication::translate("CommanderSpellbook", "Relevant"));
    }
    if (combo.borderlineRelevant) {
        flags.append(QCoreApplication::translate("CommanderSpellbook", "Borderline relevant"));
    }
    if (combo.definitelyTwoCard) {
        flags.append(QCoreApplication::translate("CommanderSpellbook", "Definitely two-card"));
    }
    if (combo.arguablyTwoCard) {
        flags.append(QCoreApplication::translate("CommanderSpellbook", "Arguably two-card"));
    }
    if (combo.extraTurn) {
        flags.append(QCoreApplication::translate("CommanderSpellbook", "Extra turns"));
    }
    if (combo.massLandDenial) {
        flags.append(QCoreApplication::translate("CommanderSpellbook", "Mass land denial"));
    }
    if (combo.lock) {
        flags.append(QCoreApplication::translate("CommanderSpellbook", "Lock"));
    }
    if (combo.skipTurns) {
        flags.append(QCoreApplication::translate("CommanderSpellbook", "Skips turns"));
    }
    if (combo.controlAllOpponents) {
        flags.append(QCoreApplication::translate("CommanderSpellbook", "Controls all opponents"));
    }
    if (combo.controlSomeOpponents) {
        flags.append(QCoreApplication::translate("CommanderSpellbook", "Controls some opponents"));
    }
    return flags.join(QStringLiteral(" · "));
}

BracketDetailsCombo comboModel(const CommanderSpellbookClassifiedCombo &combo)
{
    QStringList uses;
    for (const auto &use : combo.combo.uses) {
        uses.append(useLine(use));
    }
    QStringList requirements;
    for (const auto &requirement : combo.combo.requirements) {
        requirements.append(requirementLine(requirement));
    }
    QStringList produces;
    for (const auto &produce : combo.combo.produces) {
        produces.append(produceLine(produce));
    }
    return BracketDetailsCombo{
        .title = comboTitle(combo),
        .flags = comboFlags(combo),
        .uses = uses,
        .requirements = requirements,
        .produces = produces,
        .fields = variantFields(combo.combo),
        .url = comboUrl(combo.combo.id),
    };
}

} // namespace

BracketDetailsModel
BracketDetailsModel::build(const EstimateBracketResult &result, const QString &bracketName, const QString &explanation)
{
    QList<BracketDetailsCardGroup> cardGroups;
    appendCardGroup(cardGroups, result, QCoreApplication::translate("CommanderSpellbook", "Banned cards"),
                    [](const CommanderSpellbookClassifiedCard &card) { return card.banned; });
    appendCardGroup(cardGroups, result, QCoreApplication::translate("CommanderSpellbook", "Game-changing cards"),
                    [](const CommanderSpellbookClassifiedCard &card) { return card.gameChanger; });
    appendCardGroup(cardGroups, result, QCoreApplication::translate("CommanderSpellbook", "Mass land denial cards"),
                    [](const CommanderSpellbookClassifiedCard &card) { return card.massLandDenial; });
    appendCardGroup(cardGroups, result, QCoreApplication::translate("CommanderSpellbook", "Extra-turn cards"),
                    [](const CommanderSpellbookClassifiedCard &card) { return card.extraTurn; });

    QList<BracketDetailsCombo> combos;
    for (const CommanderSpellbookClassifiedCombo &combo : result.combos) {
        combos.append(comboModel(combo));
    }

    return BracketDetailsModel{
        .bracketName = bracketName.isEmpty() ? bracketTagLabel(result.bracketTag) : bracketName,
        .explanation = explanation,
        .cardGroups = cardGroups,
        .combos = combos,
    };
}
