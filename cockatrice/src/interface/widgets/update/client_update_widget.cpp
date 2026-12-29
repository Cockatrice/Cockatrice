#include "client_update_widget.h"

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
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QLayout>
#include <QMessageBox>
#include <QObject>
#include <QProcess>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollBar>
#include <QShowEvent>
#include <QSignalBlocker>
#include <QSize>
#include <QSizePolicy>
#include <QSslSocket>
#include <QStringList>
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

/// Minimum height of the release notes area, restored after a download releases it.
static constexpr int NOTES_MINIMUM_HEIGHT = 240;

/// The unattended install hint only describes the Windows NSIS installer, so other builds never show it.
#ifdef Q_OS_WIN
static constexpr bool INSTALL_HINT_APPLIES = true;
#else
static constexpr bool INSTALL_HINT_APPLIES = false;
#endif

QString ClientUpdateWidget::localizedChannelName()
{
    return tr(SettingsCache::instance().getUpdateReleaseChannel()->getName().toUtf8());
}

#ifdef WITH_GUI_TEST
/**
 * A fixed release for the layout captures. The marker block is deliberately
 * longer than the notes view so the link above it can be shown without scrolling.
 */
struct ClientUpdateWidget::TestRelease : public Release
{
    TestRelease()
    {
        setName(QStringLiteral("v9.9.9-test"));
        setTagName(QStringLiteral("2030-01-01-Release-9.9.9"));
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

        struct CannedIntermediateRelease : Release
        {
            CannedIntermediateRelease(int patch, int day)
            {
                setName(QStringLiteral("v9.9.%1-test").arg(patch));
                setTagName(QStringLiteral("2029-12-0%1-Release-9.9.%2").arg(day).arg(patch));
                setPublishDate(QDate(2029, 12, day));
                setDescriptionUrl(
                    QStringLiteral("https://github.com/Cockatrice/Cockatrice/releases/tag/v9.9.%1-test").arg(patch));
                setChangelog(QStringLiteral("<!-- app-notes:start -->\n### Earlier test release 9.9.%1\n\n"
                                            "- Canned earlier note for the update dialog layout capture.\n"
                                            "<!-- app-notes:end -->\n")
                                 .arg(patch));
            }
        };

        QList<Release> intermediate;
        int day = 2;
        for (const int patch : {8, 7}) {
            intermediate.append(CannedIntermediateRelease(patch, day));
            --day;
        }
        setIntermediateReleases(intermediate);
    }
}; // struct ClientUpdateWidget::TestRelease
#endif

ClientUpdateWidget::~ClientUpdateWidget() = default;

ClientUpdateWidget::ClientUpdateWidget(QWidget *parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("clientUpdateCard"));

    headerIcon = new QLabel(this);
    headerIcon->setObjectName("updateHeaderIcon");
    checkForUpdatesPixmap = loadThemedIcon(QStringLiteral("icons/sync"), IconTint::primary())
                                .pixmap(QSize(32, 32), qApp->devicePixelRatio());
    updateAvailablePixmap = loadThemedIcon(QStringLiteral("icons/arrow_to_bottom"), IconTint::primary())
                                .pixmap(QSize(32, 32), qApp->devicePixelRatio());
    upToDatePixmap = loadThemedIcon(QStringLiteral("icons/ready_start"), AppColor::Positive)
                         .pixmap(QSize(32, 32), qApp->devicePixelRatio());
    updateErrorPixmap = loadThemedIcon(QStringLiteral("icons/clearsearch"), AppColor::NegativeStrong)
                            .pixmap(QSize(32, 32), qApp->devicePixelRatio());
    headerIcon->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    // Hidden until a check, an offered update, the up-to-date result or a check error shows a glyph.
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

    intermediateNotesLink = new QLabel(this);
    intermediateNotesLink->setObjectName("updateIntermediateNotesLink");
    intermediateNotesLink->setTextFormat(Qt::RichText);
    intermediateNotesLink->setOpenExternalLinks(false);
    intermediateNotesLink->setTextInteractionFlags(Qt::TextBrowserInteraction);
    intermediateNotesLink->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    intermediateNotesLink->setWordWrap(true);
    intermediateNotesLink->setVisible(false);
    connect(intermediateNotesLink, &QLabel::linkActivated, this, &ClientUpdateWidget::toggleIntermediateNotes);

    // Switching channels starts a fresh check without leaving the card.
    channelBox = new QComboBox(this);
    channelBox->setObjectName("updateChannelBox");
    connect(channelBox, qOverload<int>(&QComboBox::currentIndexChanged), this, &ClientUpdateWidget::onChannelSelected);

    channelLabel = new QLabel(this);
    channelLabel->setObjectName("updateChannelLabel");

    channelInfoLabel = new QLabel(this);
    channelInfoLabel->setObjectName("updateChannelInfoLabel");
    channelInfoLabel->setWordWrap(true);

    statusLabel = new QLabel(this);
    statusLabel->setObjectName("updateStatusLabel");
    statusLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    statusLabel->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    statusLabel->setWordWrap(true);

    notesView = new QTextBrowser(this);
    notesView->setObjectName("updateNotesView");
    notesView->setOpenExternalLinks(true);
    notesView->setMinimumHeight(NOTES_MINIMUM_HEIGHT);
    notesView->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    progress = new QProgressBar(this);
    progress->setObjectName("updateProgress");
    progress->setVisible(false);

    actionButton = new QPushButton(this);
    actionButton->setObjectName("updateDownloadButton");
    stopDownload = new QPushButton(tr("Cancel Download"), this);
    stopDownload->setObjectName("updateCancelDownloadButton");

    installHintLabel = new QLabel(this);
    installHintLabel->setObjectName("installHintLabel");
    installHintLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    installHintLabel->setWordWrap(true);
    installHintLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    installHintLabel->setVisible(false);

    buttonBox = new QDialogButtonBox(this);

    // ActionRole, not AcceptRole: a download starts inside the card and must not dismiss a host.
    buttonBox->addButton(actionButton, QDialogButtonBox::ActionRole);
    buttonBox->addButton(stopDownload, QDialogButtonBox::ActionRole);
    // addButton() shows a button, so hide the action buttons again; showRelease() and
    // setDownloading() toggle them.
    actionButton->setVisible(false);
    stopDownload->setVisible(false);

    connect(actionButton, &QPushButton::clicked, this, &ClientUpdateWidget::startDownload);
    connect(stopDownload, &QPushButton::clicked, this, &ClientUpdateWidget::cancelDownload);

    auto *headerText = QtUtils::makeLayout<QVBoxLayout>(nullptr, 4);
    headerText->addWidget(titleLabel);
    headerText->addWidget(versionLabel);
    headerText->addWidget(updateNotesLink);
    headerText->addWidget(intermediateNotesLink);

    auto *header = QtUtils::makeLayout<QHBoxLayout>(nullptr, 12);
    header->addWidget(headerIcon, 0, Qt::AlignTop);
    header->addLayout(headerText, 1);

    auto *channelRow = QtUtils::makeLayout<QHBoxLayout>(nullptr, 8);
    channelRow->addWidget(channelLabel);
    channelRow->addWidget(channelBox);
    channelRow->addStretch();

    auto *layout = QtUtils::makeLayout<QVBoxLayout>(this, 12, 8);
    layout->addLayout(header);
    layout->addLayout(channelRow);
    layout->addWidget(channelInfoLabel);
    layout->addWidget(notesView, 1);
    layout->addWidget(statusLabel);
    layout->addWidget(progress);

    auto *actions = QtUtils::makeLayout<QHBoxLayout>(nullptr, 8);
    actions->addWidget(installHintLabel, 1);
    actions->addWidget(buttonBox);
    layout->addLayout(actions);

    // Initialize the checker and downloader class
    uDownloader = new UpdateDownloader(this);
    connect(uDownloader, &UpdateDownloader::downloadSuccessful, this, &ClientUpdateWidget::downloadSuccessful);
    connect(uDownloader, &UpdateDownloader::progressMade, this, &ClientUpdateWidget::downloadProgressMade);
    connect(uDownloader, &UpdateDownloader::error, this, &ClientUpdateWidget::downloadError);

    retranslateUi();
}

void ClientUpdateWidget::setDialogCloseButton(QPushButton *button)
{
    if (button == nullptr) {
        return;
    }

    dialogCloseButton = button;
    buttonBox->addButton(button, QDialogButtonBox::RejectRole);
}

bool ClientUpdateWidget::isShowingRelease(const Release *release) const
{
    return release != nullptr && this->release == release && updateOffered;
}

void ClientUpdateWidget::setInstallerHost(QWidget *host)
{
    installerHost = host;
}

void ClientUpdateWidget::retranslateUi()
{
    channelLabel->setText(tr("Update channel:"));
    stopDownload->setText(tr("Cancel Download"));
    installHintLabel->setText(tr("Installation will complete unattended in the background"));
    if (actionButton->isVisible()) {
        actionButton->setText(compatible ? tr("Install Update") : tr("Open Download Page"));
    }

    const QSignalBlocker blocker(channelBox);
    const int selected = SettingsCache::instance().getUpdateReleaseChannelIndex();
    channelBox->clear();
    for (const ReleaseChannel *channel : SettingsCache::instance().getUpdateReleaseChannels()) {
        channelBox->addItem(tr(channel->getName().toUtf8()));
    }
    channelBox->setCurrentIndex(selected);
    updateChannelInfo();
    updateIntermediateNotesLink();
}

void ClientUpdateWidget::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    markNotesShown();
}

void ClientUpdateWidget::markNotesShown()
{
    if (!isVisible() || release == nullptr || !updateOffered || shownNotesRelease == release->getName()) {
        return;
    }

    shownNotesRelease = release->getName();
    emit notesShown(release);
}

void ClientUpdateWidget::showRelease(Release *newRelease, bool needToUpdate, bool isCompatible)
{
    release = newRelease;
    updateOffered = needToUpdate;
    // Without SSL a download would fail after the user agreed to it; offer the download page
    // instead, like an incompatible platform.
    compatible = isCompatible && QSslSocket::supportsSsl();

    progress->setVisible(false);
    setDownloading(false);
    setStatus({});
    showingIntermediateNotes = false;

    if (!needToUpdate) {
        titleLabel->setText(tr("Cockatrice is up to date"));
        versionLabel->setText(tr("You are running the latest version in the %1 channel (version %2).")
                                  .arg(localizedChannelName(), VERSION_STRING));
        headerIcon->setPixmap(upToDatePixmap);
        headerIcon->setVisible(true);
        updateNotesLink->setVisible(false);
        intermediateNotesLink->setVisible(false);
        notesView->setVisible(false);
        actionButton->setVisible(false);
        installHintLabel->setVisible(false);
        if (dialogCloseButton != nullptr) {
            dialogCloseButton->setDefault(true);
        }
        emit contentShrunk();
        return;
    }

    headerIcon->setPixmap(updateAvailablePixmap);
    headerIcon->setVisible(true);
    titleLabel->setText(tr("Update Available"));
    versionLabel->setText(
        tr("%1 (released on %2, %3 channel)")
            .arg(release->getName(), release->getPublishDate().toString(Qt::ISODate), localizedChannelName()));

    // The full-notes link stays in the fixed header, so it is readable without scrolling the body.
    updateNotesLink->setText(QStringLiteral("<a href=\"%1\">%2</a>")
                                 .arg(release->getDescriptionUrl().toHtmlEscaped(),
                                      tr("Read the complete release notes on GitHub").toHtmlEscaped()));
    showLatestReleaseNotes();
    notesView->setVisible(true);

    actionButton->setVisible(true);
    if (compatible) {
        actionButton->setText(tr("Install Update"));
        actionButton->setDefault(true);
        if (dialogCloseButton != nullptr) {
            dialogCloseButton->setDefault(false);
        }
        installHintLabel->setVisible(INSTALL_HINT_APPLIES);
    } else {
        actionButton->setText(tr("Open Download Page"));
        actionButton->setDefault(true);
        if (dialogCloseButton != nullptr) {
            dialogCloseButton->setDefault(false);
        }
        installHintLabel->setVisible(false);
        setStatus(QSslSocket::supportsSsl()
                      ? tr("Automatic updates are not available for this system. Download the new version from the "
                           "releases page instead.")
                      : tr("This build has no SSL support, so updates cannot be downloaded automatically. Download "
                           "the new version from the releases page instead."));
    }

    markNotesShown();
    emit releaseShown();
}

void ClientUpdateWidget::setNotesMarkdown(const QString &markdown)
{
    notesView->setMarkdown(markdown);
    notesView->verticalScrollBar()->setValue(0);
}

void ClientUpdateWidget::showLatestReleaseNotes()
{
    if (release == nullptr) {
        return;
    }

    showingIntermediateNotes = false;
    const QString curated = ReleaseNotes::curated(release->getChangelog());
    // Uncurated notes never fall back to the generated commit list in the body.
    setNotesMarkdown(curated.isEmpty() ? tr("There are no changes highlighted for this version") : curated);
    updateNotesLink->setVisible(true);
    updateIntermediateNotesLink();
}

QString ClientUpdateWidget::intermediateNotesMarkdown() const
{
    if (release == nullptr) {
        return {};
    }

    QStringList sections;
    for (const Release &intermediate : release->getIntermediateReleases()) {
        QString section = QStringLiteral("## %1").arg(intermediate.getName());
        if (intermediate.getPublishDate().isValid()) {
            section += QStringLiteral("\n\n%1").arg(
                tr("*Released on %1*").arg(intermediate.getPublishDate().toString(Qt::ISODate)));
        }

        const QString curated = ReleaseNotes::curated(intermediate.getChangelog());
        section += QStringLiteral("\n\n");
        section += curated.isEmpty() ? tr("There are no changes highlighted for this version") : curated;

        if (!intermediate.getDescriptionUrl().isEmpty()) {
            section += QStringLiteral("\n\n[%1](%2)")
                           .arg(tr("Read the complete release notes on GitHub"), intermediate.getDescriptionUrl());
        }
        sections.append(section);
    }
    return sections.join(QStringLiteral("\n\n---\n\n"));
}

void ClientUpdateWidget::showIntermediateNotes()
{
    if (release == nullptr || release->getIntermediateReleases().isEmpty()) {
        return;
    }

    showingIntermediateNotes = true;
    setNotesMarkdown(intermediateNotesMarkdown());
    // The header link points at the latest release's page; the earlier sections carry their own links.
    updateNotesLink->setVisible(false);
    updateIntermediateNotesLink();
}

void ClientUpdateWidget::updateIntermediateNotesLink()
{
    if (release == nullptr || !updateOffered || release->getIntermediateReleases().isEmpty()) {
        intermediateNotesLink->setVisible(false);
        return;
    }

    const int count = static_cast<int>(release->getIntermediateReleases().size());
    QString label;
    if (showingIntermediateNotes) {
        label = tr("Back to the latest release");
    } else if (count == 1) {
        label = tr("Show 1 more release since your version");
    } else {
        label = tr("Show %1 more releases since your version").arg(count);
    }
    intermediateNotesLink->setText(QStringLiteral("<a href=\"toggle\">%1</a>").arg(label.toHtmlEscaped()));
    intermediateNotesLink->setVisible(true);
}

void ClientUpdateWidget::toggleIntermediateNotes()
{
    if (showingIntermediateNotes) {
        showLatestReleaseNotes();
    } else {
        showIntermediateNotes();
    }
}

void ClientUpdateWidget::onChannelSelected(int index)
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
    // Start the check before clearing the release on the host: the host hides its popup when
    // nothing is pending, and a hidden popup must not be what the user sees the check in.
    beginCheck();
    emit checkFinished(false, false, nullptr);
}

void ClientUpdateWidget::beginCheck()
{
    stopActiveCheck();
    resetForCheck();

    activeChecker = new ClientUpdateChecker(this);
    connect(activeChecker, &ClientUpdateChecker::finishedCheck, this, &ClientUpdateWidget::finishedUpdateCheck);
    connect(activeChecker, &ClientUpdateChecker::error, this, &ClientUpdateWidget::updateCheckError);
    activeChecker->check();
}

void ClientUpdateWidget::stopActiveCheck()
{
    // A check for the previous channel may still be in flight; it must not race the new one.
    if (activeChecker == nullptr) {
        return;
    }

    disconnect(activeChecker, nullptr, this, nullptr);
    activeChecker->deleteLater();
    activeChecker = nullptr;
}

void ClientUpdateWidget::resetForCheck()
{
    // Clear the actions of the release that was on screen before a channel switch.
    setDownloading(false);
    setStatus({});
    compatible = false;
    actionButton->setVisible(false);
    installHintLabel->setVisible(false);
    if (dialogCloseButton != nullptr) {
        dialogCloseButton->setDefault(true);
    }

    titleLabel->setText(tr("Checking the %1 channel for updates...").arg(localizedChannelName()));
    versionLabel->setText(tr("Current version: %1").arg(VERSION_STRING));
    headerIcon->setPixmap(checkForUpdatesPixmap);
    headerIcon->setVisible(true);
    showingIntermediateNotes = false;
    updateNotesLink->setVisible(false);
    intermediateNotesLink->setVisible(false);
    notesView->setVisible(false);

    progress->setMinimum(0);
    progress->setMaximum(0);
    progress->setVisible(true);

    emit checkStarted();
}

#ifdef WITH_GUI_TEST
void ClientUpdateWidget::showReleaseForTest(bool needToUpdate, bool isCompatible)
{
    testDriven = true;
    testRelease = std::make_unique<TestRelease>();
    showRelease(testRelease.get(), needToUpdate, isCompatible);
}

void ClientUpdateWidget::showCheckingForTest()
{
    testDriven = true;
    stopActiveCheck();
    // Re-applies the wait card even if the constructor's live check already answered.
    resetForCheck();
}
#endif

void ClientUpdateWidget::finishedUpdateCheck(bool needToUpdate, bool isCompatible, Release *newRelease)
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
        setStatus(tr("Finished checking for updates"));
        emit contentShrunk();
        emit checkEnded();
        return;
    }

    showRelease(newRelease, needToUpdate, isCompatible);
    emit checkEnded();
}

void ClientUpdateWidget::gotoDownloadPage()
{
    QDesktopServices::openUrl(SettingsCache::instance().getUpdateReleaseChannel()->getManualDownloadUrl());
}

void ClientUpdateWidget::updateChannelInfo()
{
    channelInfoLabel->setText(SettingsCache::instance().getUpdateReleaseChannel()->getDescription());
}

void ClientUpdateWidget::startDownload()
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

void ClientUpdateWidget::cancelDownload()
{
    if (!downloading) {
        return;
    }

    emit uDownloader->stopDownload();
    setDownloading(false);
    progress->setVisible(false);
    setStatus(tr("Download canceled"));
    if (compatible) {
        actionButton->setText(tr("Install Update"));
        actionButton->setVisible(true);
        actionButton->setDefault(true);
    }
}

void ClientUpdateWidget::setDownloading(bool value)
{
    const bool changed = downloading != value;
    downloading = value;
    // Switching channels would leave the running download attached to a release that no
    // longer belongs to the shown channel.
    channelBox->setEnabled(!value);
    stopDownload->setVisible(value);
    progress->setVisible(value);
    if (value) {
        // Shrink the notes area so the progress bar fits in the height the card already has.
        notesView->setMinimumHeight(0);
        actionButton->setVisible(false);
        actionButton->setDefault(false);
        if (dialogCloseButton != nullptr) {
            dialogCloseButton->setDefault(false);
        }
    } else {
        notesView->setMinimumHeight(NOTES_MINIMUM_HEIGHT);
    }
    if (changed) {
        emit downloadingChanged(value);
    }
}

void ClientUpdateWidget::setStatus(const QString &text)
{
    statusLabel->setText(text);
    statusLabel->setVisible(!text.isEmpty());
}

void ClientUpdateWidget::warnInstallerIsWaiting()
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
                                         QMessageBox::Ok, window());
    notification->setWindowModality(Qt::NonModal);
    notification->setAttribute(Qt::WA_DeleteOnClose);
    notification->show();
}

void ClientUpdateWidget::updateCheckError(const QString &errorString)
{
#ifdef WITH_GUI_TEST
    if (testDriven) {
        return;
    }
#endif

    progress->setVisible(false);
    // Keep the headline in step with the status line; a failed check has nothing to download.
    titleLabel->setText(tr("Could not check for updates"));
    headerIcon->setPixmap(updateErrorPixmap);
    headerIcon->setVisible(true);
    showingIntermediateNotes = false;
    updateNotesLink->setVisible(false);
    intermediateNotesLink->setVisible(false);
    notesView->setVisible(false);
    actionButton->setVisible(false);
    installHintLabel->setVisible(false);
    if (dialogCloseButton != nullptr) {
        dialogCloseButton->setDefault(true);
    }
    setStatus(errorString);
    emit contentShrunk();
    emit checkEnded();
}

void ClientUpdateWidget::downloadError(const QString &errorString)
{
    setDownloading(false);
    progress->setVisible(false);
    setStatus(tr("Could not download the update: %1").arg(errorString));
    if (compatible) {
        actionButton->setText(tr("Install Update"));
        actionButton->setVisible(true);
        actionButton->setDefault(true);
    }
}

void ClientUpdateWidget::downloadSuccessful(const QUrl &filepath)
{
    setDownloading(false);
    progress->setVisible(false);
    setStatus(tr("Installing..."));

    QString installerPath = filepath.toLocalFile();

    const QString overridePath = QDir(QFileInfo(installerPath).absolutePath()).filePath(UPDATE_INSTALLER_OVERRIDE);
    if (QFileInfo::exists(overridePath)) {
        qCInfo(ClientUpdateLog) << "Installing the update installer override instead of the download:" << overridePath;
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
        qCInfo(ClientUpdateLog) << "Opened update installer successfully - closing Cockatrice";
        // The download is done even if the close that follows is vetoed, so the glyph can say so.
        emit downloadCompleted();

        // Close the main window synchronously so file locks are released before the NSIS installer
        // (already launched) starts replacing files. This also flushes settings and shuts down the
        // tabs, but only when the close is actually accepted: MainWindow may veto it for a running
        // card DB update, an open game, or an unsaved deck, and closeForUpdate() also reports a
        // close already in progress (reached from a nested event loop while a shutdown prompt is
        // up). Only quit when the shutdown really ran - otherwise keep running so the user can
        // resolve the blocker, and warn them that the installer only waits about a minute
        // before it gives up and cancels the update.
        QWidget *host = hostingWindow();
        if (auto *window = qobject_cast<MainWindow *>(host)) {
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
            if (host != nullptr) {
                host->close();
            }
            QTimer::singleShot(0, qApp, [] { QCoreApplication::exit(0); });
        }
    } else {
        setStatus(tr("Cockatrice is unable to open the installer. Try to update manually by closing Cockatrice and "
                     "running the installer. Download location: %1")
                      .arg(filepath.toLocalFile()));
    }
}

QWidget *ClientUpdateWidget::hostingWindow() const
{
    if (installerHost != nullptr) {
        return installerHost;
    }

    // The nearest MainWindow can accept the installer hand-off.
    for (QWidget *widget = parentWidget(); widget != nullptr; widget = widget->parentWidget()) {
        if (qobject_cast<MainWindow *>(widget) != nullptr) {
            return widget;
        }
    }
    return window();
}

void ClientUpdateWidget::downloadProgressMade(qint64 bytesRead, qint64 totalBytes)
{
    if (totalBytes <= 0) {
        // Qt reports -1 when the server sends no content length; stay indeterminate.
        progress->setMaximum(0);
        return;
    }
    progress->setMaximum(static_cast<int>(totalBytes));
    progress->setValue(static_cast<int>(bytesRead));
}
