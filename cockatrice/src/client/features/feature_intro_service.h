/** @file feature_intro_service.h @brief Feature introduction service. */

#ifndef FEATURE_INTRO_SERVICE_H
#define FEATURE_INTRO_SERVICE_H

#include "feature_intro.h"
#include "feature_intro_actions.h"

#include <QHash>
#include <QObject>
#include <QString>
#include <libcockatrice/settings/feature_intro_settings.h>
#include <optional>

class CardsDisplaySettings;
class ShortcutsSettings;
class VisualDeckStorageSettings;

/**
 * @brief Decides when a feature introduction may be shown, and records the answer.
 *
 * Owned by `TabSupervisor` and seeded once per launch from
 * `MainWindow::startupConfigCheck`, before the running version overwrites the
 * previous one. The service holds no UI: the corner glyph and the dialog ask it
 * questions and report back, which keeps the rules in one testable place.
 */
class FeatureIntroService : public QObject
{
    Q_OBJECT

public:
    FeatureIntroService(FeatureIntroSettings &settings,
                        CardsDisplaySettings &cards,
                        VisualDeckStorageSettings &visualDeckStorage,
                        ShortcutsSettings &shortcuts,
                        QObject *parent = nullptr);

    /**
     * @brief Seeds and refreshes the stored state for the shipped catalog.
     *
     * @param previousVersion version this install ran before, empty on a clean install
     * @param currentVersion  the running `VERSION_STRING`
     */
    void seed(const QString &previousVersion, const QString &currentVersion);

    /**
     * @brief Every unanswered entry that applies to @a surface, in catalog order.
     *
     * An entry whose @c surface is set only applies where that surface is in front.
     * An entry with no surface applies anywhere. Returns empty while the global
     * switch is off — the entries stay pending rather than being answered for the
     * user. Entries the user configured since they were queued are answered as
     * `Skipped` instead of being listed.
     */
    QList<FeatureIntro> pendingFor(const QString &surface);

    /**
     * @brief True while @a id awaits an answer and its current revision has never
     * been on screen. It drives the glyph's marked tone.
     */
    [[nodiscard]] bool isUnseen(const QString &id) const;

    /** @brief Records that the current revision of @a id has been on screen. */
    void markShown(const QString &id);

    [[nodiscard]] std::optional<FeatureIntroState> stateFor(const QString &id) const;
    [[nodiscard]] FeatureIntroDecision decisionFor(const QString &id) const;
    /**
     * @brief True while the user has not been asked about @a id yet. Drives the settings badge.
     *
     * Static so the badge can ask with the stored state and no service instance.
     */
    [[nodiscard]] static bool isNew(const FeatureIntroSettings &settings, const QString &id);
    /** @brief True while the user has not been asked about @a id and announcements are on. */
    [[nodiscard]] bool isNew(const QString &id) const;
    [[nodiscard]] bool isConfigured(const QString &id) const;
    /** @brief True when the user currently has the classic / off behavior. */
    [[nodiscard]] bool isAlternativeActive(const QString &id) const;

    /**
     * @brief Records @a decision for @a id and applies the matching behavior.
     * @return the undo for the behavior change, empty when nothing changed
     */
    FeatureIntroAction decide(const QString &id, FeatureIntroDecision decision);

    [[nodiscard]] bool isGlobalEnabled() const;

private:
    FeatureIntroSettings &featureIntroSettings;
    CardsDisplaySettings &cards;
    VisualDeckStorageSettings &visualDeckStorage;
    ShortcutsSettings &shortcuts;

    /**
     * @brief Undo for a decline made in this process, by entry id.
     *
     * The exact values a decline replaced can only be restored while the process
     * that made it is running. After a restart the index falls back to the accepted
     * behavior, which is the shipped default.
     */
    QHash<QString, FeatureIntroAction> declinedUndo;
};

#endif // FEATURE_INTRO_SERVICE_H
