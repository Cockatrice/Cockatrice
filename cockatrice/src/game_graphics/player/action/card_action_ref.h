/**
 * @file card_action_ref.h
 * @ingroup GameMenusCards
 * @brief The ordered card action list and the wording and shortcut lookup for one action.
 */

#ifndef COCKATRICE_CARD_ACTION_REF_H
#define COCKATRICE_CARD_ACTION_REF_H

#include "card_action_catalog.h"
#include "card_action_context.h"

#include <QList>
#include <QString>

/** @brief Label flavour of a catalog action. */
enum class CardActionLabelStyle
{
    Menu,  ///< Full wording.
    Button ///< Prefers shortText when present.
};

/** @brief A catalog entry. */
struct CardActionRef
{
    CardActionId id;
    /** @brief Index: counter colour, player id, related-card index, or -1. */
    int variant = -1;

    /** @brief The ordered action list for a card, or empty when nothing applies. */
    static QList<CardActionRef> actionsFor(const CardActionContext &context);

    bool operator==(const CardActionRef &) const = default;

    /** @brief Shortcut key under Player/, or an empty string when the action has none. */
    QString shortcutKey() const;

    /** @brief Menu wording uses full text; Button wording prefers shortText when present. */
    QString label(const CardActionContext &context, CardActionLabelStyle style) const;
};

#endif // COCKATRICE_CARD_ACTION_REF_H
