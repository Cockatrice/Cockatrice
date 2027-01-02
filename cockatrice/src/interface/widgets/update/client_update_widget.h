/**
 * @file client_update_widget.h
 * @ingroup Widgets
 * @ingroup ClientUpdate
 * @brief The update card: channel, release notes, status and download action.
 *
 * One implementation for both surfaces that offer a client update: the modal
 * DlgUpdate and the pending-update quick settings popup. A host only supplies the
 * frame, the card owns the check and the download it starts.
 */

#ifndef CLIENT_UPDATE_WIDGET_H
#define CLIENT_UPDATE_WIDGET_H

#include "../../../client/network/update/client/release_channel.h"

#include <QLoggingCategory>
#include <QPixmap>
#include <QString>
#include <QUrl>
#include <QWidget>
#include <memory>
#include <qtmetamacros.h>

class ClientUpdateChecker;
class QComboBox;
class QDialogButtonBox;
class QLabel;
class QProgressBar;
class QPushButton;
class QShowEvent;
class QTextBrowser;
class UpdateDownloader;

inline Q_LOGGING_CATEGORY(ClientUpdateLog, "client_update_widget");

class ClientUpdateWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ClientUpdateWidget(QWidget *parent = nullptr);
    ~ClientUpdateWidget() override;

    /** Presents a release the window's startup check already fetched. */
    void showRelease(Release *release, bool needToUpdate, bool isCompatible);
    /** Checks the selected channel and shows the result. */
    void beginCheck();
    /** Abandons a download whose progress must not outlive the surface that started it. */
    void cancelDownload();
    /** The host's own button, such as a dialog's Close, joins the card's action row. */
    void setDialogCloseButton(QPushButton *button);
    /** The window that receives the installer hand-off when the host is not an ancestor. */
    void setInstallerHost(QWidget *host);
    /** Whether @p release is the release currently on screen. */
    [[nodiscard]] bool isShowingRelease(const Release *release) const;
    /** The setting and its labels can change while the card sits in a persistent popup. */
    void retranslateUi();

#ifdef WITH_GUI_TEST
    /**
     * @brief Shows a canned release instead of waiting for the live check.
     *
     * The live GitHub check always reports an update on a master build, so the
     * up-to-date layout could not be captured deterministically without this.
     */
    void showReleaseForTest(bool needToUpdate, bool isCompatible);
    /**
     * @brief Leaves the card on the wait state a channel check shows, without a live request.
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
    /** A check started and the card is now the compact wait card. */
    void checkStarted();
    /** A live check ended, whether it found a release, found none, or failed. */
    void checkEnded();
    /** A release replaced the wait card, so a dialog host restores its notes-sized frame. */
    void releaseShown();
    /** A terminal state without notes replaced the wait card, so a dialog host can shrink. */
    void contentShrunk();
    /** A download started or ended, so a dialog host can pin and release its height. */
    void downloadingChanged(bool downloading);
    /** The installer was handed off after a finished download. */
    void downloadCompleted();

protected:
    void showEvent(QShowEvent *event) override;

private slots:
    void finishedUpdateCheck(bool needToUpdate, bool isCompatible, Release *release);
    void updateCheckError(const QString &errorString);
    void startDownload();
    void downloadProgressMade(qint64 bytesRead, qint64 totalBytes);
    void downloadError(const QString &errorString);
    void downloadSuccessful(const QUrl &filepath);
    void gotoDownloadPage();
    void onChannelSelected(int index);
    void toggleIntermediateNotes();

private:
    /** Drops the checker a channel switch or a dismiss left in flight. */
    void stopActiveCheck();
    /** The wait card: clears the previous release and lays the card out for a running check. */
    void resetForCheck();
    void setStatus(const QString &text);
    void setDownloading(bool downloading);
    void warnInstallerIsWaiting();
    void markNotesShown();
    /** Shows the offered release's curated notes. */
    void showLatestReleaseNotes();
    /** Shows the curated notes of the releases between the installed and offered version. */
    void showIntermediateNotes();
    /** Builds the Markdown digest of the intermediate releases. */
    [[nodiscard]] QString intermediateNotesMarkdown() const;
    /** Refreshes the discreet link that toggles between latest and intermediate notes. */
    void updateIntermediateNotesLink();
    void setNotesMarkdown(const QString &markdown);
    /** Explains what the selected channel offers, below the channel selector. */
    void updateChannelInfo();
    [[nodiscard]] static QString localizedChannelName();
    /** The window that receives the installer hand-off, if the card sits under one. */
    [[nodiscard]] QWidget *hostingWindow() const;

    Release *release = nullptr;
    bool compatible = false;
    bool downloading = false;
    /** Whether the card presents an offered update rather than a check. */
    bool updateOffered = false;
    /** Release whose notes the card already reported; empty until the first report. */
    QString shownNotesRelease;
    /** Whether the notes view currently shows the skipped releases instead of the latest. */
    bool showingIntermediateNotes = false;

    QLabel *titleLabel, *versionLabel, *updateNotesLink, *intermediateNotesLink, *statusLabel, *headerIcon,
        *installHintLabel;
    QLabel *channelLabel, *channelInfoLabel;
    QComboBox *channelBox;
    QPixmap checkForUpdatesPixmap, updateAvailablePixmap, updateErrorPixmap, upToDatePixmap;
    QTextBrowser *notesView;
    QProgressBar *progress;
    QPushButton *actionButton, *stopDownload;
    QPushButton *dialogCloseButton = nullptr;
    /** Set when the card's host is a parentless popup, so no ancestor is the window. */
    QWidget *installerHost = nullptr;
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

#endif // CLIENT_UPDATE_WIDGET_H
