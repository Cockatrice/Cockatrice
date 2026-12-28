#include "api_response/commander_spellbook_estimate_bracket_result.h"
#include "commander_spellbook_bracket_explainer.h"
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

const BracketExplanationSection *findSection(const BracketExplanation &explanation, const QString &title)
{
    for (const auto &section : explanation.sections) {
        if (section.title == title) {
            return &section;
        }
    }
    return nullptr;
}
} // namespace

TEST(CommanderSpellbookBracketExplainerTest, FullResponseProducesExpectedSections)
{
    const EstimateBracketResult result =
        EstimateBracketResult::fromJson(CommanderSpellbookTestData::fullEstimateResponse());
    const BracketExplanation explanation = BracketExplainer::explain(result);

    EXPECT_EQ(explanation.bracket, QStringLiteral("R"));
    ASSERT_EQ(explanation.sections.size(), 3);
    EXPECT_TRUE(explanation.sections.at(0).title == QStringLiteral("Game-changing cards"));
    EXPECT_TRUE(explanation.sections.at(0).bulletPoints.contains(
        QStringLiteral("Your deck contains 1 game-changing cards, such as Ancient Tomb.")));
    EXPECT_TRUE(explanation.sections.at(1).title == QStringLiteral("Mass land denial"));
    EXPECT_TRUE(explanation.sections.at(1).bulletPoints.contains(
        QStringLiteral("The deck contains 2 mass land denial cards (Gaea's Cradle).")));
    EXPECT_TRUE(explanation.sections.at(2).title == QStringLiteral("Two-card combos"));
    EXPECT_TRUE(explanation.sections.at(2).bulletPoints.contains(
        QStringLiteral("1 arguable two-card combo variants were identified.")));

    for (const auto &section : explanation.sections) {
        EXPECT_FALSE(section.title.isEmpty());
        EXPECT_FALSE(section.bulletPoints.isEmpty());
        for (const auto &bullet : section.bulletPoints) {
            EXPECT_FALSE(bullet.isEmpty());
            EXPECT_FALSE(bullet.contains(QStringLiteral("template"), Qt::CaseInsensitive));
        }
    }
}

TEST(CommanderSpellbookBracketExplainerTest, ExtraTurnsLockAndComboCountsAreReported)
{
    EstimateBracketResult result;

    auto extraTurnCard = makeCard(QStringLiteral("Time Warp"));
    extraTurnCard.extraTurn = true;
    result.cards.append(extraTurnCard);

    auto lockCombo = makeCombo(QStringLiteral("lock"));
    lockCombo.lock = true;
    result.combos.append(lockCombo);

    auto skipCombo = makeCombo(QStringLiteral("skip"));
    skipCombo.skipTurns = true;
    result.combos.append(skipCombo);

    auto extraTurnCombo = makeCombo(QStringLiteral("turns"));
    extraTurnCombo.extraTurn = true;
    result.combos.append(extraTurnCombo);

    auto massLandDenialCombo = makeCombo(QStringLiteral("mld"));
    massLandDenialCombo.massLandDenial = true;
    result.combos.append(massLandDenialCombo);

    auto definiteCombo = makeCombo(QStringLiteral("definite"));
    definiteCombo.definitelyTwoCard = true;
    result.combos.append(definiteCombo);

    BracketExplanation explanation = BracketExplainer::explain(result);

    const BracketExplanationSection *extraTurns = findSection(explanation, QStringLiteral("Extra turns"));
    ASSERT_NE(extraTurns, nullptr);
    EXPECT_EQ(extraTurns->bulletPoints,
              (QStringList{QStringLiteral("The deck contains 1 extra-turn cards (Time Warp)."),
                           QStringLiteral("1 extra-turn combo variants were identified.")}));

    const BracketExplanationSection *massLandDenial = findSection(explanation, QStringLiteral("Mass land denial"));
    ASSERT_NE(massLandDenial, nullptr);
    EXPECT_EQ(massLandDenial->bulletPoints,
              QStringList{QStringLiteral("1 mass land denial combo variants were identified.")});

    const BracketExplanationSection *lockPieces = findSection(explanation, QStringLiteral("Lock pieces"));
    ASSERT_NE(lockPieces, nullptr);
    EXPECT_EQ(lockPieces->bulletPoints, (QStringList{QStringLiteral("1 lock combo variants were detected."),
                                                     QStringLiteral("1 skip-turn combo variants were detected.")}));

    const BracketExplanationSection *twoCardCombos = findSection(explanation, QStringLiteral("Two-card combos"));
    ASSERT_NE(twoCardCombos, nullptr);
    EXPECT_EQ(twoCardCombos->bulletPoints,
              QStringList{QStringLiteral("1 definite two-card combo variants were identified.")});
}

TEST(CommanderSpellbookBracketExplainerTest, CardCountsUseQuantityAndTruncateNames)
{
    EstimateBracketResult result;
    for (int i = 1; i <= 7; ++i) {
        auto card = makeCard(QStringLiteral("Game Changer %1").arg(i));
        card.gameChanger = true;
        result.cards.append(card);
    }

    const BracketExplanation explanation = BracketExplainer::explain(result);
    const BracketExplanationSection *section = findSection(explanation, QStringLiteral("Game-changing cards"));
    ASSERT_NE(section, nullptr);
    ASSERT_EQ(section->bulletPoints.size(), 1);
    EXPECT_EQ(section->bulletPoints.at(0),
              QStringLiteral("Your deck contains 7 game-changing cards, such as Game Changer 1, Game Changer 2, "
                             "Game Changer 3, Game Changer 4, Game Changer 5, and 2 more."));
}

TEST(CommanderSpellbookBracketExplainerTest, EmptyResultHasNoSections)
{
    EstimateBracketResult result;
    result.bracketTag = QStringLiteral("E");

    const BracketExplanation explanation = BracketExplainer::explain(result);

    EXPECT_EQ(explanation.bracket, QStringLiteral("E"));
    EXPECT_TRUE(explanation.sections.isEmpty());
    EXPECT_TRUE(explanation.isEmpty());
}
