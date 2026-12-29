#include "interface/widgets/deck_analytics/deck_list_statistics_analyzer.h"

#include <QHash>
#include <QSharedPointer>
#include <QString>
#include <gtest/gtest.h>
#include <libcockatrice/card/card_info.h>
#include <libcockatrice/card/database/card_database.h>
#include <libcockatrice/card/database/card_database_manager.h>
#include <libcockatrice/deck_list/deck_list.h>
#include <libcockatrice/deck_list/deck_list_node_tree.h>
#include <libcockatrice/deck_list/tree/inner_deck_list_node.h>
#include <libcockatrice/models/deck_list/deck_list_model.h>

namespace
{

class ManaProductionTest : public testing::Test
{
protected:
    CardDatabase *database = CardDatabaseManager::getInstance();
    QSharedPointer<DeckList> deck = QSharedPointer<DeckList>::create();
    DeckListModel model{nullptr, deck};
    DeckListStatisticsAnalyzer analyzer{nullptr, &model};

    void SetUp() override
    {
        database->clear();
    }

    void TearDown() override
    {
        database->clear();
    }

    void addCard(const QString &name, const QString &text, int amount = 1)
    {
        database->addCard(CardInfo::newInstance(name, text, false, {}, {}, {}, {}, {}));
        deck->getTree()->addCard(name, amount, DECK_ZONE_MAIN, -1);
    }

    void expectProduction(const QHash<QString, int> &pips, const QHash<QString, int> &cards)
    {
        analyzer.analyze();
        EXPECT_EQ(analyzer.getProductionPipCount(), pips);
        EXPECT_EQ(analyzer.getProductionCardCount(), cards);
    }
};

TEST_F(ManaProductionTest, SingleSymbol)
{
    addCard("Mountain", "({T}: Add {R}.)", 3);
    expectProduction({{"R", 3}}, {{"R", 3}});
}

TEST_F(ManaProductionTest, EitherOfTwoColors)
{
    addCard("Inspiring Vantage",
            "This land enters tapped unless you control two or fewer other lands.\n{T}: Add {R} or {W}.", 4);
    expectProduction({{"R", 4}, {"W", 4}}, {{"R", 4}, {"W", 4}});
}

TEST_F(ManaProductionTest, AnyOfThreeColors)
{
    addCard("Arcane Sanctum", "This land enters tapped.\n{T}: Add {W}, {U}, or {B}.");
    expectProduction({{"W", 1}, {"U", 1}, {"B", 1}}, {{"W", 1}, {"U", 1}, {"B", 1}});
}

TEST_F(ManaProductionTest, SeveralSymbolsAtOnce)
{
    addCard("Sol Ring", "{T}: Add {C}{C}.");
    addCard("Boros Signet", "{1}, {T}: Add {R}{W}.");
    expectProduction({{"C", 2}, {"R", 1}, {"W", 1}}, {{"C", 1}, {"R", 1}, {"W", 1}});
}

TEST_F(ManaProductionTest, SeveralAbilities)
{
    addCard("Battlefield Forge", "{T}: Add {C}.\n{T}: Add {R} or {W}. This land deals 1 damage to you.");
    expectProduction({{"C", 1}, {"R", 1}, {"W", 1}}, {{"C", 1}, {"R", 1}, {"W", 1}});
}

TEST_F(ManaProductionTest, AlternativesDoNotStack)
{
    addCard("Rugged Prairie", "{T}: Add {C}.\n{R/W}, {T}: Add {R}{R}, {R}{W}, or {W}{W}.");
    expectProduction({{"C", 1}, {"R", 2}, {"W", 2}}, {{"C", 1}, {"R", 1}, {"W", 1}});
}

TEST_F(ManaProductionTest, AnyColor)
{
    addCard("Springleaf Drum", "{T}, Tap an untapped creature you control: Add one mana of any color.", 4);
    expectProduction({{"W", 4}, {"U", 4}, {"B", 4}, {"R", 4}, {"G", 4}},
                     {{"W", 4}, {"U", 4}, {"B", 4}, {"R", 4}, {"G", 4}});
}

TEST_F(ManaProductionTest, SymbolsOutsideOfTheAbilityAreIgnored)
{
    addCard("Keldon Megaliths", "This land enters tapped.\n{T}: Add {R}.\nHellbent — {1}{R}, {T}: This land deals 1 "
                                "damage to any target. Activate only if you have no cards in hand.");
    expectProduction({{"R", 1}}, {{"R", 1}});
}

} // namespace

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
