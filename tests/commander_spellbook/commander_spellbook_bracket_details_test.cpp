#include "api_response/commander_spellbook_estimate_bracket_result.h"
#include "commander_spellbook_bracket_details.h"
#include "commander_spellbook_test_data.h"

#include <QList>
#include <QString>
#include <QStringList>
#include <gtest/gtest.h>

namespace
{
CommanderSpellbookClassifiedCard makeCard(const QString &name, int quantity = 1)
{
    CommanderSpellbookClassifiedCard card;
    card.card.name = name;
    card.quantity = quantity;
    return card;
}

CommanderSpellbookClassifiedCombo makeCombo(const QString &id)
{
    CommanderSpellbookClassifiedCombo combo;
    combo.combo.id = id;
    return combo;
}

QString allModelText(const BracketDetailsModel &model)
{
    QStringList text;
    text << model.bracketName << model.explanation;
    for (const BracketDetailsCardGroup &group : model.cardGroups) {
        text << group.title << group.cards;
    }
    for (const BracketDetailsCombo &combo : model.combos) {
        text << combo.title << combo.flags << combo.uses << combo.requirements << combo.produces << combo.fields
             << combo.url;
    }
    return text.join(QStringLiteral("\n"));
}
} // namespace

TEST(CommanderSpellbookBracketDetailsTest, FullResponseBuildsExpectedModel)
{
    const EstimateBracketResult result =
        EstimateBracketResult::fromJson(CommanderSpellbookTestData::fullEstimateResponse());
    const BracketDetailsModel model =
        BracketDetailsModel::build(result, QStringLiteral("Ruthless"), QStringLiteral("Bracket 4 definition."));

    EXPECT_EQ(model.bracketName, QStringLiteral("Ruthless"));
    EXPECT_EQ(model.explanation, QStringLiteral("Bracket 4 definition."));

    ASSERT_EQ(model.cardGroups.size(), 2);
    EXPECT_EQ(model.cardGroups.at(0).title, QStringLiteral("Game-changing cards"));
    EXPECT_EQ(model.cardGroups.at(0).cards, QStringList{QStringLiteral("Ancient Tomb ×1 — Game changer")});
    EXPECT_EQ(model.cardGroups.at(1).title, QStringLiteral("Mass land denial cards"));
    EXPECT_EQ(model.cardGroups.at(1).cards, QStringList{QStringLiteral("Gaea's Cradle ×2 — Mass land denial")});

    ASSERT_EQ(model.combos.size(), 1);
    const BracketDetailsCombo &combo = model.combos.at(0);
    EXPECT_EQ(combo.title, QStringLiteral("Thassa's Oracle + Demonic Consultation"));
    EXPECT_EQ(combo.flags, QStringLiteral("Speed 4 · Relevant · Arguably two-card"));
    EXPECT_EQ(combo.uses, (QStringList{QStringLiteral("Thassa's Oracle ×1 — Battlefield or Hand"),
                                       QStringLiteral("Demonic Consultation ×1 — Hand — must be commander")}));
    EXPECT_EQ(combo.requirements,
              QStringList{QStringLiteral("A card that exiles your library ×2 — Hand — must be commander")});
    EXPECT_EQ(combo.produces, (QStringList{QStringLiteral("Win the game"), QStringLiteral("Infinite mana ×3")}));
    EXPECT_EQ(combo.fields,
              (QStringList{QStringLiteral("Mana needed: {U}{U}"), QStringLiteral("Mana value needed: 2"),
                           QStringLiteral("Easy prerequisites: Cast Demonic Consultation."),
                           QStringLiteral("Notable prerequisites: Your commander must be on the "
                                          "battlefield."),
                           QStringLiteral("Description: Exile your library then win the game."),
                           QStringLiteral("Notes: Requires an empty library."), QStringLiteral("Popularity: 4321"),
                           QStringLiteral("Salt: 0.37 (87 votes)"), QStringLiteral("Bracket: Ruthless (R)"),
                           QStringLiteral("Color identity: WUBRG")}));
    EXPECT_EQ(combo.url, QStringLiteral("https://commanderspellbook.com/combo/variant-1"));
}

TEST(CommanderSpellbookBracketDetailsTest, ModelContainsNoClientDerivedRuleCopy)
{
    EstimateBracketResult result = EstimateBracketResult::fromJson(CommanderSpellbookTestData::fullEstimateResponse());
    result.bracketTag = QStringLiteral("S");

    const BracketDetailsModel model =
        BracketDetailsModel::build(result, QStringLiteral("Spicy"), QStringLiteral("Bracket 3 definition."));

    const QString text = allModelText(model);
    EXPECT_EQ(model.bracketName, QStringLiteral("Spicy"));
    EXPECT_FALSE(text.contains(QStringLiteral("Decided by")));
    EXPECT_FALSE(text.contains(QStringLiteral("may have changed")));
    EXPECT_FALSE(text.contains(QStringLiteral("current rules")));
    EXPECT_FALSE(text.contains(QStringLiteral("threshold")));
    EXPECT_FALSE(text.contains(QStringLiteral("triggers this rule")));
    EXPECT_FALSE(text.contains(QStringLiteral("bracket rule")));
}

TEST(CommanderSpellbookBracketDetailsTest, CardGroupsGroupByApiFlags)
{
    EstimateBracketResult result;
    result.bracketTag = QStringLiteral("R");

    auto banned = makeCard(QStringLiteral("Banned Card"), 2);
    banned.banned = true;
    result.cards.append(banned);

    auto unflagged = makeCard(QStringLiteral("Plain Card"));
    result.cards.append(unflagged);

    auto multi = makeCard(QStringLiteral("Multi"), 3);
    multi.gameChanger = true;
    multi.massLandDenial = true;
    multi.extraTurn = true;
    result.cards.append(multi);

    const BracketDetailsModel model = BracketDetailsModel::build(result, QStringLiteral("Ruthless"), QString());

    ASSERT_EQ(model.cardGroups.size(), 4);
    EXPECT_EQ(model.cardGroups.at(0).title, QStringLiteral("Banned cards"));
    EXPECT_EQ(model.cardGroups.at(0).cards, QStringList{QStringLiteral("Banned Card ×2 — Banned")});

    EXPECT_EQ(model.cardGroups.at(1).title, QStringLiteral("Game-changing cards"));
    EXPECT_EQ(model.cardGroups.at(1).cards,
              QStringList{QStringLiteral("Multi ×3 — Game changer · Mass land denial · Extra turn")});

    EXPECT_EQ(model.cardGroups.at(2).title, QStringLiteral("Mass land denial cards"));
    EXPECT_EQ(model.cardGroups.at(2).cards,
              QStringList{QStringLiteral("Multi ×3 — Game changer · Mass land denial · Extra turn")});

    EXPECT_EQ(model.cardGroups.at(3).title, QStringLiteral("Extra-turn cards"));
    EXPECT_EQ(model.cardGroups.at(3).cards,
              QStringList{QStringLiteral("Multi ×3 — Game changer · Mass land denial · Extra turn")});
}

TEST(CommanderSpellbookBracketDetailsTest, ExampleVariantNullFieldsAreOmitted)
{
    const EstimateBracketResult result =
        EstimateBracketResult::fromJson(CommanderSpellbookTestData::exampleVariantResponse());
    const BracketDetailsModel model =
        BracketDetailsModel::build(result, QStringLiteral("Exhibition"), QStringLiteral("Bracket 1 definition."));

    EXPECT_TRUE(model.cardGroups.isEmpty());
    ASSERT_EQ(model.combos.size(), 1);
    const BracketDetailsCombo &combo = model.combos.at(0);
    EXPECT_EQ(combo.title, QStringLiteral("Some Card"));
    EXPECT_EQ(combo.flags, QStringLiteral("Speed 1"));
    EXPECT_EQ(combo.uses, QStringList{QStringLiteral("Some Card ×1")});
    EXPECT_TRUE(combo.requirements.isEmpty());
    EXPECT_TRUE(combo.produces.isEmpty());
    EXPECT_EQ(combo.fields,
              (QStringList{QStringLiteral("Bracket: Exhibition (E)"), QStringLiteral("Color identity: Colorless")}));
    EXPECT_EQ(combo.url, QStringLiteral("https://commanderspellbook.com/combo/variant-example"));
}

TEST(CommanderSpellbookBracketDetailsTest, BuildFormatsCardEvidenceFlags)
{
    auto card = makeCard(QStringLiteral("Multi"), 3);
    card.banned = true;
    card.gameChanger = true;
    card.massLandDenial = true;
    card.extraTurn = true;

    EstimateBracketResult result;
    result.cards.append(card);
    const BracketDetailsModel model = BracketDetailsModel::build(result, QString(), QString());

    ASSERT_EQ(model.cardGroups.size(), 4);
    for (const BracketDetailsCardGroup &group : model.cardGroups) {
        EXPECT_EQ(group.cards,
                  QStringList{QStringLiteral("Multi ×3 — Banned · Game changer · Mass land denial · Extra turn")});
    }
}

TEST(CommanderSpellbookBracketDetailsTest, BuildFormatsTagsZonesComboTitlesAndUrls)
{
    auto tagLabel = [](const QString &tag) {
        EstimateBracketResult result;
        result.bracketTag = tag;
        return BracketDetailsModel::build(result, QString(), QString()).bracketName;
    };
    EXPECT_EQ(tagLabel(QStringLiteral("B")), QStringLiteral("Banned (B)"));
    EXPECT_EQ(tagLabel(QStringLiteral("R")), QStringLiteral("Ruthless (R)"));
    EXPECT_EQ(tagLabel(QStringLiteral("S")), QStringLiteral("Spicy (S)"));
    EXPECT_EQ(tagLabel(QStringLiteral("P")), QStringLiteral("Powerful (P)"));
    EXPECT_EQ(tagLabel(QStringLiteral("O")), QStringLiteral("Oddball (O)"));
    EXPECT_EQ(tagLabel(QStringLiteral("C")), QStringLiteral("Core (C)"));
    EXPECT_EQ(tagLabel(QStringLiteral("E")), QStringLiteral("Exhibition (E)"));
    EXPECT_EQ(tagLabel(QStringLiteral("Z")), QStringLiteral("Z"));

    EstimateBracketResult withVariantTag;
    withVariantTag.bracketTag = QStringLiteral("S");
    CommanderSpellbookClassifiedCombo taggedCombo = makeCombo(QStringLiteral("tagged"));
    taggedCombo.combo.bracketTag = QStringLiteral("S");
    withVariantTag.combos.append(taggedCombo);
    const BracketDetailsModel taggedModel =
        BracketDetailsModel::build(withVariantTag, QStringLiteral("Spicy"), QString());
    ASSERT_EQ(taggedModel.combos.size(), 1);
    EXPECT_TRUE(taggedModel.combos.at(0).fields.contains(QStringLiteral("Bracket: Spicy (S)")));

    EstimateBracketResult noIdCombo;
    noIdCombo.combos.append(makeCombo(QString()));
    const BracketDetailsModel noIdModel = BracketDetailsModel::build(noIdCombo, QString(), QString());
    ASSERT_EQ(noIdModel.combos.size(), 1);
    EXPECT_TRUE(noIdModel.combos.at(0).url.isEmpty());

    EstimateBracketResult encodedCombo;
    encodedCombo.combos.append(makeCombo(QStringLiteral("a b/c?d")));
    const BracketDetailsModel encodedModel = BracketDetailsModel::build(encodedCombo, QString(), QString());
    ASSERT_EQ(encodedModel.combos.size(), 1);
    EXPECT_EQ(encodedModel.combos.at(0).url, QStringLiteral("https://commanderspellbook.com/combo/a%20b%2Fc%3Fd"));

    auto comboWithZones = [](const QStringList &zones) {
        CommanderSpellbookVariantUse use;
        use.card.name = QStringLiteral("Card");
        use.zoneLocations = zones;
        CommanderSpellbookClassifiedCombo combo = makeCombo(QStringLiteral("zones"));
        combo.combo.uses.append(use);
        EstimateBracketResult result;
        result.combos.append(combo);
        return BracketDetailsModel::build(result, QString(), QString()).combos.at(0).uses;
    };
    EXPECT_EQ(comboWithZones({QStringLiteral("B"), QStringLiteral("H")}),
              QStringList{QStringLiteral("Card ×1 — Battlefield or Hand")});
    EXPECT_EQ(comboWithZones({QStringLiteral("Z")}), QStringList{QStringLiteral("Card ×1 — Z")});
    EXPECT_EQ(comboWithZones({QStringLiteral("B"), QStringLiteral("C"), QStringLiteral("E"), QStringLiteral("G"),
                              QStringLiteral("H"), QStringLiteral("L"), QStringLiteral("S")}),
              QStringList{QStringLiteral("Card ×1 — Battlefield or Command zone or Exile or Graveyard or Hand or "
                                         "Library or Stack")});

    EstimateBracketResult titledCombos;
    titledCombos.combos.append(makeCombo(QStringLiteral("variant-99")));
    titledCombos.combos.append(makeCombo(QString()));
    const BracketDetailsModel titledModel = BracketDetailsModel::build(titledCombos, QString(), QString());
    ASSERT_EQ(titledModel.combos.size(), 2);
    EXPECT_EQ(titledModel.combos.at(0).title, QStringLiteral("Combo variant-99"));
    EXPECT_EQ(titledModel.combos.at(1).title, QStringLiteral("Unnamed combo"));
}

TEST(CommanderSpellbookBracketDetailsTest, BuildOrdersEveryComboFlag)
{
    CommanderSpellbookClassifiedCombo combo = makeCombo(QStringLiteral("full"));
    combo.speed = 4;
    combo.relevant = true;
    combo.borderlineRelevant = true;
    combo.arguablyTwoCard = true;
    combo.definitelyTwoCard = true;
    combo.massLandDenial = true;
    combo.extraTurn = true;
    combo.lock = true;
    combo.skipTurns = true;
    combo.controlAllOpponents = true;
    combo.controlSomeOpponents = true;

    EstimateBracketResult result;
    result.combos.append(combo);
    const BracketDetailsModel model = BracketDetailsModel::build(result, QString(), QString());

    ASSERT_EQ(model.combos.size(), 1);
    EXPECT_EQ(model.combos.at(0).flags,
              QStringLiteral("Speed 4 · Relevant · Borderline relevant · Definitely two-card · Arguably two-card · "
                             "Extra turns · Mass land denial · Lock · Skips turns · Controls all opponents · "
                             "Controls some opponents"));
}

TEST(CommanderSpellbookBracketDetailsTest, EmptyEstimateHasNoGroupsOrCombos)
{
    EstimateBracketResult result;
    result.bracketTag = QStringLiteral("E");

    const BracketDetailsModel model = BracketDetailsModel::build(result, QStringLiteral("Exhibition"), QString());

    EXPECT_TRUE(model.combos.isEmpty());
    EXPECT_TRUE(model.cardGroups.isEmpty());
    EXPECT_EQ(model.bracketName, QStringLiteral("Exhibition"));
}
