#ifndef COCKATRICE_COMMANDER_SPELLBOOK_CLASSIFIED_CARD_H
#define COCKATRICE_COMMANDER_SPELLBOOK_CLASSIFIED_CARD_H

#include "commander_spellbook_card_result.h"

#include <QJsonObject>

/**
 * @brief A deck card as classified by the estimate-bracket endpoint.
 *
 * The card itself carries the API card data; the flags and quantity classify how the card contributes to the
 * bracket estimate. The shape follows the `/estimate-bracket` response documented in the Commander Spellbook API
 * reference: https://backend.commanderspellbook.com/schema/swagger/ (OpenAPI specification at
 * https://backend.commanderspellbook.com/schema/).
 */
struct CommanderSpellbookClassifiedCard
{
    static CommanderSpellbookClassifiedCard fromJson(const QJsonObject &json);

    CommanderSpellbookCardResult card;
    int quantity = 0;            ///< Number of copies in the deck.
    bool banned = false;         ///< Whether the card is banned in Commander.
    bool gameChanger = false;    ///< Whether the card is on the official Game Changer list.
    bool massLandDenial = false; ///< Whether the card can deny or destroy many lands.
    bool extraTurn = false;      ///< Whether the card grants extra turns.
};

#endif // COCKATRICE_COMMANDER_SPELLBOOK_CLASSIFIED_CARD_H
