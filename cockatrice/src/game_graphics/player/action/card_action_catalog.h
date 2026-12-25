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
#include <QString>

/** @brief Counter colours the catalog exposes. CardCounterSettings has six fixed names. */
inline constexpr int CARD_ACTION_COUNTER_COUNT = 6;

/** @brief One thing a card can do. Order is irrelevant here; CardActionRef::actionsFor() fixes it. */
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
    PT,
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

/** @brief One catalog row: wording, icon, block, panel page, shortcut and toggle flag. */
struct ActionInfo
{
    const char *translationContext;  ///< Translation domain for text and shortText, e.g. "CardMenu".
    const char *text;                ///< Full label, translated with translationContext.
    const char *shortText = nullptr; ///< Button label; nullptr means the button uses text.
    const char *icon;                ///< Resource icon prefix such as "icons/sync", or empty for self-drawn icons.
    CardActionTint tint;             ///< Theme role for the icon.
    CardActionSection section;       ///< Menu block, used for separators.
    CardActionPage page;             ///< Hover-panel page that owns the action.
    const char *shortcut;            ///< Shortcut key suffix after "Player/"; empty for none.
    bool checkable;                  ///< Whether the action has a toggle state.

    /** @brief The catalog row for @p id. */
    static ActionInfo fromId(CardActionId id);
};

/** @brief Catalog helpers shared by every surface. */
namespace CardActions
{
/** @brief The menu block that separates @p id from actions in other blocks. */
CardActionSection section(CardActionId id);

/** @brief The hover-panel page that owns @p id. */
CardActionPage page(CardActionId id);

/** @brief True when @p id has a toggle state (e.g. "skip untapping"). */
bool isCheckable(CardActionId id);

/**
 * @brief True when @p id is rendered on a hover-panel page.
 *
 * Every action is available in the menus. The hover panel's P/T overlay already
 * exposes the Power/Toughness step and flow controls, so those stay menu-only
 * while Set/Reset remain on the panel's Counter page.
 */
bool isPanelAction(CardActionId id);

/**
 * @brief True when @p id opens a modal dialog.
 *
 * The hover panel uses this to defer the call through runModalAction(): its
 * Qt::ToolTip window holds the input grab, so a dialog opened directly lands
 * behind it and cannot be activated.
 */
bool opensDialog(CardActionId id);

/** @brief Resource icon prefix such as "icons/sync", or empty for actions the surface draws itself. */
QString iconKey(CardActionId id);

/** @brief Theme role for the action's icon. */
CardActionTint tint(CardActionId id);

/** @brief Every id the catalog knows. */
const QList<CardActionId> &allIds();
} // namespace CardActions

#endif // COCKATRICE_CARD_ACTION_CATALOG_H
