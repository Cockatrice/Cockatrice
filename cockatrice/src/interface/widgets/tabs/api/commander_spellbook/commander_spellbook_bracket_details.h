#ifndef COCKATRICE_COMMANDER_SPELLBOOK_BRACKET_DETAILS_H
#define COCKATRICE_COMMANDER_SPELLBOOK_BRACKET_DETAILS_H

#include "api_response/commander_spellbook_estimate_bracket_result.h"

#include <QList>
#include <QString>
#include <QStringList>

/**
 * @brief Cards carrying one classification flag returned by Commander Spellbook.
 */
struct BracketDetailsCardGroup
{
    QString title;     ///< Localized classification label.
    QStringList cards; ///< One ready-to-display line per classified card.
};

/**
 * @brief One detected combo with every field rendered for the expandable detail view.
 */
struct BracketDetailsCombo
{
    QString title;            ///< Card names joined for the row header.
    QString flags;            ///< Classification flags joined for the row header, or empty.
    QStringList uses;         ///< One line per card ingredient.
    QStringList requirements; ///< One line per required template.
    QStringList produces;     ///< One line per produced feature.
    QStringList fields;       ///< "Label: value" attribute lines in display order.
    QString url;              ///< Commander Spellbook combo URL, or empty when the variant has no id.
};

/**
 * @brief Localized, read-only view model for the bracket details panel.
 */
struct BracketDetailsModel
{
    QString bracketName;
    QString explanation;
    QList<BracketDetailsCardGroup> cardGroups;
    QList<BracketDetailsCombo> combos;

    /**
     * @brief Builds the bracket details view model from the API response, the bracket name and the definition
     * explanation.
     *
     * Card-group titles and combo labels are produced here from the API facts.
     */
    static BracketDetailsModel
    build(const EstimateBracketResult &result, const QString &bracketName, const QString &explanation);
};

#endif // COCKATRICE_COMMANDER_SPELLBOOK_BRACKET_DETAILS_H
