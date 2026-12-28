#ifndef COCKATRICE_COMMANDER_SPELLBOOK_VARIANT_RESULT_H
#define COCKATRICE_COMMANDER_SPELLBOOK_VARIANT_RESULT_H

#include "commander_spellbook_card_result.h"

#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>
#include <optional>

/**
 * @brief A card template required by a combo variant.
 */
struct CommanderSpellbookTemplateResult
{
    static CommanderSpellbookTemplateResult fromJson(const QJsonObject &json);

    QString id;
    QString name;
    QString scryfallQuery;
    QString scryfallApi; ///< Scryfall API URL, or a null string when the template has no query.
};

/**
 * @brief A feature produced by a combo variant.
 */
struct CommanderSpellbookFeatureResult
{
    static CommanderSpellbookFeatureResult fromJson(const QJsonObject &json);

    QString id;
    QString name;
    bool uncountable = false;
    QString status;
};

/**
 * @brief One card ingredient of a combo variant.
 */
struct CommanderSpellbookVariantUse
{
    static CommanderSpellbookVariantUse fromJson(const QJsonObject &json);

    CommanderSpellbookCardResult card;
    QStringList zoneLocations;
    int quantity = 1;
    bool mustBeCommander = false;
    std::optional<int> usedFace; ///< One-based face index, or empty when the whole card is used.
    QString battlefieldCardState;
    QString exileCardState;
    QString libraryCardState;
    QString graveyardCardState;
};

/**
 * @brief One template ingredient of a combo variant.
 */
struct CommanderSpellbookVariantRequirement
{
    static CommanderSpellbookVariantRequirement fromJson(const QJsonObject &json);

    CommanderSpellbookTemplateResult templateResult;
    QStringList zoneLocations;
    int quantity = 1;
    bool mustBeCommander = false;
    QString battlefieldCardState;
    QString exileCardState;
    QString libraryCardState;
    QString graveyardCardState;
};

/**
 * @brief One feature produced by a combo variant.
 */
struct CommanderSpellbookVariantProduce
{
    static CommanderSpellbookVariantProduce fromJson(const QJsonObject &json);

    CommanderSpellbookFeatureResult feature;
    int quantity = 1;
};

/**
 * @brief A combo variant as serialized by the Commander Spellbook VariantSerializer.
 *
 * Nullable API numbers (`manaValueNeeded`, `popularity`, `salt`) are held in `std::optional`; nullable API
 * strings keep a null `QString` when the JSON value is null or absent. The shapes follow the `/estimate-bracket`
 * response documented in the Commander Spellbook API reference:
 * https://backend.commanderspellbook.com/schema/swagger/ (OpenAPI specification at
 * https://backend.commanderspellbook.com/schema/).
 */
struct CommanderSpellbookVariantResult
{
    static CommanderSpellbookVariantResult fromJson(const QJsonObject &json);

    QString id;
    QString status;
    QString identity;
    bool spoiler = false;
    QString bracketTag;
    int variantCount = 0;

    QList<CommanderSpellbookVariantUse> uses;
    QList<CommanderSpellbookVariantRequirement> requirements;
    QList<CommanderSpellbookVariantProduce> produces;
    QStringList of;       ///< Ids of the combo this variant is an instance of.
    QStringList includes; ///< Ids of the combos this variant includes.

    QString manaNeeded;
    std::optional<int> manaValueNeeded;
    QString easyPrerequisites;
    QString notablePrerequisites;
    QString description;
    QString notes;

    std::optional<int> popularity;
    std::optional<double> salt;
    int saltVoteCount = 0;

    QJsonObject legalities;
    QJsonObject prices;
};

#endif // COCKATRICE_COMMANDER_SPELLBOOK_VARIANT_RESULT_H
