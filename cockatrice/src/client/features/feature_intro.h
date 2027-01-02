#ifndef FEATURE_INTRO_H
#define FEATURE_INTRO_H

#include <QList>
#include <QString>

/**
 * @file feature_intro.h
 * @brief Description of one feature rollout the client may announce in place.
 *
 * The catalog is static data: one entry per feature whose rollout deserves an
 * introduction. Deciding *whether* to show an entry is the planner's job
 * (`feature_intro_planner.h`). Deciding *when* to show it is the service's
 * (`feature_intro_service.h`). The per-feature settings wiring lives in
 * `feature_intro_actions.h` so this type stays free of client dependencies and
 * stays testable on its own.
 */

/**
 * @brief How the feature relates to the behavior the user already had.
 */
enum class FeatureIntroShape
{
    OptIn,        ///< The feature ships off. The invitation offers to turn it on.
    Rework,       ///< The feature ships on in place of the old behavior. The invitation
                  ///< explains it and offers the classic path back.
    Announcement, ///< The feature ships on with no setting and nothing to decline.
                  ///< The invitation only says where the feature lives.
};

namespace FeatureIntroIds
{
/** @brief Settings keys. These must never change. */
inline constexpr auto HoverCardPanel = "cards-hover-panel";
inline constexpr auto DeckBoxStyle = "visual-deck-storage-deck-box";
inline constexpr auto SendFeedback = "send-feedback";
inline constexpr auto GameShortcuts = "game-shortcuts";
} // namespace FeatureIntroIds

struct FeatureIntro
{
    /**
     * @brief Stable identifier. Also the settings key, so it must never change.
     */
    QString id;
    /**
     * @brief Bumped when the feature changed enough that an earlier decision should be
     * revisited exactly once.
     */
    int revision = 1;
    FeatureIntroShape shape = FeatureIntroShape::OptIn;
    /**
     * @brief First release that contains the feature, as a `VERSION_STRING` prefix
     * (`3.2.0`). An entry is announced once to an install that has never seen it
     * and whose build contains the feature. A clean install is baselined.
     */
    QString introducedIn;

    /**
     * @brief Stable key of the surface whose arrival may announce this feature, e.g.
     * `game` (see `Tab::introSurface()`). The corner glyph only appears while the
     * surface in front matches, so an introduction is never offered where its
     * change cannot be seen. Empty means anywhere: the glyph may appear on every
     * surface until the entry is acknowledged, which is reserved for a change with
     * no screen of its own.
     */
    QString surface;

    /**
     * @brief One line naming the feature.
     */
    QString title;
    /**
     * @brief A user-facing explanation of the feature. Plain text, no HTML.
     */
    QString body;
    /**
     * @brief Keeps the new behavior (`Rework`), turns it on (`OptIn`), or
     * acknowledges the notice (`Announcement`).
     */
    QString acceptLabel;
    /**
     * @brief Keeps the classic behavior (`Rework`) or leaves the feature off (`OptIn`).
     * Empty for `Announcement`, which has nothing to decline.
     */
    QString declineLabel;
    /**
     * @brief Shown in place of the invitation once the user switched to the classic
     * behavior, above the undo. Set for `Rework` only.
     */
    QString declinedOutcome;
    /**
     * @brief Shown on the "New" badge that marks the owning settings group. Empty for
     * `Announcement`.
     */
    QString badgeTooltip;
    /**
     * @brief Stable key of the settings page holding the feature's controls, e.g.
     * `user-interface`. `DlgSettings::openSetting` maps it to the page. Empty for
     * `Announcement`.
     */
    QString settingsPage;
    /**
     * @brief Search query that lands on the feature's settings group, translated in the
     * context that owns the group title so both lookups agree. Empty for `Announcement`.
     */
    QString settingsQuery;
    /// Object name of the settings group that hosts the "New" badge, or empty when
    /// the entry has no badge (every `Announcement` entry has none). The group must
    /// live on `settingsPage` and use a grid layout: the settings dialog finds it by
    /// this name and adds the badge itself.
    QString settingsGroup;

    /**
     * @brief Every feature that can be introduced, in the order the user should see them.
     */
    static const QList<FeatureIntro> &catalog();

    /**
     * @brief The catalog entry with @a id, or nullptr when the catalog no longer ships it.
     */
    static const FeatureIntro *find(const QString &id);
};

#endif // FEATURE_INTRO_H
