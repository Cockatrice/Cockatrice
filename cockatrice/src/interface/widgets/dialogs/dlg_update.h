/**
 * @file dlg_update.h
 * @ingroup ClientUpdateDialogs
 */
//! \todo Document this file.

#ifndef DLG_UPDATE_H
#define DLG_UPDATE_H

#include "../../../client/network/update/client/release_channel.h"

#include <QDialog>
#include <QLoggingCategory>
#include <QPixmap>
#include <QString>
#include <QUrl>
#include <QtGlobal>
#include <memory>
#include <qtmetamacros.h>

class ClientUpdateChecker;
class QComboBox;
class QDialogButtonBox;
class QLabel;
class QProgressBar;
class QPushButton;
class QTextBrowser;
class QWidget;
class UpdateDownloader;

inline Q_LOGGING_CATEGORY(DlgUpdateLog, "dlg_update");

class DlgUpdate : public QDialog
{
    Q_OBJECT
public:
    /**
     * @param parent Window that owns the dialog and receives the installer hand-off.
     * @param knownRelease A release the startup check already fetched; skips the second request.
     * @param knownCompatible Whether that release has an automatic download for this platform.
     */
    explicit DlgUpdate(QWidget *parent, Release *knownRelease = nullptr, bool knownCompatible = false);
    ~DlgUpdate() override;

    void done(int result) override;

#ifdef WITH_GUI_TEST
    /**
     * @brief Shows a canned release instead of waiting for the live check.
     *
     * The live GitHub check always reports an update on a master build, so the
     * up-to-date layout could not be captured deterministically without this.
     */
    void showReleaseForTest(bool needToUpdate, bool isCompatible);
    /**
     * @brief Leaves the dialog on the wait card a channel check shows, without a live request.
     *
     * A live check answers too fast to capture that layout reliably.
     */
    void showCheckingForTest();
#endif

signals:
    /** Outcome of a live check, for the window's update glyph. */
    void checkFinished(bool needToUpdate, bool isCompatible, Release *release);
    /** @p release's notes are on screen, so the window can clear its unread mark. */
    void notesShown(Release *release);

protected:
    void showEvent(QShowEvent *event) override;

private slots:
    void finishedUpdateCheck(bool needToUpdate, bool isCompatible, Release *release);
    void updateCheckError(const QString &errorString);
    void startDownload();
    void cancelDownload();
    void downloadProgressMade(qint64 bytesRead, qint64 totalBytes);
    void downloadError(const QString &errorString);
    void downloadSuccessful(const QUrl &filepath);
    void gotoDownloadPage();
    void onChannelSelected(int index);

private:
    void beginUpdateCheck();
    /** Drops the checker that a channel switch or closing the dialog left in flight. */
    void stopActiveCheck();
    /** The wait card: clears the previous release and lays the dialog out for a running check. */
    void resetForCheck();
    void showRelease(Release *release, bool needToUpdate, bool isCompatible);
    void setStatus(const QString &text);
    void setDownloading(bool downloading);
    void warnInstallerIsWaiting();
    void markNotesShown();
    /** Shrinks the dialog to its laid-out content; used by the terminal no-notes states. */
    void fitToContent();
    /** Explains what the selected channel offers, below the channel selector. */
    void updateChannelInfo();
    [[nodiscard]] static QString localizedChannelName();

    Release *release = nullptr;
    bool compatible = false;
    bool downloading = false;
    /** Whether the dialog is currently presenting an offered update rather than a check. */
    bool updateOffered = false;
    /** Release whose notes this dialog already reported; empty until the first report. */
    QString shownNotesRelease;

    QLabel *titleLabel, *versionLabel, *updateNotesLink, *statusLabel, *headerIcon;
    QLabel *channelInfoLabel;
    QComboBox *channelBox;
    QPixmap updateAvailablePixmap, upToDatePixmap;
    QTextBrowser *notesView;
    QProgressBar *progress;
    QPushButton *actionButton, *closeButton, *stopDownload;
    QDialogButtonBox *buttonBox;
    ClientUpdateChecker *activeChecker = nullptr;
    UpdateDownloader *uDownloader;

#ifdef WITH_GUI_TEST
    struct TestRelease;
    /** Set while a canned release is on screen, so the in-flight live check cannot overwrite it. */
    bool testDriven = false;
    std::unique_ptr<TestRelease> testRelease;
#endif
};

#endif
