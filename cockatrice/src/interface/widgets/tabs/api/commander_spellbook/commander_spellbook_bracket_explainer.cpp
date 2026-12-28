#include "commander_spellbook_bracket_explainer.h"

#include "api_response/commander_spellbook_classified_card.h"
#include "api_response/commander_spellbook_classified_combo.h"
#include "api_response/commander_spellbook_estimate_bracket_result.h"

#include <QCoreApplication>
#include <QList>
#include <QString>
#include <QStringList>

namespace
{
constexpr int maxListedCardNames = 5;

using CardPointerList = QList<const CommanderSpellbookClassifiedCard *>;
using ComboPointerList = QList<const CommanderSpellbookClassifiedCombo *>;

template <typename Predicate>
CardPointerList filterCards(const QList<CommanderSpellbookClassifiedCard> &cards, Predicate predicate)
{
    CardPointerList matches;
    for (const auto &card : cards) {
        if (predicate(card)) {
            matches.append(&card);
        }
    }
    return matches;
}

template <typename Predicate>
ComboPointerList filterCombos(const QList<CommanderSpellbookClassifiedCombo> &combos, Predicate predicate)
{
    ComboPointerList matches;
    for (const auto &combo : combos) {
        if (predicate(combo)) {
            matches.append(&combo);
        }
    }
    return matches;
}

int totalQuantity(const CardPointerList &cards)
{
    int total = 0;
    for (const auto *card : cards) {
        total += card->quantity;
    }
    return total;
}

QString cardNames(const CardPointerList &cards)
{
    QStringList names;
    for (int i = 0; i < cards.size() && i < maxListedCardNames; ++i) {
        names.append(cards.at(i)->card.name);
    }

    if (cards.size() > maxListedCardNames) {
        names.append(
            QCoreApplication::translate("CommanderSpellbook", "and %1 more").arg(cards.size() - maxListedCardNames));
    }

    return names.join(QStringLiteral(", "));
}
} // namespace

BracketExplanation BracketExplainer::explain(const EstimateBracketResult &r)
{
    BracketExplanation out;
    out.bracket = r.bracketTag;

    const CardPointerList gameChangerCards =
        filterCards(r.cards, [](const CommanderSpellbookClassifiedCard &card) { return card.gameChanger; });
    if (!gameChangerCards.isEmpty()) {
        out.sections.append(BracketExplanationSection{
            .title = QCoreApplication::translate("CommanderSpellbook", "Game-changing cards"),
            .bulletPoints = {QCoreApplication::translate("CommanderSpellbook",
                                                         "Your deck contains %1 game-changing cards, such as %2.")
                                 .arg(totalQuantity(gameChangerCards))
                                 .arg(cardNames(gameChangerCards))},
        });
    }

    const CardPointerList extraTurnCards =
        filterCards(r.cards, [](const CommanderSpellbookClassifiedCard &card) { return card.extraTurn; });
    const ComboPointerList extraTurnCombos =
        filterCombos(r.combos, [](const CommanderSpellbookClassifiedCombo &combo) { return combo.extraTurn; });
    if (!extraTurnCards.isEmpty() || !extraTurnCombos.isEmpty()) {
        QStringList bulletPoints;
        if (!extraTurnCards.isEmpty()) {
            bulletPoints << QCoreApplication::translate("CommanderSpellbook",
                                                        "The deck contains %1 extra-turn cards (%2).")
                                .arg(totalQuantity(extraTurnCards))
                                .arg(cardNames(extraTurnCards));
        }
        if (!extraTurnCombos.isEmpty()) {
            bulletPoints << QCoreApplication::translate("CommanderSpellbook",
                                                        "%1 extra-turn combo variants were identified.")
                                .arg(extraTurnCombos.size());
        }

        out.sections.append(BracketExplanationSection{
            .title = QCoreApplication::translate("CommanderSpellbook", "Extra turns"),
            .bulletPoints = bulletPoints,
        });
    }

    const CardPointerList massLandDenialCards =
        filterCards(r.cards, [](const CommanderSpellbookClassifiedCard &card) { return card.massLandDenial; });
    const ComboPointerList massLandDenialCombos =
        filterCombos(r.combos, [](const CommanderSpellbookClassifiedCombo &combo) { return combo.massLandDenial; });
    if (!massLandDenialCards.isEmpty() || !massLandDenialCombos.isEmpty()) {
        QStringList bulletPoints;
        if (!massLandDenialCards.isEmpty()) {
            bulletPoints << QCoreApplication::translate("CommanderSpellbook",
                                                        "The deck contains %1 mass land denial cards (%2).")
                                .arg(totalQuantity(massLandDenialCards))
                                .arg(cardNames(massLandDenialCards));
        }
        if (!massLandDenialCombos.isEmpty()) {
            bulletPoints << QCoreApplication::translate("CommanderSpellbook",
                                                        "%1 mass land denial combo variants were identified.")
                                .arg(massLandDenialCombos.size());
        }

        out.sections.append(BracketExplanationSection{
            .title = QCoreApplication::translate("CommanderSpellbook", "Mass land denial"),
            .bulletPoints = bulletPoints,
        });
    }

    const ComboPointerList lockCombos =
        filterCombos(r.combos, [](const CommanderSpellbookClassifiedCombo &combo) { return combo.lock; });
    const ComboPointerList skipTurnsCombos =
        filterCombos(r.combos, [](const CommanderSpellbookClassifiedCombo &combo) { return combo.skipTurns; });
    if (!lockCombos.isEmpty() || !skipTurnsCombos.isEmpty()) {
        QStringList bulletPoints;
        if (!lockCombos.isEmpty()) {
            bulletPoints << QCoreApplication::translate("CommanderSpellbook", "%1 lock combo variants were detected.")
                                .arg(lockCombos.size());
        }
        if (!skipTurnsCombos.isEmpty()) {
            bulletPoints << QCoreApplication::translate("CommanderSpellbook",
                                                        "%1 skip-turn combo variants were detected.")
                                .arg(skipTurnsCombos.size());
        }

        out.sections.append(BracketExplanationSection{
            .title = QCoreApplication::translate("CommanderSpellbook", "Lock pieces"),
            .bulletPoints = bulletPoints,
        });
    }

    const ComboPointerList definitelyTwoCardCombos =
        filterCombos(r.combos, [](const CommanderSpellbookClassifiedCombo &combo) { return combo.definitelyTwoCard; });
    const ComboPointerList arguablyTwoCardCombos =
        filterCombos(r.combos, [](const CommanderSpellbookClassifiedCombo &combo) { return combo.arguablyTwoCard; });
    if (!definitelyTwoCardCombos.isEmpty() || !arguablyTwoCardCombos.isEmpty()) {
        QStringList bulletPoints;
        if (!definitelyTwoCardCombos.isEmpty()) {
            bulletPoints << QCoreApplication::translate("CommanderSpellbook",
                                                        "%1 definite two-card combo variants were identified.")
                                .arg(definitelyTwoCardCombos.size());
        }
        if (!arguablyTwoCardCombos.isEmpty()) {
            bulletPoints << QCoreApplication::translate("CommanderSpellbook",
                                                        "%1 arguable two-card combo variants were identified.")
                                .arg(arguablyTwoCardCombos.size());
        }

        out.sections.append(BracketExplanationSection{
            .title = QCoreApplication::translate("CommanderSpellbook", "Two-card combos"),
            .bulletPoints = bulletPoints,
        });
    }

    return out;
}
