#include "commander_spellbook_classified_combo.h"

CommanderSpellbookClassifiedCombo CommanderSpellbookClassifiedCombo::fromJson(const QJsonObject &json)
{
    return CommanderSpellbookClassifiedCombo{
        .combo = CommanderSpellbookVariantResult::fromJson(json.value("combo").toObject()),
        .relevant = json.value("relevant").toBool(),
        .borderlineRelevant = json.value("borderlineRelevant").toBool(),
        .arguablyTwoCard = json.value("arguablyTwoCard").toBool(),
        .definitelyTwoCard = json.value("definitelyTwoCard").toBool(),
        .speed = json.value("speed").toInt(),
        .massLandDenial = json.value("massLandDenial").toBool(),
        .extraTurn = json.value("extraTurn").toBool(),
        .lock = json.value("lock").toBool(),
        .skipTurns = json.value("skipTurns").toBool(),
        .controlAllOpponents = json.value("controlAllOpponents").toBool(),
        .controlSomeOpponents = json.value("controlSomeOpponents").toBool(),
    };
}
