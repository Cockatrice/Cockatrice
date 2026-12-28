#include "commander_spellbook_variant_result.h"

#include <QJsonArray>
#include <QJsonValue>

namespace
{
QString idToString(const QJsonValue &value)
{
    if (value.isString()) {
        return value.toString();
    }
    if (value.isDouble()) {
        return QString::number(value.toInteger());
    }
    return {};
}

QStringList zoneLocationsFromJson(const QJsonObject &json)
{
    QStringList zoneLocations;
    for (const auto &value : json.value("zoneLocations").toArray()) {
        if (value.isString()) {
            zoneLocations.append(value.toString());
        }
    }
    return zoneLocations;
}

QStringList comboIdsFromJson(const QJsonObject &json, const QString &key)
{
    QStringList ids;
    for (const auto &value : json.value(key).toArray()) {
        if (!value.isObject()) {
            continue;
        }
        const QString id = idToString(value.toObject().value("id"));
        if (!id.isEmpty()) {
            ids.append(id);
        }
    }
    return ids;
}

template <typename T> QList<T> parseObjectList(const QJsonObject &json, const QString &key)
{
    QList<T> items;
    for (const auto &value : json.value(key).toArray()) {
        if (value.isObject()) {
            items.append(T::fromJson(value.toObject()));
        }
    }
    return items;
}
} // namespace

CommanderSpellbookTemplateResult CommanderSpellbookTemplateResult::fromJson(const QJsonObject &json)
{
    return CommanderSpellbookTemplateResult{
        .id = idToString(json.value("id")),
        .name = json.value("name").toString(),
        .scryfallQuery = json.value("scryfallQuery").toString(),
        .scryfallApi = json.value("scryfallApi").toString(),
    };
}

CommanderSpellbookFeatureResult CommanderSpellbookFeatureResult::fromJson(const QJsonObject &json)
{
    return CommanderSpellbookFeatureResult{
        .id = idToString(json.value("id")),
        .name = json.value("name").toString(),
        .uncountable = json.value("uncountable").toBool(),
        .status = json.value("status").toString(),
    };
}

CommanderSpellbookVariantUse CommanderSpellbookVariantUse::fromJson(const QJsonObject &json)
{
    std::optional<int> usedFace;
    if (const auto value = json.value("usedFace"); value.isDouble()) {
        usedFace = value.toInt();
    }

    return CommanderSpellbookVariantUse{
        .card = CommanderSpellbookCardResult::fromJson(json.value("card").toObject()),
        .zoneLocations = zoneLocationsFromJson(json),
        .quantity = json.value("quantity").toInt(),
        .mustBeCommander = json.value("mustBeCommander").toBool(),
        .usedFace = usedFace,
        .battlefieldCardState = json.value("battlefieldCardState").toString(),
        .exileCardState = json.value("exileCardState").toString(),
        .libraryCardState = json.value("libraryCardState").toString(),
        .graveyardCardState = json.value("graveyardCardState").toString(),
    };
}

CommanderSpellbookVariantRequirement CommanderSpellbookVariantRequirement::fromJson(const QJsonObject &json)
{
    return CommanderSpellbookVariantRequirement{
        .templateResult = CommanderSpellbookTemplateResult::fromJson(json.value("template").toObject()),
        .zoneLocations = zoneLocationsFromJson(json),
        .quantity = json.value("quantity").toInt(),
        .mustBeCommander = json.value("mustBeCommander").toBool(),
        .battlefieldCardState = json.value("battlefieldCardState").toString(),
        .exileCardState = json.value("exileCardState").toString(),
        .libraryCardState = json.value("libraryCardState").toString(),
        .graveyardCardState = json.value("graveyardCardState").toString(),
    };
}

CommanderSpellbookVariantProduce CommanderSpellbookVariantProduce::fromJson(const QJsonObject &json)
{
    return CommanderSpellbookVariantProduce{
        .feature = CommanderSpellbookFeatureResult::fromJson(json.value("feature").toObject()),
        .quantity = json.value("quantity").toInt(),
    };
}

CommanderSpellbookVariantResult CommanderSpellbookVariantResult::fromJson(const QJsonObject &json)
{
    std::optional<int> manaValueNeeded;
    if (const auto value = json.value("manaValueNeeded"); value.isDouble()) {
        manaValueNeeded = value.toInt();
    }
    std::optional<int> popularity;
    if (const auto value = json.value("popularity"); value.isDouble()) {
        popularity = value.toInt();
    }
    std::optional<double> salt;
    if (const auto value = json.value("salt"); value.isDouble()) {
        salt = value.toDouble();
    }

    return CommanderSpellbookVariantResult{
        .id = json.value("id").toString(),
        .status = json.value("status").toString(),
        .identity = json.value("identity").toString(),
        .spoiler = json.value("spoiler").toBool(),
        .bracketTag = json.value("bracketTag").toString(),
        .variantCount = json.value("variantCount").toInt(),
        .uses = parseObjectList<CommanderSpellbookVariantUse>(json, QStringLiteral("uses")),
        .requirements = parseObjectList<CommanderSpellbookVariantRequirement>(json, QStringLiteral("requires")),
        .produces = parseObjectList<CommanderSpellbookVariantProduce>(json, QStringLiteral("produces")),
        .of = comboIdsFromJson(json, QStringLiteral("of")),
        .includes = comboIdsFromJson(json, QStringLiteral("includes")),
        .manaNeeded = json.value("manaNeeded").toString(),
        .manaValueNeeded = manaValueNeeded,
        .easyPrerequisites = json.value("easyPrerequisites").toString(),
        .notablePrerequisites = json.value("notablePrerequisites").toString(),
        .description = json.value("description").toString(),
        .notes = json.value("notes").toString(),
        .popularity = popularity,
        .salt = salt,
        .saltVoteCount = json.value("saltVoteCount").toInt(),
        .legalities = json.value("legalities").toObject(),
        .prices = json.value("prices").toObject(),
    };
}
