#include "card_sources_settings_page.h"

#include "../../../client/settings/cache_settings.h"
#include "../../theme_icon.h"
#include "../dialogs/path_safety_warning.h"
#include "settings_ui_helpers.h"
#include "update/card_spoiler/spoiler_background_updater.h"

#include <QAbstractItemModel>
#include <QAbstractItemView>
#include <QAction>
#include <QCoreApplication>
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHash>
#include <QInputDialog>
#include <QLineEdit>
#include <QList>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QSet>
#include <QSizePolicy>
#include <QStringList>
#include <QStringLiteral>
#include <QToolBar>
#include <QUrl>
#include <QVBoxLayout>
#include <QVariant>
#include <libcockatrice/settings/download_settings.h>
#include <libcockatrice/settings/paths_settings.h>
#include <libcockatrice/settings/personal_settings.h>
#include <libcockatrice/utility/macros.h>
#include <qlogging.h>
#include <qnamespace.h>

CardSourcesSettingsPage::CardSourcesSettingsPage()
{
    picDownloadCheckBox.setChecked(SettingsCache::instance().downloads().getPicDownload());
    connect(&picDownloadCheckBox, &QCheckBox::QT_STATE_CHANGED, &SettingsCache::instance().downloads(),
            &DownloadSettings::setPicDownload);

    urlLinkLabel.setTextInteractionFlags(Qt::LinksAccessibleByMouse);
    urlLinkLabel.setOpenExternalLinks(true);

    connect(&resetDownloadURLs, &QPushButton::clicked, this,
            &CardSourcesSettingsPage::resetDownloadedURLsButtonClicked);

    auto *lpGeneralGrid = new QGridLayout;
    auto *lpSpoilerGrid = new QGridLayout;

    mcDownloadSpoilersCheckBox.setChecked(SettingsCache::instance().downloads().getDownloadSpoilersStatus());

    mpSpoilerSavePathLineEdit = new QLineEdit(SettingsCache::instance().getSpoilerCardDatabasePath());
    mpSpoilerSavePathLineEdit->setReadOnly(true);
    mpSpoilerPathButton = new QPushButton("...");
    connect(mpSpoilerPathButton, &QPushButton::clicked, this, &CardSourcesSettingsPage::spoilerPathButtonClicked);

    updateNowButton = new QPushButton;
    updateNowButton->setMinimumWidth(150);
    connect(updateNowButton, &QPushButton::clicked, this, &CardSourcesSettingsPage::updateSpoilers);

    // Update the GUI depending on if the box is ticked or not
    setSpoilersEnabled(mcDownloadSpoilersCheckBox.isChecked());

    urlList = new QListWidget;
    urlList->setSelectionMode(QAbstractItemView::SingleSelection);
    urlList->setAlternatingRowColors(true);
    urlList->setDragEnabled(true);
    urlList->setDragDropMode(QAbstractItemView::InternalMove);
    connect(urlList->model(), &QAbstractItemModel::rowsMoved, this, &CardSourcesSettingsPage::urlListChanged);

    for (const QString &url : SettingsCache::instance().downloads().getAllURLs()) {
        addUrlItem(url);
    }

    aAdd = new QAction(this);
    aAdd->setIcon(loadThemedIcon(QStringLiteral("icons/increment"), AppColor::Positive, IconStyle::Sticker));
    connect(aAdd, &QAction::triggered, this, &CardSourcesSettingsPage::actAddURL);

    aEdit = new QAction(this);
    aEdit->setIcon(loadThemedIcon(QStringLiteral("icons/pencil")));
    connect(aEdit, &QAction::triggered, this, &CardSourcesSettingsPage::actEditURL);

    aRemove = new QAction(this);
    aRemove->setIcon(loadThemedIcon(QStringLiteral("icons/decrement"), AppColor::Negative, IconStyle::Sticker));
    connect(aRemove, &QAction::triggered, this, &CardSourcesSettingsPage::actRemoveURL);

    aRateLimit = new QAction(this);
    aRateLimit->setIcon(loadThemedIcon(QStringLiteral("icons/settings")));
    connect(aRateLimit, &QAction::triggered, this, &CardSourcesSettingsPage::actAdjustRateLimit);

    auto *urlToolBar = new QToolBar;
    urlToolBar->setOrientation(Qt::Vertical);
    urlToolBar->addAction(aAdd);
    urlToolBar->addAction(aRemove);
    urlToolBar->addAction(aEdit);
    urlToolBar->addAction(aRateLimit);
    urlToolBar->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::MinimumExpanding);

    auto *urlListLayout = new QHBoxLayout;
    urlListLayout->addWidget(urlToolBar);
    urlListLayout->addWidget(urlList);

    // Top Layout
    lpGeneralGrid->addWidget(&picDownloadCheckBox, 0, 0);
    lpGeneralGrid->addWidget(&resetDownloadURLs, 0, 1);
    lpGeneralGrid->addLayout(urlListLayout, 1, 0, 1, 2);
    lpGeneralGrid->addWidget(&urlLinkLabel, 4, 0);

    // Spoiler Layout
    lpSpoilerGrid->addWidget(&mcDownloadSpoilersCheckBox, 0, 0);
    lpSpoilerGrid->addWidget(&mcSpoilerSaveLabel, 1, 0);
    lpSpoilerGrid->addWidget(mpSpoilerSavePathLineEdit, 1, 1);
    lpSpoilerGrid->addWidget(mpSpoilerPathButton, 1, 2);
    lpSpoilerGrid->addWidget(&lastUpdatedLabel, 2, 0);
    lpSpoilerGrid->addWidget(updateNowButton, 2, 1);
    lpSpoilerGrid->addWidget(&infoOnSpoilersLabel, 3, 0, 1, 3, Qt::AlignTop);
    infoOnSpoilersLabel.setWordWrap(true);

    // On a change to the checkbox, hide/un-hide the other fields
    connect(&mcDownloadSpoilersCheckBox, &QCheckBox::toggled, &SettingsCache::instance().downloads(),
            &DownloadSettings::setDownloadSpoilerStatus);
    connect(&mcDownloadSpoilersCheckBox, &QCheckBox::toggled, this, &CardSourcesSettingsPage::setSpoilersEnabled);

    // The updater is application-owned and outlives this page, so a Settings page
    // reopened mid-update must observe the operation that is still running.
    if (auto *runningUpdater = SpoilerBackgroundUpdater::current()) {
        observeSpoilerUpdater(runningUpdater);
    }

    mpGeneralGroupBox = new QGroupBox;
    mpGeneralGroupBox->setLayout(lpGeneralGrid);

    mpSpoilerGroupBox = new QGroupBox;
    mpSpoilerGroupBox->setLayout(lpSpoilerGrid);

    auto *lpMainLayout = new QVBoxLayout;
    lpMainLayout->addWidget(mpGeneralGroupBox);
    lpMainLayout->addWidget(mpSpoilerGroupBox);

    setLayout(lpMainLayout);

    connect(&SettingsCache::instance().personal(), &PersonalSettings::langChanged, this,
            &CardSourcesSettingsPage::retranslateUi);
    retranslateUi();
}

void CardSourcesSettingsPage::resetDownloadedURLsButtonClicked()
{
    SettingsCache::instance().downloads().resetToDefaultURLs();
    urlList->clear();
    for (const QString &url : SettingsCache::instance().downloads().getAllURLs()) {
        addUrlItem(url);
    }
    QMessageBox::information(this, QCoreApplication::translate("DeckEditorSettingsPage", "Success"),
                             QCoreApplication::translate("DeckEditorSettingsPage", "Download URLs have been reset."));
}

void CardSourcesSettingsPage::actAddURL()
{
    bool ok;
    QString msg = QInputDialog::getText(this, QCoreApplication::translate("DeckEditorSettingsPage", "Add URL"),
                                        QCoreApplication::translate("DeckEditorSettingsPage", "URL:"),
                                        QLineEdit::Normal, QString(), &ok);
    if (ok) {
        addUrlItem(msg);
        storeSettings();
    }
}

void CardSourcesSettingsPage::actRemoveURL()
{
    if (urlList->currentItem() != nullptr) {
        delete urlList->takeItem(urlList->currentRow());
        storeSettings();
    }
}

void CardSourcesSettingsPage::actEditURL()
{
    QListWidgetItem *item = urlList->currentItem();
    if (item) {
        const QString oldText = urlForItem(item);
        bool ok;
        QString msg = QInputDialog::getText(this, QCoreApplication::translate("DeckEditorSettingsPage", "Edit URL"),
                                            QCoreApplication::translate("DeckEditorSettingsPage", "URL:"),
                                            QLineEdit::Normal, oldText, &ok);
        if (ok) {
            item->setData(Qt::UserRole, msg);
            item->setText(urlLabel(msg));
            storeSettings();
        }
    }
}

void CardSourcesSettingsPage::storeSettings()
{
    qInfo() << "URL Priority Reset";

    QStringList downloadUrls;
    for (int i = 0; i < urlList->count(); i++) {
        const QString url = urlForItem(urlList->item(i));
        qInfo() << "Priority" << i << ":" << url;
        downloadUrls << url;
    }
    SettingsCache::instance().downloads().setDownloadUrls(downloadUrls);

    // Drop per-host limits whose host is no longer referenced by any configured URL, so removing
    // a URL doesn't leave a stale throttle behind that reactivates if the host is re-added.
    QSet<QString> usedHosts;
    for (const QString &url : downloadUrls) {
        const QString host = QUrl(url).host();
        if (!host.isEmpty()) {
            usedHosts.insert(host);
        }
    }
    QHash<QString, int> limits = SettingsCache::instance().downloads().getHostRequestLimits();
    bool limitsChanged = false;
    for (auto it = limits.begin(); it != limits.end();) {
        // Prune only limits for hosts that are neither referenced by a configured URL nor carry a
        // developer cap. Capped hosts are often redirect targets (e.g. api.scryfall.com redirects
        // to cards.scryfall.io) that never appear in the URL list, yet they are exactly the hosts
        // the throttle applies to, so dropping them when a URL is removed would silently re-enable
        // free-running traffic to a rate-sensitive server.
        if (!usedHosts.contains(it.key()) && !DownloadSettings::getDeveloperHostCaps().contains(it.key())) {
            it = limits.erase(it);
            limitsChanged = true;
        } else {
            ++it;
        }
    }
    if (limitsChanged) {
        SettingsCache::instance().downloads().setHostRequestLimits(limits);
    }

    refreshUrlItems();
}

QListWidgetItem *CardSourcesSettingsPage::addUrlItem(const QString &url)
{
    auto *item = new QListWidgetItem(urlLabel(url));
    item->setData(Qt::UserRole, url);
    urlList->addItem(item);
    return item;
}

QString CardSourcesSettingsPage::urlForItem(const QListWidgetItem *item) const
{
    return item->data(Qt::UserRole).toString();
}

QString CardSourcesSettingsPage::urlLabel(const QString &url) const
{
    const QString host = QUrl(url).host();
    if (host.isEmpty()) {
        return url;
    }

    const QHash<QString, int> limits = SettingsCache::instance().downloads().getHostRequestLimits();
    const int devCap =
        DownloadSettings::getDeveloperHostCaps().value(host, DownloadSettings::DEFAULT_HOST_REQUEST_LIMIT);
    if (devCap == DownloadSettings::UNLIMITED_HOST_QUOTA && !limits.contains(host)) {
        return QCoreApplication::translate("DeckEditorSettingsPage", "%1  (unlimited)").arg(url);
    }

    const int requested = limits.value(
        host, devCap == DownloadSettings::UNLIMITED_HOST_QUOTA ? DownloadSettings::DEFAULT_HOST_REQUEST_LIMIT : devCap);
    const int effective = SettingsCache::instance().downloads().clampHostRequestLimit(host, requested);
    return QCoreApplication::translate("DeckEditorSettingsPage", "%1  (%2/s)").arg(url).arg(effective);
}

void CardSourcesSettingsPage::refreshUrlItems()
{
    for (int i = 0; i < urlList->count(); ++i) {
        QListWidgetItem *item = urlList->item(i);
        item->setText(urlLabel(urlForItem(item)));
    }
}

void CardSourcesSettingsPage::actAdjustRateLimit()
{
    if (urlList->currentItem() == nullptr) {
        QMessageBox::information(
            this, QCoreApplication::translate("DeckEditorSettingsPage", "Adjust Rate Limit"),
            QCoreApplication::translate("DeckEditorSettingsPage", "Select a URL in the list first."));
        return;
    }

    const QString host = QUrl(urlForItem(urlList->currentItem())).host();
    if (host.isEmpty()) {
        QMessageBox::information(
            this, QCoreApplication::translate("DeckEditorSettingsPage", "Adjust Rate Limit"),
            QCoreApplication::translate("DeckEditorSettingsPage", "The selected URL does not have a valid host."));
        return;
    }

    const QHash<QString, int> &devCaps = DownloadSettings::getDeveloperHostCaps();
    const QHash<QString, int> currentLimits = SettingsCache::instance().downloads().getHostRequestLimits();
    const int devCap = devCaps.value(host, DownloadSettings::DEFAULT_HOST_REQUEST_LIMIT);
    const bool unlocked = devCap == DownloadSettings::UNLIMITED_HOST_QUOTA;

    bool ok = false;
    int minimum;
    int maximum;
    int defaultValue;
    QString prompt;
    if (unlocked) {
        minimum = 0; // 0 means "unlimited"
        maximum = DownloadSettings::UNLOCKED_HOST_LIMIT_MAX;
        defaultValue = currentLimits.value(host, 0);
        prompt = QCoreApplication::translate("DeckEditorSettingsPage",
                                             "Requests per second (0 = unlimited, fastest; up to %1):")
                     .arg(maximum);
    } else {
        minimum = DownloadSettings::MIN_HOST_REQUEST_LIMIT;
        maximum = devCap;
        defaultValue = currentLimits.value(host, devCap);
        prompt = QCoreApplication::translate("DeckEditorSettingsPage", "Requests per second (developer maximum is %1):")
                     .arg(maximum);
    }

    const int value = QInputDialog::getInt(
        this, QCoreApplication::translate("DeckEditorSettingsPage", "Adjust Rate Limit for %1").arg(host), prompt,
        defaultValue, minimum, maximum, 1, &ok);
    if (!ok) {
        return;
    }

    QHash<QString, int> limits = currentLimits;
    if (unlocked ? value == 0 : value == devCap) {
        limits.remove(host);
    } else {
        limits.insert(host, value);
    }
    SettingsCache::instance().downloads().setHostRequestLimits(limits);
    refreshUrlItems();
}

void CardSourcesSettingsPage::urlListChanged(const QModelIndex &, int, int, const QModelIndex &, int)
{
    storeSettings();
}

void CardSourcesSettingsPage::updateSpoilers()
{
    if (spoilerUpdater) {
        return;
    }
    // Application ownership lets either operation finish after settings closes.
    // When disabled, the same button retries file removal and the local reload.
    SpoilerBackgroundUpdater *sbu;
    if (SettingsCache::instance().downloads().getDownloadSpoilersStatus()) {
        sbu = new SpoilerBackgroundUpdater(QCoreApplication::instance(), true);
        // Only an updater this page creates is retired by deleteLater: observation
        // may attach to the stack-allocated launch updater, which must not be deleted.
        connect(sbu, &SpoilerBackgroundUpdater::spoilerCheckerDone, sbu, &QObject::deleteLater);
    } else {
        // deleteSpoilerFile() wires its own deleteLater.
        sbu = SpoilerBackgroundUpdater::deleteSpoilerFile();
    }
    observeSpoilerUpdater(sbu);
}

void CardSourcesSettingsPage::observeSpoilerUpdater(SpoilerBackgroundUpdater *sbu)
{
    spoilerUpdater = sbu;
    unlockSettings();
    connect(sbu, &SpoilerBackgroundUpdater::spoilerCheckerDone, this, [this, sbu] {
        if (spoilerUpdater == sbu) {
            spoilerUpdater.clear();
            unlockSettings();
        }
    });
    connect(sbu, &SpoilerBackgroundUpdater::spoilerUpdateFailed, this, [this, sbu](const QString &message) {
        if (spoilerUpdater != sbu) {
            return;
        }
        auto *notice = new QMessageBox(QMessageBox::Warning,
                                       QCoreApplication::translate("DeckEditorSettingsPage", "Spoiler update"), message,
                                       QMessageBox::Ok, this);
        notice->setTextFormat(Qt::PlainText);
        notice->setAttribute(Qt::WA_DeleteOnClose);
        notice->open();
    });
}

void CardSourcesSettingsPage::unlockSettings()
{
    updateNowButton->setEnabled(!spoilerUpdater);
    updateNowButton->setText(spoilerUpdater ? QCoreApplication::translate("DeckEditorSettingsPage", "Updating...")
                             : SettingsCache::instance().downloads().getDownloadSpoilersStatus()
                                 ? QCoreApplication::translate("DeckEditorSettingsPage", "Update Spoilers")
                                 : QCoreApplication::translate("DeckEditorSettingsPage", "Reload Card Database"));
    lastUpdatedLabel.setText(QCoreApplication::translate("DeckEditorSettingsPage", "Last Change") + ": " +
                             getLastUpdateTime());
    infoOnSpoilersLabel.setText(
        SettingsCache::instance().downloads().getDownloadSpoilersStatus()
            ? QCoreApplication::translate("DeckEditorSettingsPage", "Spoilers download automatically on launch") +
                  "\n" +
                  QCoreApplication::translate("DeckEditorSettingsPage",
                                              "Press the button to manually update without relaunching") +
                  "\n\n" +
                  QCoreApplication::translate("DeckEditorSettingsPage", "Updates continue if you close settings")
            : QCoreApplication::translate(
                  "DeckEditorSettingsPage",
                  "Spoilers are off. Reload Card Database removes any downloaded spoiler file and reloads your "
                  "card data."));
}

QString CardSourcesSettingsPage::getLastUpdateTime()
{
    QString fileName = SettingsCache::instance().getSpoilerCardDatabasePath();
    QFileInfo fi(fileName);
    QDir fileDir(fi.path());
    QFile file(fileName);

    if (file.exists()) {
        return fi.lastModified().toString("MMM d, hh:mm");
    }

    return QString();
}

void CardSourcesSettingsPage::spoilerPathButtonClicked()
{
    QString lsPath = QFileDialog::getExistingDirectory(
        this, QCoreApplication::translate("DeckEditorSettingsPage", "Choose path"), mpSpoilerSavePathLineEdit->text());
    if (lsPath.isEmpty()) {
        return;
    }
    if (!PathSafetyWarning::confirmOutsideProgramDir(this, lsPath + "/spoiler.xml")) {
        return;
    }

    mpSpoilerSavePathLineEdit->setText(lsPath + "/spoiler.xml");
    SettingsCache::instance().paths().setSpoilerDatabasePath(lsPath + "/spoiler.xml");
}

void CardSourcesSettingsPage::setSpoilersEnabled(bool anInput)
{
    msDownloadSpoilersLabel.setEnabled(anInput);
    mcSpoilerSaveLabel.setEnabled(anInput);
    mpSpoilerSavePathLineEdit->setEnabled(anInput);
    mpSpoilerPathButton->setEnabled(anInput);
    lastUpdatedLabel.setEnabled(anInput);
    // The hint explains the button in both states, especially the disabled-state
    // Reload Card Database action, so keep it readable while spoilers are off.
    infoOnSpoilersLabel.setEnabled(true);

    // Only react to the user disabling the setting. The constructor calls this to
    // initialize the controls, and a leftover spoiler file is recovered through the
    // Reload Card Database button rather than an unrequested reload on page open.
    if (!anInput && sender() == &mcDownloadSpoilersCheckBox) {
        observeSpoilerUpdater(SpoilerBackgroundUpdater::deleteSpoilerFile());
    }
    unlockSettings();
}

void CardSourcesSettingsPage::retranslateUi()
{
    mpGeneralGroupBox->setTitle(QCoreApplication::translate("DeckEditorSettingsPage", "URL Download Priority"));
    mpSpoilerGroupBox->setTitle(QCoreApplication::translate("DeckEditorSettingsPage", "Spoilers"));
    mcDownloadSpoilersCheckBox.setText(
        QCoreApplication::translate("DeckEditorSettingsPage", "Download Spoilers Automatically"));
    mcSpoilerSaveLabel.setText(QCoreApplication::translate("DeckEditorSettingsPage", "Spoiler Location:"));
    associateSettingsLabel(&mcSpoilerSaveLabel, mpSpoilerSavePathLineEdit);
    mpSpoilerPathButton->setAccessibleName(
        QCoreApplication::translate("DeckEditorSettingsPage", "Choose spoiler database file"));
    mpSpoilerPathButton->setToolTip(
        QCoreApplication::translate("DeckEditorSettingsPage", "Choose where the downloaded spoiler database is saved"));
    lastUpdatedLabel.setText(QCoreApplication::translate("DeckEditorSettingsPage", "Last Change") + ": " +
                             getLastUpdateTime());
    picDownloadCheckBox.setText(
        QCoreApplication::translate("DeckEditorSettingsPage", "Download card pictures on the fly"));
    urlLinkLabel.setText(QString("<a href='%1'>%2</a>")
                             .arg(WIKI_CUSTOM_PIC_URL)
                             .arg(QCoreApplication::translate("DeckEditorSettingsPage", "How to add a custom URL")));
    resetDownloadURLs.setText(QCoreApplication::translate("DeckEditorSettingsPage", "Reset Download URLs"));
    unlockSettings();
    aAdd->setText(QCoreApplication::translate("DeckEditorSettingsPage", "Add New URL"));
    aEdit->setText(QCoreApplication::translate("DeckEditorSettingsPage", "Edit URL"));
    aRemove->setText(QCoreApplication::translate("DeckEditorSettingsPage", "Remove URL"));
    aRateLimit->setText(QCoreApplication::translate("DeckEditorSettingsPage", "Adjust Rate Limit"));

    // The per-URL rate limit suffixes are translated, so refresh them when the language changes.
    refreshUrlItems();
}
