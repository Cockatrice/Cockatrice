#include "card_action_catalog.h"
#include "card_action_context.h"
#include "card_action_ref.h"
#include "client/settings/cache_settings.h"
#include "client/settings/card_counter_settings.h"

#include <QCoreApplication>
#include <QDir>
#include <QStandardPaths>
#include <gtest/gtest.h>
#include <libcockatrice/card/card_info.h>
#include <libcockatrice/card/database/card_database.h>
#include <libcockatrice/card/database/card_database_manager.h>
#include <libcockatrice/card/relation/card_relation.h>
#include <set>

namespace
{
QList<CardActionId> idsOf(const QList<CardActionRef> &refs)
{
    QList<CardActionId> ids;
    for (const CardActionRef &ref : refs) {
        ids.append(ref.id);
    }
    return ids;
}

CardActionContext baseContext(CardZoneKind zone)
{
    CardActionContext context;
    context.zone = zone;
    context.canModify = true;
    return context;
}

RelatedCardEntry relatedEntry(int index, const QString &displayName)
{
    RelatedCardEntry entry;
    entry.relationIndex = index;
    entry.relation.name = displayName;
    entry.displayName = displayName;
    return entry;
}

std::set<CardActionId> collectIds(const CardActionContext &context)
{
    std::set<CardActionId> ids;
    for (const CardActionRef &ref : CardActionRef::actionsFor(context)) {
        ids.insert(ref.id);
    }
    return ids;
}
} // namespace

TEST(CardActionCatalog, TableWritableMatchesTheContextMenu)
{
    const CardActionContext context = baseContext(CardZoneKind::Table);

    const QList<CardActionId> expected = {CardActionId::Tap,
                                          CardActionId::DoesntUntap,
                                          CardActionId::Flip,
                                          CardActionId::Clone,
                                          CardActionId::MoveToTopLibrary,
                                          CardActionId::MoveToXFromTop,
                                          CardActionId::MoveToBottomLibrary,
                                          CardActionId::MoveToTable,
                                          CardActionId::MoveToHand,
                                          CardActionId::MoveToGraveyard,
                                          CardActionId::MoveToExile,
                                          CardActionId::Attach,
                                          CardActionId::DrawArrow,
                                          CardActionId::PtIncreasePower,
                                          CardActionId::PtDecreasePower,
                                          CardActionId::PtFlowPowerToToughness,
                                          CardActionId::PtIncreaseToughness,
                                          CardActionId::PtDecreaseToughness,
                                          CardActionId::PtFlowToughnessToPower,
                                          CardActionId::PtIncreaseBoth,
                                          CardActionId::PtDecreaseBoth,
                                          CardActionId::PtSet,
                                          CardActionId::PtReset,
                                          CardActionId::SetAnnotation,
                                          CardActionId::ReduceLifeByPower,
                                          CardActionId::SelectAll,
                                          CardActionId::SelectRow};

    QList<CardActionId> actual = idsOf(CardActionRef::actionsFor(context));
    // Six counters, each Add and Set (no counter is present yet).
    for (int i = 0; i < CARD_ACTION_COUNTER_COUNT; ++i) {
        actual.removeOne(CardActionId::AddCounter);
        actual.removeOne(CardActionId::SetCounter);
    }
    EXPECT_EQ(actual, expected);
}

TEST(CardActionCatalog, TableConditionalsMatchTheCardState)
{
    CardActionContext context = baseContext(CardZoneKind::Table);
    context.faceDown = true;
    context.attachedTo = true;
    context.counters.insert(2, 1);

    const QList<CardActionId> ids = idsOf(CardActionRef::actionsFor(context));
    EXPECT_TRUE(ids.contains(CardActionId::Peek));
    EXPECT_TRUE(ids.contains(CardActionId::Unattach));
    EXPECT_TRUE(ids.contains(CardActionId::RemoveCounter));
}

TEST(CardActionCatalog, ReadOnlyCardIsInspectOnly)
{
    CardActionContext context = baseContext(CardZoneKind::Table);
    context.canModify = false;

    EXPECT_EQ(idsOf(CardActionRef::actionsFor(context)),
              (QList<CardActionId>{CardActionId::DrawArrow, CardActionId::Clone, CardActionId::ReduceLifeByPower,
                                   CardActionId::SelectAll, CardActionId::SelectRow}));
    EXPECT_FALSE(idsOf(CardActionRef::actionsFor(context)).contains(CardActionId::Hide));
}

TEST(CardActionCatalog, RevealedCardHidesButNeverMoves)
{
    CardActionContext context = baseContext(CardZoneKind::OtherZone);
    context.canModify = false;
    context.isReveal = true;

    EXPECT_EQ(idsOf(CardActionRef::actionsFor(context)),
              (QList<CardActionId>{CardActionId::Hide, CardActionId::Clone, CardActionId::SelectAll,
                                   CardActionId::SelectColumn}));
}

TEST(CardActionCatalog, HandRevealsAndMoves)
{
    CardActionContext context = baseContext(CardZoneKind::Hand);
    context.revealTargets = {{.name = QStringLiteral("Bob"), .playerId = 7}};
    context.isViewZone = true;

    const QList<CardActionRef> refs = CardActionRef::actionsFor(context);
    const QList<CardActionId> ids = idsOf(refs);

    EXPECT_TRUE(ids.contains(CardActionId::Play));
    EXPECT_TRUE(ids.contains(CardActionId::RevealToAll));
    EXPECT_TRUE(ids.contains(CardActionId::RevealToPlayer));
    EXPECT_TRUE(ids.contains(CardActionId::Attach));
    EXPECT_TRUE(ids.contains(CardActionId::SelectColumn));
    EXPECT_TRUE(ids.contains(CardActionId::MoveToHand));
    // The player variant carries the id the reveal call expects.
    bool found = false;
    for (const CardActionRef &ref : refs) {
        if (ref.id == CardActionId::RevealToPlayer) {
            EXPECT_EQ(ref.variant, 7);
            found = true;
        }
    }
    EXPECT_TRUE(found);
}

TEST(CardActionCatalog, CustomZoneHasNoAttachButKeepsRevealAndMoves)
{
    CardActionContext context = baseContext(CardZoneKind::OtherZone);

    const QList<CardActionId> ids = idsOf(CardActionRef::actionsFor(context));
    EXPECT_TRUE(ids.contains(CardActionId::RevealToAll));
    EXPECT_TRUE(ids.contains(CardActionId::MoveToTopLibrary));
    EXPECT_FALSE(ids.contains(CardActionId::Attach));
    EXPECT_FALSE(ids.contains(CardActionId::DrawArrow));
    EXPECT_FALSE(ids.contains(CardActionId::CreateRelatedToken));
}

TEST(CardActionCatalog, ZonelessCardOnlyMoves)
{
    CardActionContext context = baseContext(CardZoneKind::NoZone);
    EXPECT_EQ(
        idsOf(CardActionRef::actionsFor(context)),
        (QList<CardActionId>{CardActionId::MoveToTopLibrary, CardActionId::MoveToXFromTop,
                             CardActionId::MoveToBottomLibrary, CardActionId::MoveToTable, CardActionId::MoveToHand,
                             CardActionId::MoveToGraveyard, CardActionId::MoveToExile}));

    context.canModify = false;
    EXPECT_TRUE(CardActionRef::actionsFor(context).isEmpty());
}

TEST(CardActionCatalog, RelatedTokensFollowTheMenuZones)
{
    // The menu offers token creation from the battlefield, the stack, the graveyard/exile and the
    // hand, never from a custom zone.
    for (CardZoneKind zone :
         {CardZoneKind::Table, CardZoneKind::Stack, CardZoneKind::GraveOrExile, CardZoneKind::Hand}) {
        CardActionContext context = baseContext(zone);
        context.related = {relatedEntry(0, QStringLiteral("1/1 Saproling"))};
        EXPECT_EQ(collectIds(context).count(CardActionId::CreateAllRelatedTokens), 1u) << static_cast<int>(zone);
        EXPECT_EQ(collectIds(context).count(CardActionId::CreateRelatedToken), 0u) << static_cast<int>(zone);
        EXPECT_EQ(collectIds(context).count(CardActionId::ViewRelatedCard), 1u) << static_cast<int>(zone);
    }

    CardActionContext custom = baseContext(CardZoneKind::OtherZone);
    custom.related = {relatedEntry(0, QStringLiteral("1/1 Saproling"))};
    EXPECT_EQ(collectIds(custom).count(CardActionId::CreateAllRelatedTokens), 0u);
    EXPECT_EQ(collectIds(custom).count(CardActionId::CreateRelatedToken), 0u);
    // Viewing a related card stays available everywhere the menu offers it.
    EXPECT_EQ(collectIds(custom).count(CardActionId::ViewRelatedCard), 1u);
}

TEST(CardActionCatalog, SingleRelationKeepsTheAllTokensShortcutAndLabel)
{
    CardActionContext context = baseContext(CardZoneKind::Table);
    context.related = {relatedEntry(0, QStringLiteral("1/1 Saproling"))};

    const QList<CardActionRef> refs = CardActionRef::actionsFor(context);
    CardActionRef tokenRef{CardActionId::Tap};
    bool found = false;
    for (const CardActionRef &ref : refs) {
        if (ref.id == CardActionId::CreateAllRelatedTokens) {
            tokenRef = ref;
            found = true;
        }
    }
    ASSERT_TRUE(found);
    EXPECT_EQ(tokenRef.label(context, CardActionLabelStyle::Button), QStringLiteral("Token: 1/1 Saproling"));
    EXPECT_EQ(tokenRef.shortcutKey(), QStringLiteral("Player/aCreateRelatedTokens"));
}

TEST(CardActionCatalog, MultipleRelationsAddAllTokensAndKeepRelationIndexes)
{
    CardActionContext context = baseContext(CardZoneKind::Table);
    context.related = {relatedEntry(3, QStringLiteral("1/1 Elf")), relatedEntry(5, QStringLiteral("2/2 Bear"))};

    const QList<CardActionRef> refs = CardActionRef::actionsFor(context);
    QList<int> tokenIndexes;
    bool allTokens = false;
    for (const CardActionRef &ref : refs) {
        if (ref.id == CardActionId::CreateRelatedToken) {
            tokenIndexes.append(ref.variant);
        }
        if (ref.id == CardActionId::CreateAllRelatedTokens) {
            allTokens = true;
        }
    }
    EXPECT_EQ(tokenIndexes, (QList<int>{0, 1}));
    EXPECT_TRUE(allTokens);
    // The variant indexes the resolved list; the entry carries the original relation index.
    EXPECT_EQ(context.related.at(tokenIndexes.first()).relationIndex, 3);
}

TEST(CardActionCatalog, UnresolvedRelationBeforeResolvedKeepsTheOriginalRelationIndex)
{
    const QString resolvedName = QStringLiteral("Catalog Related Token");
    const CardRelation unresolved{.name = QStringLiteral("Catalog Missing Relation")};
    const CardRelation resolved{.name = resolvedName};
    const CardInfoPtr source = CardInfo::newInstance(QStringLiteral("Catalog Source"), QStringLiteral(""), false, {},
                                                     {unresolved, resolved}, {}, {}, CardInfo::UiAttributes());

    CardDatabase *database = CardDatabaseManager::getInstance();
    database->clear();
    database->addCard(source);
    database->addCard(CardInfo::newInstance(resolvedName));

    const QList<RelatedCardEntry> entries = RelatedCardEntry::resolve(ExactCard(source));
    ASSERT_EQ(entries.size(), 1);
    EXPECT_EQ(entries.first().relationIndex, 1);
    EXPECT_EQ(entries.first().relation.name, resolvedName);

    database->clear();
}

TEST(CardActionCatalog, EveryActionHasAUniqueSlot)
{
    QList<CardActionContext> contexts;
    for (CardZoneKind zone : {CardZoneKind::Table, CardZoneKind::Stack, CardZoneKind::GraveOrExile, CardZoneKind::Hand,
                              CardZoneKind::OtherZone, CardZoneKind::NoZone}) {
        contexts.append(baseContext(zone));
        CardActionContext readOnly = baseContext(zone);
        readOnly.canModify = false;
        contexts.append(readOnly);
    }
    CardActionContext table = baseContext(CardZoneKind::Table);
    table.faceDown = true;
    table.attachedTo = true;
    table.counters.insert(0, 2);
    table.revealTargets = {{.name = QStringLiteral("Bob"), .playerId = 7}};
    table.related = {relatedEntry(0, QStringLiteral("1/1 Elf")), relatedEntry(1, QStringLiteral("2/2 Bear"))};
    contexts.append(table);

    for (const CardActionContext &context : contexts) {
        QList<QPair<int, int>> seen;
        for (const CardActionRef &ref : CardActionRef::actionsFor(context)) {
            const QPair<int, int> key{static_cast<int>(ref.id), ref.variant};
            EXPECT_FALSE(seen.contains(key)) << "duplicate action " << static_cast<int>(ref.id);
            seen.append(key);
        }
    }
}

TEST(CardActionCatalog, EveryIdAppearsInSomeZoneAndHasWording)
{
    std::set<CardActionId> all;
    for (CardActionId id : CardActions::allIds()) {
        all.insert(id);
    }

    std::set<CardActionId> exposed;
    CardActionContext table = baseContext(CardZoneKind::Table);
    table.faceDown = true;
    table.attachedTo = true;
    table.counters.insert(0, 1);
    table.revealTargets = {{.name = QStringLiteral("Bob"), .playerId = 7}};
    table.related = {relatedEntry(0, QStringLiteral("1/1 Elf")), relatedEntry(1, QStringLiteral("2/2 Bear"))};
    for (CardZoneKind zone : {CardZoneKind::Table, CardZoneKind::Stack, CardZoneKind::GraveOrExile, CardZoneKind::Hand,
                              CardZoneKind::OtherZone, CardZoneKind::NoZone}) {
        CardActionContext context = table;
        context.zone = zone;
        for (CardActionId id : collectIds(context)) {
            exposed.insert(id);
        }
    }
    CardActionContext revealed = baseContext(CardZoneKind::OtherZone);
    revealed.isReveal = true;
    for (CardActionId id : collectIds(revealed)) {
        exposed.insert(id);
    }

    EXPECT_EQ(exposed, all);

    // Variant-bearing ids are checked with the variant their surfaces render.
    const CardActionRef revealToPlayer{.id = CardActionId::RevealToPlayer, .variant = 7};
    const CardActionRef createRelatedToken{.id = CardActionId::CreateRelatedToken, .variant = 0};
    const CardActionRef viewRelatedCard{.id = CardActionId::ViewRelatedCard, .variant = 0};
    EXPECT_FALSE(revealToPlayer.label(table, CardActionLabelStyle::Menu).isEmpty());
    EXPECT_FALSE(createRelatedToken.label(table, CardActionLabelStyle::Menu).isEmpty());
    EXPECT_FALSE(viewRelatedCard.label(table, CardActionLabelStyle::Menu).isEmpty());
    for (CardActionId id : CardActions::allIds()) {
        if (id == CardActionId::RevealToPlayer || id == CardActionId::CreateRelatedToken ||
            id == CardActionId::ViewRelatedCard) {
            continue;
        }
        EXPECT_FALSE(CardActionRef{id}.label(table, CardActionLabelStyle::Menu).isEmpty()) << static_cast<int>(id);
    }
}

TEST(CardActionCatalog, MenuUsesFullWordingAndButtonsUseShortText)
{
    const CardActionContext context = baseContext(CardZoneKind::Table);

    EXPECT_EQ(CardActionRef{CardActionId::MoveToTopLibrary}.label(context, CardActionLabelStyle::Menu),
              QStringLiteral("Top of library in random order"));
    EXPECT_EQ(CardActionRef{CardActionId::MoveToTopLibrary}.label(context, CardActionLabelStyle::Button),
              QStringLiteral("Top of library"));
    EXPECT_EQ(CardActionRef{CardActionId::ReduceLifeByPower}.label(context, CardActionLabelStyle::Menu),
              QStringLiteral("Reduce life by power"));
    EXPECT_EQ(CardActionRef{CardActionId::ReduceLifeByPower}.label(context, CardActionLabelStyle::Button),
              QStringLiteral("Reduce life"));
    EXPECT_EQ(CardActionRef{CardActionId::MoveToXFromTop}.label(context, CardActionLabelStyle::Menu),
              QStringLiteral("X cards from the top of library..."));
    EXPECT_EQ(CardActionRef{CardActionId::MoveToXFromTop}.label(context, CardActionLabelStyle::Button),
              QStringLiteral("X from top..."));
    for (CardActionId id : CardActions::allIds()) {
        EXPECT_FALSE(CardActionRef{id}.label(context, CardActionLabelStyle::Menu).contains(QLatin1Char('&')))
            << static_cast<int>(id);
    }
}

TEST(CardActionCatalog, ShortcutKeysUseTheExistingPlayerActions)
{
    const CardActionContext context = baseContext(CardZoneKind::Table);
    EXPECT_EQ(CardActionRef{CardActionId::Tap}.shortcutKey(), QStringLiteral("Player/aTap"));
    const CardActionRef addCounter{.id = CardActionId::AddCounter, .variant = 0};
    EXPECT_EQ(addCounter.shortcutKey(), QStringLiteral("Player/aCCRed"));
    const CardActionRef removeCounter{.id = CardActionId::RemoveCounter, .variant = 5};
    EXPECT_EQ(removeCounter.shortcutKey(), QStringLiteral("Player/aRCMagenta"));
    EXPECT_EQ(CardActionRef{CardActionId::MoveToExile}.shortcutKey(), QStringLiteral("Player/aMoveToExile"));
    EXPECT_TRUE(CardActionRef{CardActionId::MoveToXFromTop}.shortcutKey().isEmpty());
    const CardActionRef createRelatedToken{.id = CardActionId::CreateRelatedToken, .variant = 0};
    EXPECT_TRUE(createRelatedToken.shortcutKey().isEmpty());
    Q_UNUSED(context);
}

TEST(CardActionCatalog, CounterWordingShowsTheColour)
{
    const CardActionContext context = baseContext(CardZoneKind::Table);
    const CardActionRef addCounter{.id = CardActionId::AddCounter, .variant = 0};
    const QString counterName = SettingsCache::instance().cardCounters().displayName(0);
    EXPECT_EQ(addCounter.label(context, CardActionLabelStyle::Menu),
              QStringLiteral("Add counter (%1)").arg(counterName));
    EXPECT_EQ(addCounter.label(context, CardActionLabelStyle::Button), QStringLiteral("Add"));
}

TEST(CardActionCatalog, PanelCounterPageLeavesPowerTweaksToTheMenu)
{
    CardActionContext context = baseContext(CardZoneKind::Table);
    context.faceDown = true;
    context.attachedTo = true;
    context.counters.insert(0, 2);

    QList<CardActionId> panelCounter;
    for (const CardActionRef &ref : CardActionRef::actionsFor(context)) {
        if (CardActions::page(ref.id) == CardActionPage::Counter && CardActions::isPanelAction(ref.id)) {
            panelCounter.append(ref.id);
        }
    }
    EXPECT_TRUE(panelCounter.contains(CardActionId::PtSet));
    EXPECT_TRUE(panelCounter.contains(CardActionId::PtReset));
    EXPECT_TRUE(panelCounter.contains(CardActionId::AddCounter));
    EXPECT_TRUE(panelCounter.contains(CardActionId::RemoveCounter));
    EXPECT_TRUE(panelCounter.contains(CardActionId::SetCounter));
    for (CardActionId id :
         {CardActionId::PtIncreasePower, CardActionId::PtDecreasePower, CardActionId::PtIncreaseToughness,
          CardActionId::PtDecreaseToughness, CardActionId::PtIncreaseBoth, CardActionId::PtDecreaseBoth,
          CardActionId::PtFlowPowerToToughness, CardActionId::PtFlowToughnessToPower}) {
        EXPECT_FALSE(CardActions::isPanelAction(id));
        EXPECT_FALSE(panelCounter.contains(id));
    }
}

TEST(CardActionCatalog, PanelPagesCoverTheWholeList)
{
    CardActionContext context = baseContext(CardZoneKind::Table);
    context.revealTargets = {{.name = QStringLiteral("Bob"), .playerId = 7}};
    context.related = {relatedEntry(0, QStringLiteral("1/1 Elf"))};
    const QList<CardActionRef> refs = CardActionRef::actionsFor(context);

    QList<CardActionRef> paged;
    for (CardActionPage page :
         {CardActionPage::Main, CardActionPage::Move, CardActionPage::Counter, CardActionPage::Token}) {
        QList<CardActionRef> pageRefs;
        for (const CardActionRef &ref : refs) {
            if (CardActions::page(ref.id) == page) {
                pageRefs.append(ref);
            }
        }
        // A page keeps the catalog order for the actions it owns.
        for (int i = 1; i < pageRefs.size(); ++i) {
            EXPECT_LT(refs.indexOf(pageRefs.at(i - 1)), refs.indexOf(pageRefs.at(i)));
        }
        paged.append(pageRefs);
    }

    // Every action lands on exactly one page, and no page invents one.
    EXPECT_EQ(paged.size(), refs.size());
    for (const CardActionRef &ref : refs) {
        EXPECT_EQ(paged.count(ref), 1) << static_cast<int>(ref.id);
    }
}

int main(int argc, char **argv)
{
    // Redirect SettingsCache reads/writes (app-data location) away from the real user profile.
    QStandardPaths::setTestModeEnabled(true);
    QCoreApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("CockatriceTest"));
    QCoreApplication::setApplicationName(
        QStringLiteral("card-action-catalog-test-%1").arg(QCoreApplication::applicationPid()));

    ::testing::InitGoogleTest(&argc, argv);
    int result = RUN_ALL_TESTS();

    if (!::testing::GTEST_FLAG(list_tests)) {
        QDir(SettingsCache::instance().getDataPath()).removeRecursively();
        QDir(SettingsCache::instance().getCachePath()).removeRecursively();
    }

    return result;
}
