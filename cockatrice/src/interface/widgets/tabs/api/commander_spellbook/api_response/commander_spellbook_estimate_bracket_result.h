#ifndef COCKATRICE_COMMANDER_SPELLBOOK_ESTIMATE_BRACKET_RESULT_H
#define COCKATRICE_COMMANDER_SPELLBOOK_ESTIMATE_BRACKET_RESULT_H

#include "commander_spellbook_classified_card.h"
#include "commander_spellbook_classified_combo.h"

#include <QJsonObject>
#include <QList>
#include <QString>

/**
 * @brief Response of the Commander Spellbook estimate-bracket endpoint.
 *
 * The shapes follow the `/estimate-bracket` response documented in the Commander Spellbook API reference:
 * https://backend.commanderspellbook.com/schema/swagger/ (OpenAPI specification at
 * https://backend.commanderspellbook.com/schema/).
 */
struct EstimateBracketResult
{
    static EstimateBracketResult fromJson(const QJsonObject &json);

    QString bracketTag; ///< Authoritative bracket tag reported by Commander Spellbook.
    QList<CommanderSpellbookClassifiedCard> cards;
    QList<CommanderSpellbookClassifiedCombo> combos;
};

#endif // COCKATRICE_COMMANDER_SPELLBOOK_ESTIMATE_BRACKET_RESULT_H
