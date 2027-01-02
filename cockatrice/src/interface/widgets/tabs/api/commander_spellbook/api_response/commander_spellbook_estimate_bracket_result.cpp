#include "commander_spellbook_estimate_bracket_result.h"

#include <QJsonArray>
#include <QJsonValue>

EstimateBracketResult EstimateBracketResult::fromJson(const QJsonObject &json)
{
    EstimateBracketResult result;

    result.bracketTag = json.value("bracketTag").toString();

    for (const auto &value : json.value("cards").toArray()) {
        if (value.isObject()) {
            result.cards.append(CommanderSpellbookClassifiedCard::fromJson(value.toObject()));
        }
    }

    for (const auto &value : json.value("combos").toArray()) {
        if (value.isObject()) {
            result.combos.append(CommanderSpellbookClassifiedCombo::fromJson(value.toObject()));
        }
    }

    return result;
}
