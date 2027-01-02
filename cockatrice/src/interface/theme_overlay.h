/**
 * @file theme_overlay.h
 * @ingroup Interface
 */

#ifndef THEME_OVERLAY_H
#define THEME_OVERLAY_H

#include <QByteArray>
#include <QHash>
#include <QMap>
#include <QScopedPointer>
#include <QSet>
#include <QString>
#include <QStringList>

class QTemporaryDir;

/**
 * @brief Writes and removes asset overrides in a user theme overlay directory.
 *
 * Operates on explicit filesystem paths only: no ThemeManager state, widgets or
 * pixmaps. While a snapshot session is active, every path is recorded lazily
 * (original bytes or absence) before its first mutation so a cancel restores the
 * overlay to its exact pre-session state.
 */
class ThemeOverlay
{
public:
    /**
     * @param overlayDir User theme directory that receives overrides.
     * @param themeSearchDirs Ordered search directories of the theme, used to
     *        enumerate owned asset slots during resetAll().
     */
    ThemeOverlay(QString overlayDir, QStringList themeSearchDirs);
    ~ThemeOverlay();

    /** @brief Existing files in the overlay for a slot prefix (all variants and formats). */
    QStringList overlayFiles(const QString &slotId) const;
    /** @brief Overlay files that a port would overwrite or remove. */
    QStringList conflictsForPort(const QString &slotId) const;

    /**
     * @brief Copies the source variants of a slot into the overlay.
     *
     * Removes stale same-slot overlay files first, backs up pre-existing files
     * as `<name>.bak` once per session (never for files created in the session).
     * When confirmed is false and conflictsForPort() is non-empty, writes
     * nothing and returns false.
     * @param slotId Asset prefix, e.g. "zones/handzone".
     * @param sourceFiles Absolute source paths to copy (first match per filename wins).
     * @param confirmed Whether overwriting/removing pre-existing overlay files is allowed.
     * @return True when the slot was ported.
     */
    bool portSlot(const QString &slotId, const QStringList &sourceFiles, bool confirmed);

    /**
     * @brief Imports one custom image for a slot as a plain overlay file.
     *
     * Writes `slotId + "." + lowercased extension`, removing stale plain and
     * `-dark`/`-light` overlay files for the slot first. The source filename is
     * not interpreted. Uses the same conflict, `.bak` and session-snapshot rules
     * as portSlot().
     * @param slotId Asset prefix, e.g. "zones/handzone".
     * @param sourceFile Image file whose extension must be png, jpg, jpeg or svg.
     * @param confirmed Whether replacing/removing pre-existing overlay files is allowed.
     * @return True when the custom image was written.
     */
    bool importSlotImage(const QString &slotId, const QString &sourceFile, bool confirmed);

    /** @brief Deletes the overlay files for a slot prefix. */
    bool resetSlot(const QString &slotId);
    /** @brief Deletes the overlay files of every catalogue asset slot; unknown files stay. */
    bool resetAll();

    /** @brief Starts a snapshot session; returns true when one is already active. */
    bool beginSession();
    /**
     * @brief Restores the overlay to its pre-session state and ends the session.
     *
     * Files and empty directories created during the session are removed,
     * including the overlay root when it did not exist at session start.
     * Pre-existing directories are kept even when they become empty.
     */
    bool restoreSession();
    /** @brief Keeps the changes and drops the snapshot. */
    void endSession();

    /** @brief Whether the active session recorded at least one mutated path. */
    bool hasSessionChanges() const;

    /**
     * @brief Copies layered theme content into a fresh directory.
     *
     * @param sourceDirs Theme directories in lookup precedence order (highest
     *        first, e.g. ThemeManager::themeDirsFor(user, bundled)); later entries
     *        are copied first and earlier entries overwrite them. A lower-priority
     *        variant or plain format that would shadow a higher-priority asset for
     *        the same slot in the single merged directory is skipped.
     * @param destinationDir Directory to create; must not already exist.
     * @return True when every source directory was copied. Files ending in
     *         `.bak` (case-insensitive) are skipped. On failure the caller owns
     *         removing the partial destination.
     */
    static bool materializeTheme(const QStringList &sourceDirs, const QString &destinationDir);

private:
    bool writeSlotFiles(const QString &slotId, const QMap<QString, QByteArray> &desiredFiles, bool confirmed);
    bool recordBeforeMutation(const QString &path);
    bool backupBeforeMutation(const QString &path);
    bool ensureParentDir(const QString &filePath);
    bool writeFileAtomic(const QString &filePath, const QByteArray &bytes);
    void pruneEmptyCreatedDirs();
    QString overlayRoot() const;

    QString overlayDir;
    QStringList themeSearchDirs;
    QScopedPointer<QTemporaryDir> snapshotDir;
    QHash<QString, QString> snapshotPaths; ///< Mutated path -> snapshot copy; empty value means absent pre-session.
    QSet<QString> absentPaths;             ///< Paths that did not exist before the active session.
    QSet<QString> backedUpPaths;           ///< Overlay paths backed up as `<name>.bak` in this session.
    QStringList createdDirs;               ///< Directories created during the active session, top-down.
    int snapshotCounter = 0;
    bool sessionActive = false;
    bool rootCreatedInSession = false; ///< Overlay root did not exist when the session started.
};

#endif
