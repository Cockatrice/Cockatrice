/**
 * @file card_action_catalog.h
 * @ingroup GameMenusCards
 * @brief The one list of things a card can do, shared by its context menu and the hover panel.
 *
 * Both surfaces render the same ordered list of CardActionRef for a card. Each
 * surface switches on the id to build its own primitive, so adding an action
 * without handling it in both is a compile error under -Wswitch. Only the
 * presentation differs (QAction in a menu, button in the panel); availability,
 * order, wording, icons and shortcuts all come from here.
 */

#ifndef COCKATRICE_CARD_ACTION_CATALOG_H
#define COCKATRICE_CARD_ACTION_CATALOG_H

#include <QList>
#include <QMap>
#include <QPair>
#include <QString>
#include <QStringList>
#include <libcockatrice/card/printing/exact_card.h>
#include <libcockatrice/card/relation/card_relation.h>

namespace card_actions
{
/** @brief Counter colours the catalog exposes. CardCounterSettings has six fixed names. */
inline constexpr int CARD_ACTION_COUNTER_COUNT = 6;

/** @brief One thing a card can do. Order is irrelevant here; cardActionsFor() fixes it. */
enum class CardActionId
{
    Tap,
    DoesntUntap,
    Flip,
    Peek,
    Clone,
    Play,
    PlayFacedown,
    Hide,
    Attach,
    Unattach,
    DrawArrow,
    SetAnnotation,
    ReduceLifeByPower,
    SelectAll,
    SelectRow,
    SelectColumn,
    RevealToAll,
    RevealToPlayer,
    MoveToTopLibrary,
    MoveToXFromTop,
    MoveToBottomLibrary,
    MoveToTable,
    MoveToHand,
    MoveToGraveyard,
    MoveToExile,
    PtIncreasePower,
    PtDecreasePower,
    PtIncreaseToughness,
    PtDecreaseToughness,
    PtIncreaseBoth,
    PtDecreaseBoth,
    PtFlowPowerToToughness,
    PtFlowToughnessToPower,
    PtSet,
    PtReset,
    AddCounter,
    RemoveCounter,
    SetCounter,
    CreateRelatedToken,
    CreateAllRelatedTokens,
    ViewRelatedCard
};

/** @brief Menu block, used for separators. Panel pages cut across blocks. */
enum class CardActionSection
{
    Battle,
    Move,
    Reveal,
    Attach,
    Power,
    Life,
    Select,
    Counter,
    Related
};

/** @brief Panel page an action belongs to. Compact actions live on Main, submenu ones elsewhere. */
enum class CardActionPage
{
    Main,
    Move,
    Counter,
    Token
};

/** @brief Theme role, kept local so the catalog does not depend on the client theme. */
enum class CardActionTint
{
    Neutral,
    Positive,
    Negative,
    Informational,
    Hidden,
    Marked,
    Movement
};

/** @brief Label flavour: the menu keeps its '&' mnemonic, buttons drop it. */
enum class CardActionLabelStyle
{
    Menu,
    Button
};

/** @brief Which of a card's zones it sits in. The view/reveal flags refine these. */
enum class CardZoneKind
{
    NoZone,
    Table,
    Stack,
    GraveOrExile,
    Hand,
    OtherZone
};

/** @brief Map a protocol zone name to the catalog's zone kind. Empty name means no zone. */
CardZoneKind cardZoneKindForName(const QString &zoneName);

/** @brief A catalog entry. variant is an index: counter colour, player id, related-card index, or -1. */
struct CardActionRef
{
    CardActionId id;
    int variant = -1;

    bool operator==(const CardActionRef &) const = default;
};

/** @brief A relation the card can create or reveal, resolved against the card database. */
struct RelatedCardEntry
{
    /** @brief Index into the card's full getAllRelatedCards() list, for actCreateRelatedCard(). */
    int relationIndex = -1;
    CardRelation relation;
    /** @brief "n/n Name" when the related card has power/toughness, otherwise just its name. */
    QString displayName;
};

/** @brief One recipient of a reveal. playerId is the value actReveal() expects on the QAction. */
struct RevealTarget
{
    QString name;
    int playerId = -1;

    bool operator==(const RevealTarget &) const = default;
};

/**
 * @brief Everything cardActionsFor() needs to know about the hovered or clicked card.
 *
 * Build it from the card; do not encode availability in the surface. The same
 * context must produce the same list in the menu and the panel.
 */
struct CardActionContext
{
    CardZoneKind zone = CardZoneKind::NoZone;
    /** @brief The card is in a writeable reveal view: actions work but the zone is not the table. */
    bool isViewZone = false;
    /** @brief A read-only reveal view: only Hide and inspect actions make sense. */
    bool revealed = false;
    bool canModify = false;
    bool faceDown = false;
    bool attachedTo = false;
    QMap<int, int> counters;
    /** @brief Six counter display names, in CardCounterSettings order. */
    QStringList counterNames;
    QList<RevealTarget> revealTargets;
    QList<RelatedCardEntry> related;
};

/**
 * @brief Resolve the card's relations against the database.
 *
 * Unresolvable relations are dropped; relationIndex keeps actCreateRelatedCard()
 * pointed at the original list.
 */
QList<RelatedCardEntry> resolveRelatedCards(const ExactCard &card);

/** @brief The ordered action list for a card, or empty when nothing applies. */
QList<CardActionRef> cardActionsFor(const CardActionContext &context);

/** @brief The menu block that separates @p id from actions in other blocks. */
CardActionSection cardActionSection(CardActionId id);

/** @brief The hover-panel page that owns @p id. */
CardActionPage cardActionPage(CardActionId id);

/** @brief True when @p id has a toggle state (currently "skip untapping"). */
bool cardActionIsCheckable(CardActionId id);

/**
 * @brief True when @p id is rendered on a hover-panel page.
 *
 * Every action is available in the menus. The hover panel's P/T overlay already
 * exposes the Power/Toughness step and flow controls, so those stay menu-only
 * while Set/Reset remain on the panel's Counter page.
 */
bool cardActionIsPanelAction(CardActionId id);

/**
 * @brief True when @p id opens a modal dialog.
 *
 * The hover panel uses this to defer the call through runModalAction(): its
 * Qt::ToolTip window holds the input grab, so a dialog opened directly lands
 * behind it and cannot be activated.
 */
bool cardActionOpensDialog(CardActionId id);

/** @brief Shortcut key under Player/, or an empty string when the action has none. */
QString cardActionShortcutKey(const CardActionRef &ref);

/** @brief Resource icon prefix such as "icons/sync", or empty for actions the surface draws itself. */
QString cardActionIconKey(CardActionId id);

/** @brief Theme role for the action's icon. */
CardActionTint cardActionTint(CardActionId id);

/** @brief Menu wording keeps the '&' mnemonic; Button wording drops it and shortens counters. */
QString cardActionLabel(const CardActionRef &ref, const CardActionContext &context, CardActionLabelStyle style);

/** @brief Every id the catalog knows, for the completeness test. */
const QList<CardActionId> &allCardActionIds();
} // namespace card_actions

#endif // COCKATRICE_CARD_ACTION_CATALOG_H
