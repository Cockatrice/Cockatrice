#include "api_response/commander_spellbook_estimate_bracket_result.h"
#include "commander_spellbook_test_data.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QList>
#include <QString>
#include <QStringList>
#include <gtest/gtest.h>

TEST(CommanderSpellbookResponseTest, FullResponseParsesEveryField)
{
    const EstimateBracketResult result =
        EstimateBracketResult::fromJson(CommanderSpellbookTestData::fullEstimateResponse());

    ASSERT_EQ(result.bracketTag, QStringLiteral("R"));
    ASSERT_EQ(result.cards.size(), 2);
    ASSERT_EQ(result.combos.size(), 1);

    const auto &firstCard = result.cards.at(0);
    EXPECT_EQ(firstCard.card.id, QStringLiteral("123"));
    EXPECT_EQ(firstCard.card.name, QStringLiteral("Ancient Tomb"));
    EXPECT_EQ(firstCard.card.oracleId, QStringLiteral("oracle-123"));
    EXPECT_FALSE(firstCard.card.spoiler);
    EXPECT_EQ(firstCard.card.typeLine, QStringLiteral("Land"));
    EXPECT_EQ(firstCard.card.imageUriFrontPng, QStringLiteral("https://img/ancient-tomb.png"));
    EXPECT_EQ(firstCard.card.imageUriFrontLarge, QStringLiteral("https://img/ancient-tomb-large.jpg"));
    EXPECT_EQ(firstCard.card.imageUriFrontNormal, QStringLiteral("https://img/ancient-tomb-normal.jpg"));
    EXPECT_EQ(firstCard.card.imageUriFrontSmall, QStringLiteral("https://img/ancient-tomb-small.jpg"));
    EXPECT_EQ(firstCard.card.imageUriFrontArtCrop, QStringLiteral("https://img/ancient-tomb-art.png"));
    EXPECT_TRUE(firstCard.card.imageUriBackPng.isEmpty());
    EXPECT_EQ(firstCard.quantity, 1);
    EXPECT_FALSE(firstCard.banned);
    EXPECT_TRUE(firstCard.gameChanger);
    EXPECT_FALSE(firstCard.massLandDenial);
    EXPECT_FALSE(firstCard.extraTurn);

    const auto &secondCard = result.cards.at(1);
    EXPECT_EQ(secondCard.card.id, QStringLiteral("124"));
    EXPECT_EQ(secondCard.card.name, QStringLiteral("Gaea's Cradle"));
    EXPECT_EQ(secondCard.quantity, 2);
    EXPECT_FALSE(secondCard.banned);
    EXPECT_FALSE(secondCard.gameChanger);
    EXPECT_TRUE(secondCard.massLandDenial);
    EXPECT_FALSE(secondCard.extraTurn);

    const auto &classifiedCombo = result.combos.at(0);
    EXPECT_TRUE(classifiedCombo.relevant);
    EXPECT_FALSE(classifiedCombo.borderlineRelevant);
    EXPECT_TRUE(classifiedCombo.arguablyTwoCard);
    EXPECT_FALSE(classifiedCombo.definitelyTwoCard);
    EXPECT_EQ(classifiedCombo.speed, 4);
    EXPECT_FALSE(classifiedCombo.massLandDenial);
    EXPECT_FALSE(classifiedCombo.extraTurn);
    EXPECT_FALSE(classifiedCombo.lock);
    EXPECT_FALSE(classifiedCombo.skipTurns);
    EXPECT_FALSE(classifiedCombo.controlAllOpponents);
    EXPECT_FALSE(classifiedCombo.controlSomeOpponents);

    const auto &variant = classifiedCombo.combo;
    EXPECT_EQ(variant.id, QStringLiteral("variant-1"));
    EXPECT_EQ(variant.status, QStringLiteral("OK"));
    EXPECT_EQ(variant.identity, QStringLiteral("WUBRG"));
    EXPECT_TRUE(variant.spoiler);
    EXPECT_EQ(variant.bracketTag, QStringLiteral("R"));
    EXPECT_EQ(variant.variantCount, 12);

    ASSERT_EQ(variant.uses.size(), 2);
    const auto &firstUse = variant.uses.at(0);
    EXPECT_EQ(firstUse.card.id, QStringLiteral("201"));
    EXPECT_EQ(firstUse.card.name, QStringLiteral("Thassa's Oracle"));
    EXPECT_EQ(firstUse.card.typeLine, QStringLiteral("Creature"));
    EXPECT_EQ(firstUse.zoneLocations, (QStringList{QStringLiteral("B"), QStringLiteral("H")}));
    EXPECT_EQ(firstUse.quantity, 1);
    EXPECT_FALSE(firstUse.mustBeCommander);
    ASSERT_TRUE(firstUse.usedFace.has_value());
    EXPECT_EQ(firstUse.usedFace.value(), 1);
    EXPECT_EQ(firstUse.battlefieldCardState, QStringLiteral("untapped"));
    EXPECT_TRUE(firstUse.exileCardState.isEmpty());
    EXPECT_TRUE(firstUse.libraryCardState.isEmpty());
    EXPECT_TRUE(firstUse.graveyardCardState.isEmpty());

    const auto &secondUse = variant.uses.at(1);
    EXPECT_EQ(secondUse.card.name, QStringLiteral("Demonic Consultation"));
    EXPECT_EQ(secondUse.zoneLocations, QStringList{QStringLiteral("H")});
    EXPECT_TRUE(secondUse.mustBeCommander);
    EXPECT_FALSE(secondUse.usedFace.has_value());

    ASSERT_EQ(variant.requirements.size(), 1);
    const auto &requirement = variant.requirements.at(0);
    EXPECT_EQ(requirement.templateResult.id, QStringLiteral("42"));
    EXPECT_EQ(requirement.templateResult.name, QStringLiteral("A card that exiles your library"));
    EXPECT_EQ(requirement.templateResult.scryfallQuery, QStringLiteral("o:\"exile your library\""));
    EXPECT_EQ(requirement.templateResult.scryfallApi, QStringLiteral("https://api.scryfall.com/cards/search?q=exile"));
    EXPECT_EQ(requirement.zoneLocations, QStringList{QStringLiteral("H")});
    EXPECT_EQ(requirement.quantity, 2);
    EXPECT_TRUE(requirement.mustBeCommander);
    EXPECT_TRUE(requirement.battlefieldCardState.isEmpty());
    EXPECT_TRUE(requirement.exileCardState.isEmpty());
    EXPECT_TRUE(requirement.libraryCardState.isEmpty());
    EXPECT_TRUE(requirement.graveyardCardState.isEmpty());

    ASSERT_EQ(variant.produces.size(), 2);
    const auto &firstProduce = variant.produces.at(0);
    EXPECT_EQ(firstProduce.feature.id, QStringLiteral("7"));
    EXPECT_EQ(firstProduce.feature.name, QStringLiteral("Win the game"));
    EXPECT_FALSE(firstProduce.feature.uncountable);
    EXPECT_EQ(firstProduce.feature.status, QStringLiteral("S"));
    EXPECT_EQ(firstProduce.quantity, 1);

    const auto &secondProduce = variant.produces.at(1);
    EXPECT_EQ(secondProduce.feature.id, QStringLiteral("8"));
    EXPECT_EQ(secondProduce.feature.name, QStringLiteral("Infinite mana"));
    EXPECT_TRUE(secondProduce.feature.uncountable);
    EXPECT_EQ(secondProduce.feature.status, QStringLiteral("C"));
    EXPECT_EQ(secondProduce.quantity, 3);

    EXPECT_EQ(variant.of, QStringList{QStringLiteral("11")});
    EXPECT_EQ(variant.includes, (QStringList{QStringLiteral("12"), QStringLiteral("13")}));
    EXPECT_EQ(variant.manaNeeded, QStringLiteral("{U}{U}"));
    ASSERT_TRUE(variant.manaValueNeeded.has_value());
    EXPECT_EQ(variant.manaValueNeeded.value(), 2);
    EXPECT_EQ(variant.easyPrerequisites, QStringLiteral("Cast Demonic Consultation."));
    EXPECT_EQ(variant.notablePrerequisites, QStringLiteral("Your commander must be on the battlefield."));
    EXPECT_EQ(variant.description, QStringLiteral("Exile your library then win the game."));
    EXPECT_EQ(variant.notes, QStringLiteral("Requires an empty library."));
    ASSERT_TRUE(variant.popularity.has_value());
    EXPECT_EQ(variant.popularity.value(), 4321);
    ASSERT_TRUE(variant.salt.has_value());
    EXPECT_DOUBLE_EQ(variant.salt.value(), 0.37);
    EXPECT_EQ(variant.saltVoteCount, 87);
    EXPECT_TRUE(variant.legalities.value(QStringLiteral("commander")).toBool());
    EXPECT_FALSE(variant.legalities.value(QStringLiteral("vintage")).toBool());
    EXPECT_EQ(variant.prices.value(QStringLiteral("tcgplayer")).toString(), QStringLiteral("12.34"));
}

TEST(CommanderSpellbookResponseTest, ExampleVariantNullFieldsParseAsAbsent)
{
    const EstimateBracketResult result =
        EstimateBracketResult::fromJson(CommanderSpellbookTestData::exampleVariantResponse());

    ASSERT_EQ(result.bracketTag, QStringLiteral("E"));
    EXPECT_TRUE(result.cards.isEmpty());
    ASSERT_EQ(result.combos.size(), 1);

    const auto &variant = result.combos.at(0).combo;
    EXPECT_EQ(variant.id, QStringLiteral("variant-example"));
    EXPECT_EQ(variant.status, QStringLiteral("E"));
    EXPECT_TRUE(variant.identity.isEmpty());
    EXPECT_TRUE(variant.manaNeeded.isEmpty());
    EXPECT_FALSE(variant.manaValueNeeded.has_value());
    EXPECT_TRUE(variant.easyPrerequisites.isEmpty());
    EXPECT_TRUE(variant.notablePrerequisites.isEmpty());
    EXPECT_TRUE(variant.description.isEmpty());
    EXPECT_TRUE(variant.notes.isEmpty());
    EXPECT_FALSE(variant.popularity.has_value());
    EXPECT_FALSE(variant.salt.has_value());
    EXPECT_EQ(variant.saltVoteCount, 0);
    EXPECT_EQ(variant.variantCount, 0);
    EXPECT_TRUE(variant.requirements.isEmpty());
    EXPECT_TRUE(variant.produces.isEmpty());
    EXPECT_TRUE(variant.of.isEmpty());
    EXPECT_TRUE(variant.includes.isEmpty());
    ASSERT_EQ(variant.uses.size(), 1);
    EXPECT_FALSE(variant.uses.at(0).usedFace.has_value());
    EXPECT_TRUE(variant.uses.at(0).battlefieldCardState.isEmpty());
}

TEST(CommanderSpellbookResponseTest, AbsentFieldsProduceDefaults)
{
    const EstimateBracketResult result = EstimateBracketResult::fromJson(QJsonObject());

    EXPECT_TRUE(result.bracketTag.isEmpty());
    EXPECT_TRUE(result.cards.isEmpty());
    EXPECT_TRUE(result.combos.isEmpty());
}

TEST(CommanderSpellbookResponseTest, MalformedArraysAndElementsAreIgnored)
{
    QJsonObject json;
    json.insert(QStringLiteral("bracketTag"), QJsonValue(42));

    QJsonArray cards;
    cards.append(QJsonValue::Null);
    cards.append(QJsonValue(5));
    cards.append(QJsonValue(QStringLiteral("not an object")));
    cards.append(QJsonObject());
    QJsonObject malformedCard;
    malformedCard.insert(QStringLiteral("card"), QStringLiteral("not an object"));
    malformedCard.insert(QStringLiteral("quantity"), QStringLiteral("bad"));
    malformedCard.insert(QStringLiteral("banned"), true);
    cards.append(malformedCard);
    json.insert(QStringLiteral("cards"), cards);

    QJsonArray combos;
    combos.append(QJsonValue::Null);
    QJsonObject malformedCombo;
    malformedCombo.insert(QStringLiteral("combo"), QJsonValue::Null);
    malformedCombo.insert(QStringLiteral("speed"), QStringLiteral("fast"));
    combos.append(malformedCombo);
    json.insert(QStringLiteral("combos"), combos);

    const EstimateBracketResult result = EstimateBracketResult::fromJson(json);

    EXPECT_TRUE(result.bracketTag.isEmpty());
    ASSERT_EQ(result.cards.size(), 2);
    EXPECT_EQ(result.cards.at(0).quantity, 0);
    EXPECT_FALSE(result.cards.at(0).banned);
    EXPECT_EQ(result.cards.at(1).quantity, 0);
    EXPECT_TRUE(result.cards.at(1).banned);

    ASSERT_EQ(result.combos.size(), 1);
    EXPECT_EQ(result.combos.at(0).speed, 0);
    EXPECT_TRUE(result.combos.at(0).combo.id.isEmpty());
}

TEST(CommanderSpellbookResponseTest, MalformedNestedVariantFieldsAreIgnored)
{
    QJsonObject variantJson;
    variantJson.insert(QStringLiteral("id"), QStringLiteral("variant-malformed"));

    QJsonArray zoneLocations;
    zoneLocations.append(QStringLiteral("H"));
    zoneLocations.append(QJsonValue(4));
    zoneLocations.append(QJsonValue::Null);

    QJsonObject useObject;
    useObject.insert(QStringLiteral("zoneLocations"), zoneLocations);
    QJsonArray uses;
    uses.append(useObject);
    variantJson.insert(QStringLiteral("uses"), uses);

    QJsonObject requirementObject;
    requirementObject.insert(QStringLiteral("zoneLocations"), zoneLocations);
    QJsonArray requiresArray;
    requiresArray.append(QJsonValue::Null);
    requiresArray.append(QStringLiteral("bad"));
    requiresArray.append(requirementObject);
    variantJson.insert(QStringLiteral("requires"), requiresArray);

    QJsonArray of;
    of.append(QJsonValue::Null);
    of.append(QJsonObject());
    QJsonObject idObject;
    idObject.insert(QStringLiteral("id"), 7);
    of.append(idObject);
    variantJson.insert(QStringLiteral("of"), of);

    const CommanderSpellbookVariantResult variant = CommanderSpellbookVariantResult::fromJson(variantJson);

    EXPECT_EQ(variant.id, QStringLiteral("variant-malformed"));
    ASSERT_EQ(variant.uses.size(), 1);
    EXPECT_EQ(variant.uses.at(0).quantity, 0);
    EXPECT_EQ(variant.uses.at(0).zoneLocations, QStringList{QStringLiteral("H")});
    ASSERT_EQ(variant.requirements.size(), 1);
    EXPECT_EQ(variant.requirements.at(0).zoneLocations, QStringList{QStringLiteral("H")});
    EXPECT_TRUE(variant.requirements.at(0).templateResult.id.isEmpty());
    EXPECT_EQ(variant.of, QStringList{QStringLiteral("7")});
    EXPECT_TRUE(variant.includes.isEmpty());
    EXPECT_FALSE(variant.manaValueNeeded.has_value());
    EXPECT_FALSE(variant.popularity.has_value());
    EXPECT_FALSE(variant.salt.has_value());
}
