#include "dlg_update.h"

#include "../../../client/network/update/client/release_notes.h"
#include "../../../client/settings/cache_settings.h"
#include "../../theme_icon.h"
#include "../client/network/update/client/client_update_checker.h"
#include "../client/network/update/client/release_channel.h"
#include "../interface/window_main.h"
#include "update/client/update_downloader.h"

#include <QApplication>
#include <QComboBox>
#include <QCoreApplication>
#include <QDate>
#include <QDebug>
#include <QDesktopServices>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QLayout>
#include <QLocale>
#include <QMessageBox>
#include <QMessageLogger>
#include <QObject>
#include <QProcess>
#include <QProgressBar>
#include <QPushButton>
#include <QSize>
#include <QSizePolicy>
#include <QSslSocket>
#include <QTextBrowser>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>
#include <libcockatrice/settings/updates_settings.h>
#include <libcockatrice/utility/qt_utils.h>
#include <qnamespace.h>
#include <version_string.h>

// Executable that, when it sits next to the downloaded update installer, is installed instead of
// it. A packager shipping a custom build - or someone testing one - can drop the file there and
// have Cockatrice run it rather than the official installer, without the release channel having to
// host an installer for that build. It is a drop-in and is run with the same arguments.
static const QString UPDATE_INSTALLER_OVERRIDE = "Cockatrice-Update-Override.exe";

namespace
{
/// The notes-sized frame the dialog opens at. A running check drops it so the wait is a compact
/// card; showRelease() puts it back before the notes are shown.
constexpr QSize UPDATE_DIALOG_MINIMUM_SIZE{460, 340};
constexpr QSize UPDATE_DIALOG_PREFERRED_SIZE{560, 520};
} // namespace

QString DlgUpdate::localizedChannelName()
{
    return tr(SettingsCache::instance().getUpdateReleaseChannel()->getName().toUtf8());
}

#ifdef WITH_GUI_TEST
/**
 * A fixed release for the layout capture. The marker block is deliberately
 * longer than the notes view so the link above it can be shown without scrolling.
 */
struct DlgUpdate::TestRelease : public Release
{
    TestRelease()
    {
        setName(QStringLiteral("v9.9.9-test"));
        setPublishDate(QDate(2030, 1, 1));
        setDescriptionUrl(QStringLiteral("https://github.com/Cockatrice/Cockatrice/releases/tag/v9.9.9-test"));
        setChangelog(QStringLiteral("<!-- app-notes:start -->\n"
                                    "### Test release notes\n\n"
                                    "- Canned note 01 for the update dialog layout capture.\n"
                                    "- Canned note 02 for the update dialog layout capture.\n"
                                    "- Canned note 03 for the update dialog layout capture.\n"
                                    "- Canned note 04 for the update dialog layout capture.\n"
                                    "- Canned note 05 for the update dialog layout capture.\n"
                                    "- Canned note 06 for the update dialog layout capture.\n"
                                    "- Canned note 07 for the update dialog layout capture.\n"
                                    "- Canned note 08 for the update dialog layout capture.\n"
                                    "- Canned note 09 for the update dialog layout capture.\n"
                                    "- Canned note 10 for the update dialog layout capture.\n"
                                    "- Canned note 11 for the update dialog layout capture.\n"
                                    "- Canned note 12 for the update dialog layout capture.\n"
                                    "- Canned note 13 for the update dialog layout capture.\n"
                                    "- Canned note 14 for the update dialog layout capture.\n"
                                    "- Canned note 15 for the update dialog layout capture.\n"
                                    "- Canned note 16 for the update dialog layout capture.\n"
                                    "- Canned note 17 for the update dialog layout capture.\n"
                                    "- Canned note 18 for the update dialog layout capture.\n"
                                    "- Canned note 19 for the update dialog layout capture.\n"
                                    "- Canned note 20 for the update dialog layout capture.\n"
                                    "- Canned note 21 for the update dialog layout capture.\n"
                                    "- Canned note 22 for the update dialog layout capture.\n"
                                    "- Canned note 23 for the update dialog layout capture.\n"
                                    "- Canned note 24 for the update dialog layout capture.\n"
                                    "<!-- app-notes:end -->\n"));
    }
};
#endif

DlgUpdate::~DlgUpdate() = default;

DlgUpdate::DlgUpdate(QWidget *parent, Release *knownRelease, bool knownCompatible) : QDialog(parent)
{
    setObjectName("updateDialog");
    setWindowTitle(tr("Cockatrice Update"));
    setMinimumSize(UPDATE_DIALOG_MINIMUM_SIZE);
    resize(UPDATE_DIALOG_PREFERRED_SIZE);

    headerIcon = new QLabel(this);
    headerIcon->setObjectName("updateHeaderIcon");
    updateAvailablePixmap = loadThemedIcon(QStringLiteral("icons/arrow_to_bottom"), IconTint::primary())
                                .pixmap(QSize(32, 32), qApp->devicePixelRatio());
    upToDatePixmap = loadThemedIcon(QStringLiteral("icons/ready_start"), AppColor::Positive)
                         .pixmap(QSize(32, 32), qApp->devicePixelRatio());
    headerIcon->setPixmap(updateAvailablePixmap);
    headerIcon->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    // Only an offered update or the up-to-date result shows a glyph.
    headerIcon->setVisible(false);

    titleLabel = new QLabel(this);
    titleLabel->setObjectName("updateTitleLabel");
    QFont titleFont = QtUtils::boldFont(titleLabel->font());
    if (titleFont.pointSizeF() > 0) {
        titleFont.setPointSizeF(titleFont.pointSizeF() * 1.3);
    }
    titleLabel->setFont(titleFont);
    titleLabel->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    titleLabel->setWordWrap(true);

    versionLabel = new QLabel(this);
    versionLabel->setObjectName("updateVersionLabel");
    versionLabel->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    versionLabel->setWordWrap(true);

    updateNotesLink = new QLabel(this);
    updateNotesLink->setObjectName("updateNotesLink");
    updateNotesLink->setTextFormat(Qt::RichText);
    updateNotesLink->setOpenExternalLinks(true);
    updateNotesLink->setTextInteractionFlags(Qt::TextBrowserInteraction);
    updateNotesLink->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    updateNotesLink->setWordWrap(true);
    updateNotesLink->setVisible(false);

    // The channel can be switched without leaving the dialog; picking another one
    // starts a fresh check immediately.
    channelBox = new QComboBox(this);
    channelBox->setObjectName("updateChannelBox");
    for (ReleaseChannel *channel : SettingsCache::instance().getUpdateReleaseChannels()) {
        channelBox->addItem(tr(channel->getName().toUtf8()));
    }
    channelBox->setCurrentIndex(SettingsCache::instance().getUpdateReleaseChannelIndex());
    connect(channelBox, qOverload<int>(&QComboBox::currentIndexChanged), this, &DlgUpdate::onChannelSelected);

    auto *channelLabel = new QLabel(tr("Update channel:"), this);
    channelLabel->setObjectName("updateChannelLabel");

    channelInfoLabel = new QLabel(this);
    channelInfoLabel->setObjectName("updateChannelInfoLabel");
    channelInfoLabel->setWordWrap(true);

    auto *channelRow = QtUtils::makeLayout<QHBoxLayout>(nullptr, 8);
    channelRow->addWidget(channelLabel);
    channelRow->addWidget(channelBox);
    channelRow->addStretch();
    updateChannelInfo();

    statusLabel = new QLabel(this);
    statusLabel->setObjectName("updateStatusLabel");
    statusLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    statusLabel->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    statusLabel->setWordWrap(true);

    notesView = new QTextBrowser(this);
    notesView->setObjectName("updateNotesView");
    notesView->setOpenExternalLinks(true);
    notesView->setMinimumHeight(180);
    notesView->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    progress = new QProgressBar(this);
    progress->setObjectName("updateProgress");
    progress->setVisible(false);

    actionButton = new QPushButton(this);
    actionButton->setObjectName("updateDownloadButton");
    closeButton = new QPushButton(tr("Close"), this);
    closeButton->setObjectName("updateCloseButton");
    stopDownload = new QPushButton(tr("Cancel Download"), this);
    stopDownload->setObjectName("updateCancelDownloadButton");

    buttonBox = new QDialogButtonBox(this);
    // ActionRole, not AcceptRole: a download starts inside the dialog and must not close it.
    buttonBox->addButton(actionButton, QDialogButtonBox::ActionRole);
    buttonBox->addButton(stopDownload, QDialogButtonBox::ActionRole);
    buttonBox->addButton(closeButton, QDialogButtonBox::RejectRole);
    // addButton() shows a button, so hide the action buttons again; showRelease() and
    // setDownloading() toggle them.
    actionButton->setVisible(false);
    stopDownload->setVisible(false);

    connect(actionButton, &QPushButton::clicked, this, &DlgUpdate::startDownload);
    connect(stopDownload, &QPushButton::clicked, this, &DlgUpdate::cancelDownload);
    connect(closeButton, &QPushButton::clicked, this, &DlgUpdate::reject);

    auto *headerText = QtUtils::makeLayout<QVBoxLayout>(nullptr, 4);
    headerText->addWidget(titleLabel);
    headerText->addWidget(versionLabel);
    headerText->addWidget(updateNotesLink);

    auto *header = QtUtils::makeLayout<QHBoxLayout>(nullptr, 12);
    header->addWidget(headerIcon, 0, Qt::AlignTop);
    header->addLayout(headerText, 1);

    auto *layout = QtUtils::makeLayout<QVBoxLayout>(this, 12, 12);
    layout->addLayout(header);
    layout->addLayout(channelRow);
    layout->addWidget(channelInfoLabel);
    layout->addWidget(notesView, 1);
    layout->addWidget(statusLabel);
    layout->addWidget(progress);
    layout->addWidget(buttonBox);
    setLayout(layout);

    // Initialize the checker and downloader class
    uDownloader = new UpdateDownloader(this);
    connect(uDownloader, &UpdateDownloader::downloadSuccessful, this, &DlgUpdate::downloadSuccessful);
    connect(uDownloader, &UpdateDownloader::progressMade, this, &DlgUpdate::downloadProgressMade);
    connect(uDownloader, &UpdateDownloader::error, this, &DlgUpdate::downloadError);

    if (knownRelease != nullptr) {
        // The startup check already fetched this release; a second request would only make the
        // dialog wait.
        showRelease(knownRelease, true, knownCompatible);
    } else {
        beginUpdateCheck();
    }
}

void DlgUpdate::done(int result)
{
    // Leaving the dialog abandons the partial download.
    if (downloading) {
        cancelDownload();
    }
    QDialog::done(result);
}

void DlgUpdate::showEvent(QShowEvent *event)
{
    QDialog::showEvent(event);
    markNotesShown();
}

void DlgUpdate::markNotesShown()
{
    if (!isVisible() || release == nullptr || !updateOffered || shownNotesRelease == release->getName()) {
        return;
    }

    shownNotesRelease = release->getName();
    emit notesShown(release);
}

void DlgUpdate::fitToContent()
{
    // The notes-sized height floor would otherwise keep the empty area the notes view left behind.
    setMinimumHeight(0);
    layout()->activate();
    resize(width(), sizeHint().height());
    setMinimumHeight(height());
}

#ifdef WITH_GUI_TEST
void DlgUpdate::showReleaseForTest(bool needToUpdate, bool isCompatible)
{
    testDriven = true;
    testRelease = std::make_unique<TestRelease>();
    showRelease(testRelease.get(), needToUpdate, isCompatible);
}
#endif

void DlgUpdate::gotoDownloadPage()
{
    QDesktopServices::openUrl(SettingsCache::instance().getUpdateReleaseChannel()->getManualDownloadUrl());
}

void DlgUpdate::updateChannelInfo()
{
    channelInfoLabel->setText(SettingsCache::instance().getUpdateReleaseChannel()->getDescription());
}

void DlgUpdate::onChannelSelected(int index)
{
    if (index < 0 || index == SettingsCache::instance().getUpdateReleaseChannelIndex()) {
        updateChannelInfo();
        return;
    }

    SettingsCache::instance().updates().setUpdateReleaseChannelIndex(index);
    updateChannelInfo();

    // The release on screen belongs to the channel the user just left.
    release = nullptr;
    updateOffered = false;
    shownNotesRelease.clear();
    emit checkFinished(false, false, nullptr);
    beginUpdateCheck();
}

void DlgUpdate::beginUpdateCheck()
{
    stopActiveCheck();
    resetForCheck();

    activeChecker = new ClientUpdateChecker(this);
    connect(activeChecker, &ClientUpdateChecker::finishedCheck, this, &DlgUpdate::finishedUpdateCheck);
    connect(activeChecker, &ClientUpdateChecker::error, this, &DlgUpdate::updateCheckError);
    activeChecker->check();
}

void DlgUpdate::stopActiveCheck()
{
    // A check for the previous channel may still be in flight; it must not race the new one.
    if (activeChecker == nullptr) {
        return;
    }

    disconnect(activeChecker, nullptr, this, nullptr);
    activeChecker->deleteLater();
    activeChecker = nullptr;
}

void DlgUpdate::resetForCheck()
{
    // Clear the actions of the release that was on screen before a channel switch.
    setDownloading(false);
    setStatus({});
    compatible = false;
    actionButton->setVisible(false);
    closeButton->setDefault(true);

    titleLabel->setText(tr("Checking the %1 channel for updates").arg(localizedChannelName()));
    versionLabel->setText(tr("Current version: %1").arg(VERSION_STRING));
    headerIcon->setVisible(false);
    updateNotesLink->setVisible(false);
    notesView->setVisible(false);

    progress->setMinimum(0);
    progress->setMaximum(0);
    progress->setVisible(true);

    // With the notes view hidden, the layout has no item left to take the spare height and
    // spreads it into even gaps between the remaining rows. Drop the notes-sized frame for
    // the wait so the check is a compact card; showRelease() restores it.
    setMinimumHeight(0);
    layout()->activate();
    resize(width(), sizeHint().height());
}

#ifdef WITH_GUI_TEST
void DlgUpdate::showCheckingForTest()
{
    testDriven = true;
    stopActiveCheck();
    // Re-applies the wait card even if the constructor's live check already answered.
    resetForCheck();
}
#endif

void DlgUpdate::finishedUpdateCheck(bool needToUpdate, bool isCompatible, Release *newRelease)
{
#ifdef WITH_GUI_TEST
    // The constructor's live check can still finish while a canned release is on screen.
    if (testDriven) {
        return;
    }
#endif

    emit checkFinished(needToUpdate, isCompatible, newRelease);

    if (newRelease == nullptr) {
        progress->setVisible(false);
        setStatus(tr("Finished checking for updates."));
        return;
    }

    showRelease(newRelease, needToUpdate, isCompatible);
}

void DlgUpdate::showRelease(Release *newRelease, bool needToUpdate, bool isCompatible)
{
    // The check left a compact card behind; the notes need the taller frame back.
    setMinimumSize(UPDATE_DIALOG_MINIMUM_SIZE);
    resize(UPDATE_DIALOG_PREFERRED_SIZE);

    release = newRelease;
    updateOffered = needToUpdate;
    // Without SSL a download would fail after the user agreed to it; offer the download page
    // instead, like an incompatible platform.
    compatible = isCompatible && QSslSocket::supportsSsl();

    progress->setVisible(false);
    setDownloading(false);
    setStatus({});

    if (!needToUpdate) {
        titleLabel->setText(tr("Cockatrice is up to date"));
        versionLabel->setText(tr("You are running the latest version in the %1 channel (version %2).")
                                  .arg(localizedChannelName(), VERSION_STRING));
        headerIcon->setPixmap(upToDatePixmap);
        headerIcon->setVisible(true);
        updateNotesLink->setVisible(false);
        notesView->setVisible(false);
        actionButton->setVisible(false);
        closeButton->setDefault(true);
        fitToContent();
        return;
    }

    headerIcon->setPixmap(updateAvailablePixmap);
    headerIcon->setVisible(true);
    titleLabel->setText(tr("Update Available"));
    versionLabel->setText(tr("%1 (released %2, %3 channel)")
                              .arg(release->getName(),
                                   release->getPublishDate().toString(QLocale().dateFormat(QLocale::LongFormat)),
                                   localizedChannelName()));

    const QString curated = ReleaseNotes::curated(release->getChangelog());
    // Uncurated notes never fall back to the generated commit list in the body.
    notesView->setMarkdown(curated.isEmpty() ? tr("There are no release notes for this version.") : curated);
    notesView->setVisible(true);

    // The full-notes link stays in the fixed header, so it is readable without scrolling the body.
    updateNotesLink->setText(QStringLiteral("<a href=\"%1\">%2</a>")
                                 .arg(release->getDescriptionUrl().toHtmlEscaped(),
                                      tr("Read the full release notes on GitHub").toHtmlEscaped()));
    updateNotesLink->setVisible(true);

    // Report from showEvent(): a dialog built from the startup result is not on screen until
    // exec().
    markNotesShown();

    actionButton->setVisible(true);
    if (compatible) {
        actionButton->setText(tr("Download Update"));
        actionButton->setDefault(true);
        closeButton->setDefault(false);
    } else {
        actionButton->setText(tr("Open Download Page"));
        actionButton->setDefault(true);
        closeButton->setDefault(false);
        setStatus(QSslSocket::supportsSsl()
                      ? tr("Automatic updates are not available for this system. Download the new version from the "
                           "releases page instead.")
                      : tr("This build has no SSL support, so updates cannot be downloaded automatically. Download "
                           "the new version from the releases page instead."));
    }
}

void DlgUpdate::startDownload()
{
    if (!compatible || release == nullptr) {
        gotoDownloadPage();
        return;
    }

    setDownloading(true);
    progress->setMinimum(0);
    progress->setMaximum(0);
    setStatus(tr("Downloading update: %1").arg(release->getName()));
    uDownloader->beginDownload(release->getDownloadUrl());
}

void DlgUpdate::cancelDownload()
{
    if (!downloading) {
        return;
    }

    emit uDownloader->stopDownload();
    setDownloading(false);
    progress->setVisible(false);
    setStatus(tr("Download canceled."));
    if (compatible) {
        actionButton->setText(tr("Download Update"));
        actionButton->setVisible(true);
        actionButton->setDefault(true);
    }
}

void DlgUpdate::setDownloading(bool value)
{
    downloading = value;
    // Switching channels would leave the running download attached to a release that no
    // longer belongs to the shown channel.
    channelBox->setEnabled(!value);
    stopDownload->setVisible(value);
    progress->setVisible(value);
    if (value) {
        actionButton->setVisible(false);
        actionButton->setDefault(false);
        closeButton->setDefault(false);
    }
}

void DlgUpdate::setStatus(const QString &text)
{
    statusLabel->setText(text);
    statusLabel->setVisible(!text.isEmpty());
}

void DlgUpdate::warnInstallerIsWaiting()
{
    // Modeless on purpose: the installer asks the application to close exactly once (see
    // CloseMatchingApps in NSIS.template.in) and only polls afterwards, while Qt drops spontaneous
    // close events - a WM_CLOSE from the installer - for windows that are blocked by a modal
    // widget (QGuiApplicationPrivate::processCloseEvent). An application modal message box here
    // would therefore swallow the installer's one and only request for the rest of its wait.
    auto *notification = new QMessageBox(QMessageBox::Warning, tr("Update"),
                                         tr("The update installer is already running and waits about a "
                                            "minute for Cockatrice to close. Cockatrice is still busy, so "
                                            "save your work and close it before then. Otherwise the "
                                            "installer gives up and the update is cancelled."),
                                         QMessageBox::Ok, parentWidget());
    notification->setWindowModality(Qt::NonModal);
    notification->setAttribute(Qt::WA_DeleteOnClose);
    notification->show();
}

void DlgUpdate::updateCheckError(const QString &errorString)
{
#ifdef WITH_GUI_TEST
    if (testDriven) {
        return;
    }
#endif

    progress->setVisible(false);
    // Keep the headline in step with the status line; a failed check has nothing to download.
    titleLabel->setText(tr("Could not check for updates"));
    headerIcon->setVisible(false);
    updateNotesLink->setVisible(false);
    notesView->setVisible(false);
    actionButton->setVisible(false);
    closeButton->setDefault(true);
    setStatus(errorString);
    fitToContent();
}

void DlgUpdate::downloadError(const QString &errorString)
{
    setDownloading(false);
    progress->setVisible(false);
    setStatus(tr("Could not download the update: %1").arg(errorString));
    if (compatible) {
        actionButton->setText(tr("Download Update"));
        actionButton->setVisible(true);
        actionButton->setDefault(true);
    }
}

void DlgUpdate::downloadSuccessful(const QUrl &filepath)
{
    setDownloading(false);
    progress->setVisible(false);
    setStatus(tr("Installing..."));

    QString installerPath = filepath.toLocalFile();

    const QString overridePath = QDir(QFileInfo(installerPath).absolutePath()).filePath(UPDATE_INSTALLER_OVERRIDE);
    if (QFileInfo::exists(overridePath)) {
        qCInfo(DlgUpdateLog) << "Installing the update installer override instead of the download:" << overridePath;
        installerPath = overridePath;
    }

    QString appDir = QDir::toNativeSeparators(QCoreApplication::applicationDirPath());
    QProcess process;
    process.setProgram(installerPath);

    // NSIS needs the /D= argument to be an UNQUOTED string, even if it contains spaces. Qt likes to quote arguments if
    // they contain spaces, so we use the windows exclusive QProcess::setNativeArguments in the only case where this is
    // relevant, which preserves the argument unquoted.
    //
    // /PID= tells the installer which process to wait for before it replaces anything. We launch the installer first
    // and only quit afterwards, so it starts while this process is still alive and still has every Qt runtime DLL
    // mapped, and a mapped DLL cannot be deleted. Without the handle the installer can only poll for an image name and
    // guess, and a wrong guess is what leaves the update writing new executables next to runtime files of the previous
    // version, which fails on the next start with "The procedure entry point ... could not be located in the dynamic
    // link library
    // ...Qt6QuickWidgets.dll". /D= has to stay the last parameter, which is why it is last here too.
#ifdef Q_OS_WIN
    process.setNativeArguments(QString("/R /PID=%1 /D=%2").arg(QCoreApplication::applicationPid()).arg(appDir));
#else
    // Linux/macOS: normal argument passing (not relevant since they update differently.)
    process.setArguments({"/R", QString("/D=%1").arg(appDir)});
#endif

    // Try to open the installer. If it opens, quit Cockatrice
    if (process.startDetached()) {
        qCInfo(DlgUpdateLog) << "Opened update installer successfully - closing Cockatrice";
        // Close the main window synchronously so file locks are released before the NSIS installer
        // (already launched) starts replacing files. This also flushes settings and shuts down the
        // tabs, but only when the close is actually accepted: MainWindow may veto it for a running
        // card DB update, an open game, or an unsaved deck, and closeForUpdate() also reports a
        // close already in progress (reached from a nested event loop while a shutdown prompt is
        // up). Only quit when the shutdown really ran - otherwise keep running so the user can
        // resolve the blocker, and warn them that the installer only waits about a minute
        // before it gives up and cancels the update.
        if (auto *window = qobject_cast<MainWindow *>(parent())) {
            if (window->closeForUpdate()) {
                QTimer::singleShot(0, qApp, [] { QCoreApplication::exit(0); });
            } else {
                warnInstallerIsWaiting();
            }
        } else {
            // Not a MainWindow, so no faithful close can be requested - but the parent still gets
            // its close() call, which is what the code before this change did and lets it flush
            // settings and shut down its tabs. Leaving is then unconditional: the installer is
            // already running against a process that still holds locks on the files it replaces.
            if (auto *widget = parentWidget()) {
                widget->close();
            }
            QTimer::singleShot(0, qApp, [] { QCoreApplication::exit(0); });
        }
        close();
    } else {
        setStatus(tr("Cockatrice is unable to open the installer. Try to update manually by closing Cockatrice and "
                     "running the installer. Download location: %1")
                      .arg(filepath.toLocalFile()));
    }
}

void DlgUpdate::downloadProgressMade(qint64 bytesRead, qint64 totalBytes)
{
    if (totalBytes <= 0) {
        // Qt reports -1 when the server sends no content length; stay indeterminate.
        progress->setMaximum(0);
        return;
    }
    progress->setMaximum(static_cast<int>(totalBytes));
    progress->setValue(static_cast<int>(bytesRead));
}
