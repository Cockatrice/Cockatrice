#include "commander_spellbook_classified_card.h"

CommanderSpellbookClassifiedCard CommanderSpellbookClassifiedCard::fromJson(const QJsonObject &json)
{
    return CommanderSpellbookClassifiedCard{
        .card = CommanderSpellbookCardResult::fromJson(json.value("card").toObject()),
        .quantity = json.value("quantity").toInt(),
        .banned = json.value("banned").toBool(),
        .gameChanger = json.value("gameChanger").toBool(),
        .massLandDenial = json.value("massLandDenial").toBool(),
        .extraTurn = json.value("extraTurn").toBool(),
    };
}
