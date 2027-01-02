#ifndef COCKATRICE_COMMANDER_SPELLBOOK_CLASSIFIED_COMBO_H
#define COCKATRICE_COMMANDER_SPELLBOOK_CLASSIFIED_COMBO_H

#include "commander_spellbook_variant_result.h"

#include <QJsonObject>

/**
 * @brief A detected combo variant together with the endpoint's bracket classification.
 *
 * The nested variant holds the combo data itself; the fields on this struct are the classification flags and
 * computed values the estimate-bracket endpoint uses to decide the bracket. The shape follows the
 * `/estimate-bracket` response documented in the Commander Spellbook API reference:
 * https://backend.commanderspellbook.com/schema/swagger/ (OpenAPI specification at
 * https://backend.commanderspellbook.com/schema/).
 */
struct CommanderSpellbookClassifiedCombo
{
    static CommanderSpellbookClassifiedCombo fromJson(const QJsonObject &json);

    CommanderSpellbookVariantResult combo;
    bool relevant = false;             ///< Whether the combo produces a standalone effect.
    bool borderlineRelevant = false;   ///< Whether the combo produces a standalone or contextual effect.
    bool arguablyTwoCard = false;      ///< Whether the combo can be reduced to at most two cards plus a small margin.
    bool definitelyTwoCard = false;    ///< Whether the combo needs at most two cards.
    int speed = 0;                     ///< Speed rating from 1 (slowest) to 5 (fastest).
    bool massLandDenial = false;       ///< Whether the combo produces mass land denial.
    bool extraTurn = false;            ///< Whether the combo produces extra turns for its controller.
    bool lock = false;                 ///< Whether the combo produces a lock effect.
    bool skipTurns = false;            ///< Whether the combo skips turns.
    bool controlAllOpponents = false;  ///< Whether the combo controls all opponents.
    bool controlSomeOpponents = false; ///< Whether the combo controls some opponents.
};

#endif // COCKATRICE_COMMANDER_SPELLBOOK_CLASSIFIED_COMBO_H
