#ifndef FEATURE_INTRO_PLANNER_H
#define FEATURE_INTRO_PLANNER_H

#include "feature_intro.h"

#include <QHash>
#include <QList>
#include <QPair>
#include <QSet>
#include <QStringList>
#include <libcockatrice/settings/feature_intro_settings.h>

/**
 * @file feature_intro_planner.h
 * @brief Decides which feature introductions this install still has to see.
 *
 * The planner only works on the data it is given, so it can be tested without a
 * client. It answers two questions: which states the store should hold, and
 * which entries should invite the user now. It does not read the clock, write
 * settings, or depend on being called once per launch.
 */

struct FeatureIntroPlan
{
    /// States to write, for entries the store has never seen or has seen at an
    /// older revision. Empty when the store is already current.
    QList<QPair<QString, FeatureIntroState>> writes;
    /// Entries whose decided state is still `Pending`, in catalog order.
    QStringList due;

    /**
     * @brief Seeds and refreshes the stored state for @a catalog.
     *
     * - An install with no previous version is new, so every entry is `Baseline`:
     *   a feature that was always there is not news.
     * - An install that already ran is asked about every entry it has never seen, as
     *   long as this build contains the feature (@c introducedIn at or before the
     *   running version). So adding an entry to the catalog announces it once to every
     *   existing install, even one already on the release line where it shipped.
     * - An entry the user already configured is `Skipped` and never invites them.
     * - A revision bump re-queues an existing decision exactly once: the write records
     *   the new revision, so the following run finds nothing to do.
     *
     * @param catalog         shipped entries, in presentation order
     * @param knownStates     state per id, as stored. Missing ids have never been seen
     * @param configuredIds   ids whose settings the user already changed by hand
     * @param previousVersion the version this install ran before, empty on a clean install
     * @param currentVersion  the running `VERSION_STRING`, prerelease suffix included
     */
    static FeatureIntroPlan create(const QList<FeatureIntro> &catalog,
                                   const QHash<QString, FeatureIntroState> &knownStates,
                                   const QSet<QString> &configuredIds,
                                   const QString &previousVersion,
                                   const QString &currentVersion);
};

#endif // FEATURE_INTRO_PLANNER_H
