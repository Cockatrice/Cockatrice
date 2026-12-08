#include "libcockatrice/card/card_localization.h"
#include "libcockatrice/card/database/card_database.h"
#include "libcockatrice/card/database/card_database_querier.h"
#include "libcockatrice/card/set/card_set.h"
#include "test_card_database_path_provider.h"

#include "gtest/gtest.h"
#include <QDate>
#include <QHash>
#include <QList>
#include <QPair>
#include <QSharedPointer>
#include <QString>
#include <libcockatrice/card/card_info.h>
#include <libcockatrice/card/database/card_database_manager.h>
#include <libcockatrice/card/printing/printing_info.h>
#include <libcockatrice/filters/filter_string.h>
#include <libcockatrice/filters/filter_card.h>
#include <libcockatrice/filters/filter_tree.h>
#include <libcockatrice/interfaces/noop_card_preference_provider.h>
#include <libcockatrice/interfaces/noop_card_set_priority_controller.h>
#include <string>
#include <utility>

namespace
{
class CardQuery;
}

#define QUERY(name, card, query, match)                                                                                \
    TEST_F(CardQuery, name)                                                                                            \
    {                                                                                                                  \
        ASSERT_EQ(FilterString(query).check(card), match);                                                             \
    }

namespace
{

class CardQuery : public ::testing::Test
{
protected:
    void SetUp() override
    {
        CardDatabase *db = new CardDatabase(nullptr, new NoopCardPreferenceProvider(),
                                            new TestCardDatabasePathProvider(), new NoopCardSetPriorityController());
        db->loadCardDatabases();

        cat = db->query()->getCardBySimpleName("Cat");
        notDeadAfterAll = db->query()->getCardBySimpleName("Not Dead");
        truth = db->query()->getCardBySimpleName("Truth");
        doctor = db->query()->getCardBySimpleName("Doctor");
    }
    // void TearDown() override {}

    CardData cat;
    CardData notDeadAfterAll;
    CardData truth;
    CardData doctor;
};

QUERY(Empty, cat, "", true)
QUERY(Typing, cat, "t", true)

QUERY(NonMatchingType, cat, "t:kithkin", false)
QUERY(MatchingType, cat, "t:creature", true)
QUERY(MatchingCreatureType, cat, "t:cat", true)
QUERY(PartialMatchingType, cat, "t:ca", false)
QUERY(MatchingMultiWordType, doctor, "t:\"Time Lord\"", true)
QUERY(Not1, cat, "NOT t:kithkin", true)
QUERY(Not2, cat, "NOT t:creature", false)
QUERY(NonKeyword1, cat, "not t:kithkin", false)
QUERY(NonKeyword2, cat, "t:bat or t:creature", false)
QUERY(NonKeyword3, notDeadAfterAll, "not dead", true)
QUERY(NonKeyword4, truth, "truth or trail", false)
QUERY(Case, cat, "t:cReAtUrE", true)

QUERY(And, cat, "t:creature t:creature", true)
QUERY(And2, cat, "t:creature t:sorcery", false)

QUERY(Or, cat, "t:bat OR t:creature", true)

QUERY(Cmc1, cat, "cmc=2", true)
QUERY(Cmc2, cat, "cmc>3", false)
QUERY(Cmc3, cat, "cmc>1", true)

QUERY(Quotes, cat, "t:\"creature\"", true)

QUERY(Field, cat, "pt:\"3/3\"", true)

QUERY(Color1, cat, "c:g", true)
QUERY(Color2, cat, "c:gw", true)
QUERY(Color3, cat, "c!g", true)
QUERY(Color4, cat, "c!gw", false)

QUERY(SetCodeCaseInsensitive1, cat, "set:cat", true)
QUERY(SetCodeCaseInsensitive2, cat, "set:CAT", true)
QUERY(SetCodeCaseInsensitive3, cat, "set:CAt", true)
QUERY(SetCodeShortForm, cat, "e:cat", true)
QUERY(SetCodeWrongSet, cat, "set:who", false)
QUERY(SetCodeWrongSet2, doctor, "set:cat", false)

QUERY(BracketNextToUnquotedString, cat, "(o:woof OR o:meow)", true)

// Spaces around the colon are optional for all field queries (e.g. "o: flying")
QUERY(OracleSpaceAfterColon, cat, "o: meow", true)
QUERY(OracleSpaceBeforeColon, cat, "o :meow", true)
QUERY(OracleSpacesAroundColon, cat, "o : meow", true)
QUERY(OracleSpaceAfterColonNoMatch, cat, "o: woof", false)
QUERY(TypeSpaceAfterColon, cat, "t: creature", true)
QUERY(FieldSpaceAfterColon, cat, "pt: \"3/3\"", true)

TEST_F(CardQuery, CombatStatQueriesUseNativeFields)
{
    auto card = CardInfo::newInstance("Armored Cat");
    card->setProperty("attack", "4");
    card->setProperty("armor", "2");
    card->setProperty("hp", "7");
    EXPECT_TRUE(FilterString("attack>=4").check(card));
    EXPECT_TRUE(FilterString("armor=2").check(card));
    EXPECT_TRUE(FilterString("hp>6").check(card));
    EXPECT_TRUE(FilterString("HP=7").check(card));
    EXPECT_FALSE(FilterString("hp<7").check(card));
}
QUERY(ColorSpaceAfterColon, cat, "c: g", true)
QUERY(ColorSpaceBeforeOperator, cat, "c !g", true)
QUERY(SetSpaceAfterColon, cat, "set: cat", true)

CardInfoPtr localizedCat()
{
    CardInfoPtr localized = CardInfo::newInstance("Cat", "Meow!", false, {}, {}, {}, {}, {});
    localized->setLocalizedName("de", "Kater");
    localized->setLocalizedText("de", "miaut");
    return localized;
}

CardInfoPtr greenIdentityCard()
{
    return CardInfo::newInstance("Identity Cat", "", false, {{"colors", "G"}, {"coloridentity", "G"}}, {}, {}, {}, {});
}

// A card whose color identity differs from its colors, so that a query reading the wrong one is visible.
CardInfoPtr splitIdentityCard()
{
    return CardInfo::newInstance("Split Identity", "", false, {{"colors", "G"}, {"coloridentity", "W"}}, {}, {}, {},
                                 {});
}

// "ci!" (exactly these color identities) used to read the camelCase "colorIdentity" property instead of the
// lowercase "coloridentity" key, so it matched the empty string and rejected every card.
TEST_F(CardQuery, ColorIdentityExactReadsTheColorIdentityProperty)
{
    const CardData card = splitIdentityCard();
    ASSERT_TRUE(FilterString("ci!w").check(card));
    ASSERT_FALSE(FilterString("ci!g").check(card));
    // "c!" still reads colors, not identity.
    ASSERT_TRUE(FilterString("c!g").check(card));
    ASSERT_FALSE(FilterString("c!w").check(card));
}

// Whitespace belongs around the separator, never inside an operator token: "c i: g" must not
// be read as the color-identity operator "ci" (it is a generic "c" AND a field query on "i").
TEST_F(CardQuery, ColorIdentityOperatorIsNotSplitByWhitespace)
{
    const CardData identityCard = greenIdentityCard();
    ASSERT_TRUE(FilterString("ci:g").check(identityCard));
    ASSERT_TRUE(FilterString("ci: g").check(identityCard));
    ASSERT_TRUE(FilterString("ci : g").check(identityCard));
    ASSERT_FALSE(FilterString("c i: g").check(identityCard));
}

TEST_F(CardQuery, SearchLanguageEnglishMatchesOnlyEnglish)
{
    const CardData localized = localizedCat();
    ASSERT_TRUE(FilterString("Cat", CardSearchLanguage{"de", SearchLanguageMode::English}).check(localized));
    ASSERT_FALSE(FilterString("Kater", CardSearchLanguage{"de", SearchLanguageMode::English}).check(localized));
}

TEST_F(CardQuery, SearchLanguageSelectedMatchesLocalizedNameAndText)
{
    const CardData localized = localizedCat();
    ASSERT_TRUE(FilterString("Kater", CardSearchLanguage{"de", SearchLanguageMode::Selected}).check(localized));
    ASSERT_TRUE(FilterString("o:miaut", CardSearchLanguage{"de", SearchLanguageMode::Selected}).check(localized));
    ASSERT_FALSE(FilterString("Cat", CardSearchLanguage{"de", SearchLanguageMode::Selected}).check(localized));
}

TEST_F(CardQuery, SearchLanguageSelectedFallsBackToEnglishForUntranslatedCards)
{
    const CardData localized = localizedCat();
    ASSERT_TRUE(FilterString("Cat", CardSearchLanguage{"fr", SearchLanguageMode::Selected}).check(localized));
    ASSERT_FALSE(FilterString("Kater", CardSearchLanguage{"fr", SearchLanguageMode::Selected}).check(localized));
}

TEST_F(CardQuery, SearchLanguageBothMatchesEitherLanguage)
{
    const CardData localized = localizedCat();
    ASSERT_TRUE(FilterString("Cat", CardSearchLanguage{"de", SearchLanguageMode::Both}).check(localized));
    ASSERT_TRUE(FilterString("Kater", CardSearchLanguage{"de", SearchLanguageMode::Both}).check(localized));
}

TEST_F(CardQuery, SearchLanguageBothMatchesOracleTextWithSpaceAfterColon)
{
    const CardData localized = localizedCat();
    ASSERT_TRUE(FilterString("o: Meow", CardSearchLanguage{"de", SearchLanguageMode::Both}).check(localized));
    ASSERT_TRUE(FilterString("o: miaut", CardSearchLanguage{"de", SearchLanguageMode::Both}).check(localized));
}

TEST_F(CardQuery, SearchLanguageIsBoundPerInstance)
{
    const CardData localized = localizedCat();

    FilterString germanQuery("Kater", CardSearchLanguage{"de", SearchLanguageMode::Selected});
    ASSERT_TRUE(germanQuery.check(localized));

    // Constructing an English-bound instance afterwards must not change the
    // language the earlier instance searches in.
    FilterString englishQuery("Kater", CardSearchLanguage{"", SearchLanguageMode::English});
    ASSERT_FALSE(englishQuery.check(localized));
    ASSERT_TRUE(germanQuery.check(localized));
}

} // namespace

TEST(GenderFilter, MatchesMseValuesExactlyAndCaseInsensitively)
{
    auto male = CardInfo::newInstance("Guardian-m");
    male->setProperty("gender", "sex male");
    auto female = CardInfo::newInstance("Guardian-f");
    female->setProperty("gender", "sex female");
    auto artificial = CardInfo::newInstance("Automaton");
    artificial->setProperty("gender", "artificial masculine");
    auto missing = CardInfo::newInstance("Unknown");

    FilterTree tree;
    QString term = "SEX MALE";
    CardFilter genderFilter(term, CardFilter::TypeOr, CardFilter::AttrGender);
    tree.termNode(&genderFilter);

    EXPECT_TRUE(tree.acceptsCard(male, CardSearchLanguage{}));
    EXPECT_FALSE(tree.acceptsCard(female, CardSearchLanguage{}));
    EXPECT_FALSE(tree.acceptsCard(artificial, CardSearchLanguage{}));
    EXPECT_FALSE(tree.acceptsCard(missing, CardSearchLanguage{}));
}

TEST(GenderFilter, MultipleSelectionsUseOrAndClearingRestoresAllCards)
{
    auto male = CardInfo::newInstance("Guardian-m");
    male->setProperty("gender", "sex male");
    auto female = CardInfo::newInstance("Guardian-f");
    female->setProperty("gender", "sex female");
    auto neuter = CardInfo::newInstance("Guardian");
    neuter->setProperty("gender", "sex neuter");
    auto duo = CardInfo::newInstance("Sibling Heroes");
    duo->setProperty("gender", "duos siblings");

    FilterTree tree;
    QString maleTerm = "sex male";
    QString femaleTerm = "sex female";
    CardFilter maleFilter(maleTerm, CardFilter::TypeOr, CardFilter::AttrGender);
    CardFilter femaleFilter(femaleTerm, CardFilter::TypeOr, CardFilter::AttrGender);
    tree.termNode(&maleFilter);
    tree.termNode(&femaleFilter);

    EXPECT_TRUE(tree.acceptsCard(male, CardSearchLanguage{}));
    EXPECT_TRUE(tree.acceptsCard(female, CardSearchLanguage{}));
    EXPECT_FALSE(tree.acceptsCard(neuter, CardSearchLanguage{}));
    EXPECT_FALSE(tree.acceptsCard(duo, CardSearchLanguage{}));

    tree.removeFiltersByAttr(CardFilter::AttrGender);
    EXPECT_TRUE(tree.acceptsCard(male, CardSearchLanguage{}));
    EXPECT_TRUE(tree.acceptsCard(female, CardSearchLanguage{}));
    EXPECT_TRUE(tree.acceptsCard(neuter, CardSearchLanguage{}));
    EXPECT_TRUE(tree.acceptsCard(duo, CardSearchLanguage{}));
}

class SetQuery : public ::testing::Test
{
protected:
    void SetUp() override
    {
        // EOE and EOC share a release date, like a set and its Commander counterpart.
        const QDate sharedReleaseDate(2026, 3, 13);
        mainSet = CardSet::newInstance(&controller, "EOE", "Edge of Eternities", "expansion", sharedReleaseDate,
                                       CardSet::PriorityPrimary);
        commanderSet = CardSet::newInstance(&controller, "EOC", "Edge of Eternities Commander", "commander",
                                            sharedReleaseDate, CardSet::PrioritySecondary);
        oldSet = CardSet::newInstance(&controller, "OLD", "Older Set", "expansion", QDate(2020, 1, 1),
                                      CardSet::PriorityPrimary);

        inBothSets = newCardWithPrintings({{"EOE", mainSet}, {"EOC", commanderSet}});
        onlyInCommanderSet = newCardWithPrintings({{"EOC", commanderSet}});
        onlyInOldSet = newCardWithPrintings({{"OLD", oldSet}});

        // SetExpression resolves set codes to release dates through the global set list.
        auto *database = CardDatabaseManager::getInstance();
        database->addSet(mainSet);
        database->addSet(commanderSet);
        database->addSet(oldSet);
    }

    CardInfoPtr newCardWithPrintings(const QList<QPair<QString, CardSetPtr>> &printings)
    {
        SetToPrintingsMap setsInfo;
        for (const auto &printing : printings) {
            setsInfo[printing.first].append(PrintingInfo(printing.second));
        }
        return CardInfo::newInstance("Test Card", "", false, {}, {}, {}, setsInfo, CardInfo::UiAttributes());
    }

    NoopCardSetPriorityController controller;
    CardSetPtr mainSet;
    CardSetPtr commanderSet;
    CardSetPtr oldSet;
    CardInfoPtr inBothSets;
    CardInfoPtr onlyInCommanderSet;
    CardInfoPtr onlyInOldSet;
};

TEST_F(SetQuery, ExactMatchSeparatesSameDaySets)
{
    EXPECT_TRUE(FilterString("set:EOE").check(inBothSets));
    EXPECT_TRUE(FilterString("e:EOE").check(inBothSets));
    EXPECT_TRUE(FilterString("set:EOC").check(inBothSets));
    EXPECT_FALSE(FilterString("set:EOE").check(onlyInCommanderSet));
    EXPECT_TRUE(FilterString("set:EOC").check(onlyInCommanderSet));
}

TEST_F(SetQuery, ExactMatchIsCaseInsensitive)
{
    EXPECT_TRUE(FilterString("set:eoe").check(inBothSets));
    EXPECT_TRUE(FilterString("set:EoE").check(inBothSets));
    EXPECT_FALSE(FilterString("set:eoe").check(onlyInCommanderSet));
}

TEST_F(SetQuery, NotEqualsMatchesPrintingsOutsideTheSet)
{
    EXPECT_FALSE(FilterString("set!EOE").check(inBothSets));
    EXPECT_TRUE(FilterString("set!EOE").check(onlyInCommanderSet));
}

TEST_F(SetQuery, ComparisonMatchesByReleaseDate)
{
    // OLD (2020) predates EOE/EOC (2026-03-13), so comparison operators still use release dates.
    EXPECT_TRUE(FilterString("set<EOE").check(onlyInOldSet));
    EXPECT_FALSE(FilterString("set>EOE").check(onlyInOldSet));
    EXPECT_TRUE(FilterString("set>=EOE").check(inBothSets));
    EXPECT_FALSE(FilterString("set<EOE").check(inBothSets));
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
