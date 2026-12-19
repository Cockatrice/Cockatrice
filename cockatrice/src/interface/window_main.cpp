/***************************************************************************
 *   Copyright (C) 2008 by Max-Wilhelm Bruker                              *
 *   brukie@gmx.net                                                        *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 *   This program is distributed in the hope that it will be useful,       *
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of        *
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         *
 *   GNU General Public License for more details.                          *
 *                                                                         *
 *   You should have received a copy of the GNU General Public License     *
 *   along with this program; if not, write to the                         *
 *   Free Software Foundation, Inc.,                                       *
 *   59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.             *
 ***************************************************************************/
#include "window_main.h"

#include "../client/features/feature_intro_service.h"
#include "../client/latency_status_widget.h"
#include "../client/network/update/client/client_update_checker.h"
#include "../client/presence/discord_presence_client.h"
#include "../client/presence/discord_presence_coordinator.h"
#include "../client/presence/discord_presence_identity.h"
#include "../client/settings/cache_settings.h"
#include "../client/settings/shortcuts_settings.h"
#include "../interface/widgets/dialogs/dlg_edit_tokens.h"
#include "../interface/widgets/dialogs/dlg_local_game_options.h"
#include "../interface/widgets/dialogs/dlg_manage_sets.h"
#include "../interface/widgets/dialogs/dlg_settings.h"
#include "../interface/widgets/dialogs/dlg_startup_card_check.h"
#include "../interface/widgets/dialogs/dlg_tip_of_the_day.h"
#include "../interface/widgets/dialogs/dlg_update.h"
#include "../interface/widgets/dialogs/dlg_view_log.h"
#include "../interface/widgets/dialogs/dlg_whats_new.h"
#include "../interface/widgets/onboarding/first_run_wizard.h"
#include "../interface/widgets/quick_settings/client_update_quick_settings_widget.h"
#include "../interface/widgets/settings_page/general_settings_page.h"
#include "../interface/widgets/tabs/tab_server.h"
#include "../interface/widgets/tabs/tab_supervisor.h"
#include "../main.h"
#include "abstract_client.h"
#include "at_risk_data_warning.h"
#include "card_database_update/card_database_update_status_bar.h"
#include "card_database_update/card_update_progress.h"
#include "intents/contexts/context_connect_to_server.h"
#include "intents/contexts/context_join_room.h"
#include "intents/intent.h"
#include "intents/intent_connect_to_server.h"
#include "intents/intent_login.h"
#include "intents/intent_open_server_room_by_name.h"
#include "intents/url_parser.h"
#include "latency_tracker.h"
#include "logger.h"
#include "pixel_map_generator.h"
#include "theme_icon.h"
#include "version_string.h"
#include "widgets/dialogs/dlg_connect.h"
#include "widgets/server/handle_public_servers.h"
#include "widgets/settings_page/abstract_settings_page.h"
#include "widgets/tabs/api/commander_spellbook/handle_commander_brackets.h"
#include "widgets/tabs/tab.h"
#ifdef WITH_GUI_TEST
#include "../game_graphics/pq_cockatrice_event_player.h"
#include "pqEventObserver.h"
#include "pqEventSource.h"
#include "pqEventTypes.h"
#include "pqTestUtility.h"
#include "pq_widget_test_event_player.h"
#include "recording.h"
#endif

#include <QAction>
#include <QApplication>
#include <QButtonGroup>
#include <QCloseEvent>
#include <QDateTime>
#include <QDebug>
#include <QDialog>
#include <QDir>
#include <QEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFlags>
#include <QFutureWatcher>
#include <QGraphicsOpacityEffect>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QIODevice>
#include <QLocalSocket>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QMessageLogger>
#include <QObject>
#include <QPixmap>
#include <QPixmapCache>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QSharedPointer>
#include <QSize>
#include <QStatusBar>
#include <QStringLiteral>
#include <QStyleHints>
#include <QSystemTrayIcon>
#include <QTimer>
#include <QToolButton>
#include <QToolTip>
#include <QWidget>
#include <QtConcurrentRun>
#include <QtGlobal>
#include <functional>
#include <google/protobuf/stubs/port.h>
#include <libcockatrice/card/database/card_database.h>
#include <libcockatrice/card/database/card_database_manager.h>
#include <libcockatrice/network/client/local/local_client.h>
#include <libcockatrice/network/client/remote/remote_client.h>
#include <libcockatrice/network/server/local/local_server.h>
#include <libcockatrice/protocol/pb/game_replay.pb.h>
#include <libcockatrice/protocol/pb/room_commands.pb.h>
#include <libcockatrice/settings/cache_storage_settings.h>
#include <libcockatrice/settings/debug_settings.h>
#include <libcockatrice/settings/discord_presence_settings.h>
#include <libcockatrice/settings/download_settings.h>
#include <libcockatrice/settings/interface_settings.h>
#include <libcockatrice/settings/layouts_settings.h>
#include <libcockatrice/settings/network_settings.h>
#include <libcockatrice/settings/paths_settings.h>
#include <libcockatrice/settings/personal_settings.h>
#include <libcockatrice/settings/servers_settings.h>
#include <libcockatrice/settings/tabs_settings.h>
#include <libcockatrice/settings/updates_settings.h>
#include <libcockatrice/utility/local_server_name.h>
#include <libcockatrice/utility/qt_utils.h>
#include <memory>
#include <qlogging.h>
#include <qnamespace.h>
#include <tuple>
#include <utility>

class LocalServerInterface;

#define GITHUB_PAGES_URL "https://cockatrice.github.io"
#define GITHUB_CONTRIBUTORS_URL "https://github.com/Cockatrice/Cockatrice/graphs/contributors"
#define GITHUB_CONTRIBUTE_URL "https://github.com/Cockatrice/Cockatrice#"
#define GITHUB_TRANSIFEX_TRANSLATORS_URL "https://github.com/Cockatrice/Cockatrice/wiki/Translator-Hall-of-Fame"
#define GITHUB_TRANSLATOR_FAQ_URL "https://github.com/Cockatrice/Cockatrice/wiki/Translation-FAQ"
#define GITHUB_ISSUES_URL "https://github.com/Cockatrice/Cockatrice/issues"
#define GITHUB_TROUBLESHOOTING_URL "https://github.com/Cockatrice/Cockatrice/wiki/Troubleshooting"
#define GITHUB_FAQ_URL "https://github.com/Cockatrice/Cockatrice/wiki/Frequently-Asked-Questions"

const QString MainWindow::appName = "Cockatrice";
const QStringList MainWindow::fileNameFilters = QStringList() << QObject::tr("Cockatrice card database (*.xml)")
                                                              << QObject::tr("All files (*.*)");
inline Q_LOGGING_CATEGORY(MainWindowLog, "main_window");

namespace
{
/** Corner buttons of the tab bar share one look: flat, icon-only, pointer-only. */
QToolButton *createCornerToolButton(QWidget *parent)
{
    auto *button = new QToolButton(parent);
    button->setAutoRaise(true);
    button->setToolButtonStyle(Qt::ToolButtonIconOnly);
    button->setIconSize(QSize(16, 16));
    button->setCursor(Qt::PointingHandCursor);
    button->setFocusPolicy(Qt::NoFocus);
    button->setStyleSheet(QStringLiteral("QToolButton { border: none; background: transparent; padding: 4px; }"));
    return button;
}
} // namespace

/**
 * Replaces the tab-specific menus that are shown in the menuBar.
 *
 * @param newMenuList The tab-specific menus to show in the menuBar
 */
void MainWindow::updateTabMenu(const QList<QMenu *> &newMenuList)
{
    for (auto &tabMenu : tabMenus) {
        menuBar()->removeAction(tabMenu->menuAction());
    }
    tabMenus = newMenuList;
    for (auto &tabMenu : tabMenus) {
        menuBar()->insertMenu(helpMenu->menuAction(), tabMenu);
    }
}

void MainWindow::statusChanged(ClientStatus _status)
{
    connectionController->refreshWindowTitle();
    switch (_status) {
        case StatusDisconnected:
            // Teardown is owned by ConnectionController::tabSupervisorStopRequested;
            // a status flap during a retry run must not destroy the tabs.
            aSinglePlayer->setEnabled(true);
            aConnect->setEnabled(true);
            aRegister->setEnabled(true);
            aDisconnect->setEnabled(false);
            aForgotPassword->setEnabled(true);
            discordPresenceCoordinator->serverDisconnected();
            break;
        case StatusLoggingIn:
            aSinglePlayer->setEnabled(false);
            aConnect->setEnabled(false);
            aRegister->setEnabled(false);
            aDisconnect->setEnabled(true);
            aForgotPassword->setEnabled(false);
            break;
        case StatusLoggedIn:
            discordPresenceCoordinator->serverConnected();
            break;
        case StatusConnecting:
        case StatusRegistering:
        default:
            break;
    }
}

void MainWindow::applyDiscordPresenceSettings()
{
    updateDiscordPresenceAvailability();
    // The coordinator restarts only a live session; start() resolves the enabled
    // flag and the application ID itself and stays idle when either is missing.
    discordPresenceCoordinator->settingsChanged();
}

void MainWindow::updateDiscordPresenceAvailability()
{
    const QString resolved = resolveDiscordApplicationId(SettingsCache::instance().discordPresence().getApplicationId(),
                                                         compiledDiscordApplicationId());
    // The action stays visible, enabled and checkable: it is a second editor of the opt-in, and a
    // missing application ID only pauses publication instead of hiding the control the user needs
    // to undo the opt-in. Neither QMenu::toolTipsVisible nor the status bar is on by default, so
    // the paused state has to be legible in the label itself. Two complete tr() strings rather than
    // a suffix, so a translation can word the paused state its own way.
    const bool usable = !resolved.isEmpty();
    aDiscordPresence->setText(usable ? tr("Publish &activity to Discord")
                                     : tr("Publish &activity to Discord (paused: no application ID)"));
    // QAction falls back to its status tip for the tooltip, so one string serves both surfaces for
    // users who turned the status bar or menu tooltips on. It only adds the place the missing ID is
    // set, which the label leaves out to stay readable in the menu.
    aDiscordPresence->setStatusTip(usable ? QString() : tr("Set a Discord application ID in Settings > General."));
}

// Actions

void MainWindow::actConnect()
{
    connectionController->connectToServer();
}

void MainWindow::actDisconnect()
{
    connectionController->disconnectFromServer();
}

void MainWindow::actSinglePlayer()
{
    DlgLocalGameOptions dlg(this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }

    startLocalGame(dlg.getOptions());
}

void MainWindow::startLocalGame(const LocalGameOptions &options)
{
    aConnect->setEnabled(false);
    aRegister->setEnabled(false);
    aForgotPassword->setEnabled(false);
    aSinglePlayer->setEnabled(false);

    localServer = new LocalServer(this);
    LocalServerInterface *mainLsi = localServer->newConnection();
    LocalClient *mainClient =
        new LocalClient(mainLsi, tr("Player %1").arg(1), SettingsCache::instance().getClientID(), this);
    QList<AbstractClient *> localClients;
    localClients.append(mainClient);

    for (int i = 0; i < options.numberPlayers - 1; ++i) {
        LocalServerInterface *slaveLsi = localServer->newConnection();
        LocalClient *slaveClient =
            new LocalClient(slaveLsi, tr("Player %1").arg(i + 2), SettingsCache::instance().getClientID(), this);
        localClients.append(slaveClient);
    }
    tabSupervisor->startLocal(localClients);

    Command_CreateGame createCommand;
    createCommand.set_max_players(static_cast<google::protobuf::uint32>(options.numberPlayers));
    createCommand.set_starting_life_total(options.startingLifeTotal);
    mainClient->sendCommand(LocalClient::prepareRoomCommand(createCommand, 0));
}

void MainWindow::actWatchReplay()
{
    QFileDialog dlg(this, tr("Load replay"));
    dlg.setDirectory(SettingsCache::instance().paths().getReplaysPath());
    dlg.setNameFilters(QStringList() << QObject::tr("Cockatrice replays (*.cor)"));
    if (!dlg.exec()) {
        return;
    }

    QString fileName = dlg.selectedFiles().at(0);
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly)) {
        return;
    }
    QByteArray buf = file.readAll();
    file.close();

    replay = new GameReplay;
    if (replay->ParseFromArray(buf.data(), buf.size())) {
        tabSupervisor->openReplay(replay);
    } else {
        qCWarning(MainWindowLog) << "failed to parse replay!";
    }
}

void MainWindow::localGameEnded()
{
    // Defer deletion so the LocalClients (already scheduled with deleteLater() in TabSupervisor::stop)
    // and any queued commands are processed before the server and its interfaces are destroyed.
    if (localServer) {
        localServer->deleteLater();
    }
    localServer = nullptr;

    aConnect->setEnabled(true);
    aRegister->setEnabled(true);
    aForgotPassword->setEnabled(true);
    aSinglePlayer->setEnabled(true);
}

void MainWindow::actFullScreen(bool checked)
{
    if (checked) {
        setWindowState(windowState() | Qt::WindowFullScreen);
    } else {
        setWindowState(windowState() & ~Qt::WindowFullScreen);
    }
}

void MainWindow::actSettings()
{
    DlgSettings dlg(this);
    dlg.setFeatureIntroService(tabSupervisor->getFeatureIntroService());
    auto *generalPage = qobject_cast<GeneralSettingsPage *>(dlg.page(DlgSettings::GeneralPage));
    connect(generalPage, &GeneralSettingsPage::cardDatabaseUpdateRequested, this, &MainWindow::actCheckCardUpdates);
    dlg.exec();
    // The channel may have changed while the dialog was up.
    syncPendingClientUpdateChannel();
}

void MainWindow::actWhatsNew()
{
    openWhatsNew(QString());
}

void MainWindow::openWhatsNew(const QString &surface)
{
    DlgWhatsNew dlg(tabSupervisor->getFeatureIntroService(), this);
    if (!surface.isEmpty()) {
        dlg.setSurfaceFilter(surface);
    }
    // The index closes itself when an entry asks for settings, so remember the
    // request and open the page after exec() returns. Opening it inside the signal
    // would stack a second modal on the index, which the base path (where a
    // settings dialog is already behind the index) does not do.
    QString requestedPage;
    QString requestedQuery;
    connect(&dlg, &DlgWhatsNew::settingsRequested, this,
            [&requestedPage, &requestedQuery](const QString &pageKey, const QString &query) {
                requestedPage = pageKey;
                requestedQuery = query;
            });
    dlg.exec();
    if (!requestedPage.isEmpty()) {
        DlgSettings settings(this);
        settings.setFeatureIntroService(tabSupervisor->getFeatureIntroService());
        settings.openSetting(requestedPage, requestedQuery);
        settings.exec();
    }
    // The dialog marked what it displayed as shown, so the glyph drops to neutral.
    updateFeatureIntroButton();
}

void MainWindow::showFeatureIntrosForCurrentSurface()
{
    const auto *tab = qobject_cast<const Tab *>(tabSupervisor->currentWidget());
    openWhatsNew(tab == nullptr ? QString() : tab->introSurface());
}

void MainWindow::updateFeatureIntroButton()
{
    FeatureIntroService *intros = tabSupervisor->getFeatureIntroService();
    const auto *tab = qobject_cast<const Tab *>(tabSupervisor->currentWidget());
    const QList<FeatureIntro> due = intros->pendingFor(tab == nullptr ? QString() : tab->introSurface());

    const bool wasVisible = featureIntroButton->isVisible();
    featureIntroButton->setVisible(!due.isEmpty());

    // The glyph is pointer-only, so mirror the state onto the Help menu action, as
    // the update glyph does with its own action.
    aWhatsNew->setText(due.isEmpty() ? tr("What's &New") : tr("What's &New (New Feature Available!)"));

    QString description = tr("Recent additions to Cockatrice");
    if (!due.isEmpty()) {
        description = due.size() == 1 ? tr("New feature: %1").arg(due.first().title)
                                      : tr("%n new features apply here", "", static_cast<int>(due.size()));
    }

    bool unseen = false;
    for (const FeatureIntro &intro : due) {
        if (intros->isUnseen(intro.id)) {
            unseen = true;
            break;
        }
    }

    // Marked until the index has shown this revision, then neutral. The same
    // unread model the update glyph uses.
    featureIntroButton->setIcon(
        loadThemedIcon(QStringLiteral("icons/info"),
                       unseen ? IconTint(AppColor::Marked, IconEmphasis::Primary) : IconTint::primary()));
    featureIntroButton->setToolTip(description);
    featureIntroButton->setAccessibleName(description);

    if (!due.isEmpty() && !wasVisible) {
        revealFeatureIntroButton(due.first().id, description);
    }
}

void MainWindow::revealFeatureIntroButton(const QString &id, const QString &description)
{
    if (revealedFeatureIntros.contains(id)) {
        return;
    }
    revealedFeatureIntros.insert(id);

    // A quiet appearance rather than a modal: the fade and the one tooltip say
    // "something new here" without taking focus. Platforms that ask for no hover
    // animation get the glyph without the fade.
    if (QGuiApplication::styleHints()->useHoverEffects()) {
        auto *effect = new QGraphicsOpacityEffect(featureIntroButton);
        featureIntroButton->setGraphicsEffect(effect);
        auto *fade = new QPropertyAnimation(effect, "opacity", featureIntroButton);
        fade->setDuration(180);
        fade->setStartValue(0.0);
        fade->setEndValue(1.0);
        connect(fade, &QPropertyAnimation::finished, featureIntroButton,
                [this] { featureIntroButton->setGraphicsEffect(nullptr); });
        fade->start(QAbstractAnimation::DeleteWhenStopped);
    }

    QToolTip::showText(featureIntroButton->mapToGlobal(QPoint(0, featureIntroButton->height())), description,
                       featureIntroButton);
}

void MainWindow::actExit()
{
    close();
}

void MainWindow::actAbout()
{
    QMessageBox mb(
        QMessageBox::NoIcon, tr("About Cockatrice"),
        QString("<font size=\"8\"><b>Cockatrice</b></font> (" + QString::fromStdString(BUILD_ARCHITECTURE) + ")<br>" +
                tr("Version") + QString(" %1").arg(VERSION_STRING) + "<br><br><b><a href='" + GITHUB_PAGES_URL + "'>" +
                tr("Cockatrice Webpage") + "</a></b><br>" + "<br><b>" + tr("Project Manager:") +
                "</b><br>Zach Halpern<br><br>" + "<b>" + tr("Past Project Managers:") +
                "</b><br>Gavin Bisesi<br>Max-Wilhelm Bruker<br>Marcus Schütz<br><br>" + "<b>" + tr("Developers:") +
                "</b><br>" + "<a href='" + GITHUB_CONTRIBUTORS_URL + "'>" + tr("Our Developers") + "</a><br>" +
                "<a href='" + GITHUB_CONTRIBUTE_URL + "'>" + tr("Help Develop!") + "</a><br><br>" + "<b>" +
                tr("Translators:") + "</b><br>" + "<a href='" + GITHUB_TRANSIFEX_TRANSLATORS_URL + "'>" +
                tr("Our Translators") + "</a><br>" + "<a href='" + GITHUB_TRANSLATOR_FAQ_URL + "'>" +
                tr("Help Translate!") + "</a><br><br>" + "<b>" + tr("Support:") + "</b><br>" + "<a href='" +
                GITHUB_ISSUES_URL + "'>" + tr("Report an Issue") + "</a><br>" + "<a href='" +
                GITHUB_TROUBLESHOOTING_URL + "'>" + tr("Troubleshooting") + "</a><br>" + "<a href='" + GITHUB_FAQ_URL +
                "'>" + tr("F.A.Q.") + "</a><br>"),
        QMessageBox::Ok, this);
    mb.setIconPixmap(
        themePixmap(QStringLiteral("cockatrice")).scaled(64, 64, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    mb.setTextInteractionFlags(Qt::TextBrowserInteraction);
    mb.setObjectName("aboutDialog");
    mb.exec();
}

void MainWindow::actTips()
{
    if (tip != nullptr) {
        delete tip;
        tip = nullptr;
    }
    tip = new DlgTipOfTheDay(this);
    if (tip->successfulInit) {
        tip->show();
    }
}

void MainWindow::actUpdate()
{
    DlgUpdate dlg(this);
    connect(&dlg, &DlgUpdate::checkFinished, this, &MainWindow::checkClientUpdatesFinished);
    connect(&dlg, &DlgUpdate::notesShown, this, &MainWindow::onClientUpdateNotesShown);
    connect(&dlg, &DlgUpdate::downloadCompleted, this, &MainWindow::onClientUpdateDownloaded);
    dlg.exec();
}

void MainWindow::actOpenPendingClientUpdate()
{
    syncPendingClientUpdateChannel();
    if (pendingClientUpdate == nullptr) {
        // Nothing was fetched for the selected channel, so the click does the check itself.
        actUpdate();
        return;
    }

    // The startup check already fetched this release; reuse it.
    DlgUpdate dlg(this, pendingClientUpdate, pendingClientUpdateCompatible);
    connect(&dlg, &DlgUpdate::checkFinished, this, &MainWindow::checkClientUpdatesFinished);
    connect(&dlg, &DlgUpdate::notesShown, this, &MainWindow::onClientUpdateNotesShown);
    connect(&dlg, &DlgUpdate::downloadCompleted, this, &MainWindow::onClientUpdateDownloaded);
    dlg.exec();
}

void MainWindow::actViewLog()
{
    if (logviewDialog == nullptr) {
        logviewDialog = new DlgViewLog(this);
    }

    logviewDialog->show();
    logviewDialog->raise();
    logviewDialog->activateWindow();
}

void MainWindow::actOpenSettingsFolder()
{
    QString dir = SettingsCache::instance().getSettingsPath();
    QtUtils::openPathInFileManager(dir);
}

#ifdef WITH_GUI_TEST
void MainWindow::actRecord()
{
    QString filename = QFileDialog::getSaveFileName(this, tr("Test File Name"), QString(), tr("XML Files (*.xml)"));
    if (!filename.isEmpty()) {
        testUtility->recordTests(filename);
    }
}

void MainWindow::actPlayRecording()
{
    QString filename = QFileDialog::getOpenFileName(this, tr("Test File Name"), QString(), tr("XML Files (*.xml)"));
    if (!filename.isEmpty()) {
        testUtility->playTests(filename);
    }
}

void MainWindow::actTestUpdateAvailable()
{
    DlgUpdate dlg(this);
    dlg.showReleaseForTest(true, false);
    dlg.exec();
}

void MainWindow::actTestUpdateUpToDate()
{
    DlgUpdate dlg(this);
    dlg.showReleaseForTest(false, false);
    dlg.exec();
}

void MainWindow::actTestUpdateChecking()
{
    DlgUpdate dlg(this);
    // The constructor's live check is dropped; the wait card is the state under test.
    dlg.showCheckingForTest();
    dlg.exec();
}

namespace
{
/**
 * A release for the corner glyph's popup test. The live check needs the network, so a canned
 * release is what makes the glyph and its channel entries deterministic in playback.
 */
class TestUpdateRelease : public Release
{
public:
    TestUpdateRelease()
    {
        setName(QStringLiteral("v9.9.9-test"));
        setPublishDate(QDate(2030, 1, 1));
        setDescriptionUrl(QStringLiteral("https://github.com/Cockatrice/Cockatrice/releases/tag/v9.9.9-test"));
        setChangelog(QStringLiteral("<!-- app-notes:start -->\n"
                                    "### Test release notes\n\n"
                                    "- Canned note for the pending-update popup capture.\n"
                                    "<!-- app-notes:end -->\n"));
    }
};
} // namespace

void MainWindow::actTestUpdateGlyph()
{
    // Function-local so the canned release lives as long as the window that may still hold
    // the pointer; the live check needs the network, which playback does not have.
    static TestUpdateRelease cannedRelease;
    setPendingClientUpdate(&cannedRelease, true);
}
#endif

void MainWindow::retranslateUi()
{
    connectionController->refreshWindowTitle();

    aConnect->setText(tr("&Connect..."));
    aDisconnect->setText(tr("&Disconnect"));
    aSinglePlayer->setText(tr("Start &local game..."));
    aWatchReplay->setText(tr("&Watch replay..."));
    aFullScreen->setText(tr("&Full screen"));
    aRegister->setText(tr("&Register to server..."));
    aForgotPassword->setText(tr("&Restore password..."));
    aSettings->setText(tr("&Settings..."));
    aSettings->setIcon(loadThemedIcon(QStringLiteral("icons/settings")));
    // The label also carries the paused state, and the helper is its only writer, so a language
    // switch has to go through it rather than resetting the plain text over a paused label.
    updateDiscordPresenceAvailability();
    settingsButton->setToolTip(tr("Settings"));
    settingsButton->setAccessibleName(tr("Settings"));
    settingsButton->setIcon(loadThemedIcon(QStringLiteral("icons/settings")));
    updateClientUpdateButton();
    aExit->setText(tr("&Exit"));

#if defined(__APPLE__) /* For OSX */
    cockatriceMenu->setTitle(tr("A&ctions"));
#else
    cockatriceMenu->setTitle(tr("&Cockatrice"));
#endif

    dbMenu->setTitle(tr("C&ard Database"));
    aManageSets->setText(tr("&Manage sets..."));
    aEditTokens->setText(tr("Edit custom &tokens..."));
    aOpenCustomFolder->setText(tr("Open custom image folder"));
    aOpenCustomsetsFolder->setText(tr("Open custom sets folder"));
    aAddCustomSet->setText(tr("Add custom sets/cards"));
    aReloadCardDatabase->setText(tr("Reload card database"));

    tabsMenu->setTitle(tr("Tabs"));

    helpMenu->setTitle(tr("&Help"));
    aAbout->setText(tr("&About Cockatrice"));
    aTips->setText(tr("&Tip of the Day"));
    aCheckCardUpdates->setText(tr("Check for Card Updates..."));
    aCheckCardUpdatesBackground->setText(tr("Run Card Updates in Background"));
    aStatusBar->setText(tr("Show Status Bar"));
    aViewLog->setText(tr("View &Debug Log"));
    aOpenSettingsFolder->setText(tr("Open Settings Folder"));
    aFirstRunWizard->setText(tr("Re-run Onboarding Wizard..."));
#ifdef WITH_GUI_TEST
    aRecord->setText(tr("&Record Test..."));
    aPlayRecording->setText(tr("&Play Test..."));
    aTestUpdateAvailable->setText(tr("Test: Update Available"));
    aTestUpdateUpToDate->setText(tr("Test: Up To Date"));
    aTestUpdateChecking->setText(tr("Test: Update Checking"));
    aTestUpdateGlyph->setText(tr("Test: Update Glyph"));
#endif

    aShow->setText(tr("Show/Hide"));

    tabSupervisor->retranslateUi();
    // The Help action mirrors the glyph's "(New Feature Available!)" state, so it
    // has to be recomputed after the plain text is reset.
    updateFeatureIntroButton();
}

void MainWindow::createActions()
{
    aConnect = new QAction(this);
    aConnect->setObjectName("actionConnect");
    connect(aConnect, &QAction::triggered, this, &MainWindow::actConnect);
    aDisconnect = new QAction(this);
    aDisconnect->setObjectName("actionDisconnect");
    aDisconnect->setEnabled(false);
    connect(aDisconnect, &QAction::triggered, this, &MainWindow::actDisconnect);
    aSinglePlayer = new QAction(this);
    aSinglePlayer->setObjectName("actionSinglePlayer");
    connect(aSinglePlayer, &QAction::triggered, this, &MainWindow::actSinglePlayer);
    aWatchReplay = new QAction(this);
    aWatchReplay->setObjectName("actionWatchReplay");
    connect(aWatchReplay, &QAction::triggered, this, &MainWindow::actWatchReplay);
    aFullScreen = new QAction(this);
    aFullScreen->setObjectName("actionFullScreen");
    aFullScreen->setCheckable(true);
    connect(aFullScreen, &QAction::toggled, this, &MainWindow::actFullScreen);
    aRegister = new QAction(this);
    aRegister->setObjectName("actionRegister");
    connect(aRegister, &QAction::triggered, connectionController, &ConnectionController::registerToServer);
    aForgotPassword = new QAction(this);
    aForgotPassword->setObjectName("actionForgotPassword");
    connect(aForgotPassword, &QAction::triggered, connectionController, &ConnectionController::forgotPasswordRequest);
    aSettings = new QAction(this);
    aSettings->setObjectName("actionSettings");
    connect(aSettings, &QAction::triggered, this, &MainWindow::actSettings);
    // Second editor of the same opt-in as the settings page; both stay in sync
    // through DiscordPresenceSettings::enabledChanged.
    aDiscordPresence = new QAction(this);
    aDiscordPresence->setObjectName("actionDiscordPresence");
    aDiscordPresence->setCheckable(true);
    aDiscordPresence->setChecked(SettingsCache::instance().discordPresence().getEnabled());
    connect(aDiscordPresence, &QAction::toggled, &SettingsCache::instance().discordPresence(),
            &DiscordPresenceSettings::setEnabled);
    connect(&SettingsCache::instance().discordPresence(), &DiscordPresenceSettings::enabledChanged, aDiscordPresence,
            &QAction::setChecked);
    updateDiscordPresenceAvailability();
    aExit = new QAction(this);
    aExit->setObjectName("actionExit");
    connect(aExit, &QAction::triggered, this, &MainWindow::actExit);

    aManageSets = new QAction(QString(), this);
    connect(aManageSets, &QAction::triggered, this, &MainWindow::actManageSets);
    aEditTokens = new QAction(QString(), this);
    connect(aEditTokens, &QAction::triggered, this, &MainWindow::actEditTokens);
    aOpenCustomFolder = new QAction(QString(), this);
    connect(aOpenCustomFolder, &QAction::triggered, this, &MainWindow::actOpenCustomFolder);
    aOpenCustomsetsFolder = new QAction(QString(), this);
    connect(aOpenCustomsetsFolder, &QAction::triggered, this, &MainWindow::actOpenCustomsetsFolder);
    aAddCustomSet = new QAction(QString(), this);
    connect(aAddCustomSet, &QAction::triggered, this, &MainWindow::actAddCustomSet);
    aReloadCardDatabase = new QAction(QString(), this);
    connect(aReloadCardDatabase, &QAction::triggered, this, &MainWindow::actReloadCardDatabase);

    aAbout = new QAction(this);
    connect(aAbout, &QAction::triggered, this, &MainWindow::actAbout);
    aWhatsNew = new QAction(this);
    aWhatsNew->setObjectName("actionWhatsNew");
    connect(aWhatsNew, &QAction::triggered, this, &MainWindow::actWhatsNew);
    aTips = new QAction(this);
    connect(aTips, &QAction::triggered, this, &MainWindow::actTips);
    aUpdate = new QAction(this);
    // Opens the release the startup check already fetched instead of fetching it again; falls
    // back to a live check when nothing is pending.
    connect(aUpdate, &QAction::triggered, this, &MainWindow::actOpenPendingClientUpdate);
    aCheckCardUpdates = new QAction(this);
    connect(aCheckCardUpdates, &QAction::triggered, this, &MainWindow::actCheckCardUpdates);
    aCheckCardUpdatesBackground = new QAction(this);
    connect(aCheckCardUpdatesBackground, &QAction::triggered, this, &MainWindow::actCheckCardUpdatesBackground);
    aStatusBar = new QAction(this);
    aStatusBar->setCheckable(true);
    aStatusBar->setChecked(SettingsCache::instance().userInterface().getShowStatusBar());
    connect(aStatusBar, &QAction::triggered, &SettingsCache::instance().userInterface(),
            &InterfaceSettings::setShowStatusBar);
    aViewLog = new QAction(this);
    connect(aViewLog, &QAction::triggered, this, &MainWindow::actViewLog);
    aOpenSettingsFolder = new QAction(this);
    connect(aOpenSettingsFolder, &QAction::triggered, this, &MainWindow::actOpenSettingsFolder);
    aFirstRunWizard = new QAction(this);
    connect(aFirstRunWizard, &QAction::triggered, this, [this] { runFirstRunWizard(); });
#ifdef WITH_GUI_TEST
    aRecord = new QAction(this);
    connect(aRecord, &QAction::triggered, this, &MainWindow::actRecord);
    aPlayRecording = new QAction(this);
    connect(aPlayRecording, &QAction::triggered, this, &MainWindow::actPlayRecording);
    aTestUpdateAvailable = new QAction(this);
    connect(aTestUpdateAvailable, &QAction::triggered, this, &MainWindow::actTestUpdateAvailable);
    aTestUpdateUpToDate = new QAction(this);
    connect(aTestUpdateUpToDate, &QAction::triggered, this, &MainWindow::actTestUpdateUpToDate);
    aTestUpdateChecking = new QAction(this);
    connect(aTestUpdateChecking, &QAction::triggered, this, &MainWindow::actTestUpdateChecking);
    aTestUpdateGlyph = new QAction(this);
    connect(aTestUpdateGlyph, &QAction::triggered, this, &MainWindow::actTestUpdateGlyph);
#endif

    aShow = new QAction(this);
    connect(aShow, &QAction::triggered, this, &MainWindow::actShow);

#if defined(__APPLE__) /* For OSX */
    aSettings->setMenuRole(QAction::PreferencesRole);
    aExit->setMenuRole(QAction::QuitRole);
    aAbout->setMenuRole(QAction::AboutRole);

    Q_UNUSED(QT_TRANSLATE_NOOP("QMenuBar", "Services"));
    Q_UNUSED(QT_TRANSLATE_NOOP("QMenuBar", "Hide %1"));
    Q_UNUSED(QT_TRANSLATE_NOOP("QMenuBar", "Hide Others"));
    Q_UNUSED(QT_TRANSLATE_NOOP("QMenuBar", "Show All"));
    Q_UNUSED(QT_TRANSLATE_NOOP("QMenuBar", "Preferences..."));
    Q_UNUSED(QT_TRANSLATE_NOOP("QMenuBar", "Quit %1"));
    Q_UNUSED(QT_TRANSLATE_NOOP("QMenuBar", "About %1"));
#endif
    // translate Qt's dialogs "default button text"; list taken from QPlatformTheme::defaultStandardButtonText()
    Q_UNUSED(QT_TRANSLATE_NOOP("QPlatformTheme", "OK"));
    Q_UNUSED(QT_TRANSLATE_NOOP("QPlatformTheme", "Save"));
    Q_UNUSED(QT_TRANSLATE_NOOP("QPlatformTheme", "Save All"));
    Q_UNUSED(QT_TRANSLATE_NOOP("QPlatformTheme", "Open"));
    Q_UNUSED(QT_TRANSLATE_NOOP("QPlatformTheme", "&Yes"));
    Q_UNUSED(QT_TRANSLATE_NOOP("QPlatformTheme", "Yes to &All"));
    Q_UNUSED(QT_TRANSLATE_NOOP("QPlatformTheme", "&No"));
    Q_UNUSED(QT_TRANSLATE_NOOP("QPlatformTheme", "N&o to All"));
    Q_UNUSED(QT_TRANSLATE_NOOP("QPlatformTheme", "Abort"));
    Q_UNUSED(QT_TRANSLATE_NOOP("QPlatformTheme", "Retry"));
    Q_UNUSED(QT_TRANSLATE_NOOP("QPlatformTheme", "Ignore"));
    Q_UNUSED(QT_TRANSLATE_NOOP("QPlatformTheme", "Close"));
    Q_UNUSED(QT_TRANSLATE_NOOP("QPlatformTheme", "Cancel"));
    Q_UNUSED(QT_TRANSLATE_NOOP("QPlatformTheme", "Discard"));
    Q_UNUSED(QT_TRANSLATE_NOOP("QPlatformTheme", "Help"));
    Q_UNUSED(QT_TRANSLATE_NOOP("QPlatformTheme", "Apply"));
    Q_UNUSED(QT_TRANSLATE_NOOP("QPlatformTheme", "Reset"));
    Q_UNUSED(QT_TRANSLATE_NOOP("QPlatformTheme", "Restore Defaults"));
}

void MainWindow::createMenus()
{
    menuBar()->setObjectName("menubar");
    cockatriceMenu = menuBar()->addMenu(QString());
    cockatriceMenu->setObjectName("cockatriceMenu");
    cockatriceMenu->addAction(aConnect);
    cockatriceMenu->addAction(aDisconnect);
    cockatriceMenu->addAction(aRegister);
    cockatriceMenu->addAction(aForgotPassword);
    cockatriceMenu->addSeparator();
    cockatriceMenu->addAction(aSinglePlayer);
    cockatriceMenu->addAction(aWatchReplay);
    cockatriceMenu->addSeparator();
    cockatriceMenu->addAction(aFullScreen);
    cockatriceMenu->addSeparator();

    cockatriceMenu->addAction(aDiscordPresence);
    cockatriceMenu->addAction(aSettings);
    cockatriceMenu->addAction(aExit);

    dbMenu = menuBar()->addMenu(QString());
    dbMenu->setObjectName("dbMenu");
    dbMenu->addAction(aManageSets);
    dbMenu->addAction(aEditTokens);
    dbMenu->addSeparator();
    dbMenu->addAction(aOpenCustomFolder);
    dbMenu->addAction(aOpenCustomsetsFolder);
    dbMenu->addAction(aAddCustomSet);
    dbMenu->addSeparator();
    dbMenu->addAction(aReloadCardDatabase);

    tabsMenu = menuBar()->addMenu(QString());
    tabsMenu->setObjectName("tabsMenu");

    helpMenu = menuBar()->addMenu(QString());
    helpMenu->setObjectName("helpMenu");
    helpMenu->addAction(aAbout);
    helpMenu->addAction(aWhatsNew);
    helpMenu->addAction(aTips);
    helpMenu->addSeparator();
    helpMenu->addAction(aUpdate);
    helpMenu->addAction(aCheckCardUpdates);
    helpMenu->addAction(aCheckCardUpdatesBackground);
    helpMenu->addSeparator();
    helpMenu->addAction(aStatusBar);
    helpMenu->addAction(aViewLog);
    helpMenu->addAction(aOpenSettingsFolder);
    helpMenu->addSeparator();
    helpMenu->addAction(aFirstRunWizard);
#ifdef WITH_GUI_TEST
    helpMenu->addSeparator();
    helpMenu->addAction(aRecord);
    helpMenu->addAction(aPlayRecording);
    helpMenu->addSeparator();
    helpMenu->addAction(aTestUpdateAvailable);
    helpMenu->addAction(aTestUpdateUpToDate);
    helpMenu->addAction(aTestUpdateChecking);
    helpMenu->addAction(aTestUpdateGlyph);
#endif
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), localServer(nullptr), bHasActivated(false), askedForDbUpdater(false), noConnect(false),
      cardUpdateProcess(nullptr), logviewDialog(nullptr)
{
    setObjectName("MainWindow");

    connect(&SettingsCache::instance().cacheStorage(), &CacheStorageSettings::pixmapCacheSizeChanged, this,
            &MainWindow::pixmapCacheSizeChanged);
    pixmapCacheSizeChanged(SettingsCache::instance().cacheStorage().getPixmapCacheSize());

    connectionController = new ConnectionController(this, this);

    // Presence is a composition-root concern: one client owned by the window, fed
    // by the same settings object the settings page and the menu action edit, and
    // driven by the coordinator, which publishes only while a session is live.
    discordPresence = new DiscordPresenceClient(&SettingsCache::instance().discordPresence(), this);
    discordPresenceCoordinator = new DiscordPresenceCoordinator(discordPresence, QString(), this);
    connect(&SettingsCache::instance().discordPresence(), &DiscordPresenceSettings::enabledChanged, this,
            &MainWindow::applyDiscordPresenceSettings);
    connect(&SettingsCache::instance().discordPresence(), &DiscordPresenceSettings::applicationIdChanged, this,
            &MainWindow::applyDiscordPresenceSettings);
    urlParser = new IntentUrlParser(this, this);
    connect(urlParser, &IntentUrlParser::urlChainFinished, this, &MainWindow::onUrlChainFinished);

    createActions();
    createMenus();

    connect(connectionController, &ConnectionController::windowTitleChanged, this, &MainWindow::setWindowTitle);
    connect(connectionController, &ConnectionController::statusChanged, this, &MainWindow::statusChanged);

    tabSupervisor = new TabSupervisor(connectionController->client(), tabsMenu, this);
    connect(tabSupervisor, &TabSupervisor::setMenu, this, &MainWindow::updateTabMenu);
    connect(tabSupervisor, &TabSupervisor::localGameEnded, this, &MainWindow::localGameEnded);
    connect(tabSupervisor, &TabSupervisor::showWindowIfHidden, this, &MainWindow::showWindowIfHidden);
    connect(tabSupervisor, &TabSupervisor::cockatriceLinkActivated, this, &MainWindow::handleCockatriceLink);
    connect(connectionController, &ConnectionController::tabSupervisorStartRequested, tabSupervisor,
            &TabSupervisor::start);
    connect(connectionController, &ConnectionController::tabSupervisorStopRequested, tabSupervisor,
            &TabSupervisor::stop);
    tabSupervisor->initStartupTabs();

    setCentralWidget(tabSupervisor);

    settingsButton = createCornerToolButton(tabSupervisor);
    connect(settingsButton, &QToolButton::clicked, this, &MainWindow::actSettings);

    // Shown only while a release is pending, left of the settings button. Its quick settings
    // popup is the entry to the update channel: the channel the check ran on can be changed
    // without opening (and cancelling) the update dialog first.
    clientUpdateButton = new ClientUpdateQuickSettingsWidget(tabSupervisor);
    clientUpdateButton->setObjectName("clientUpdateButton");
    clientUpdateButton->setVisible(false);
    // A channel switch in the popup keeps the glyph on screen until its check answers, so the
    // wait card is not closed the moment the old release stops being pending.
    connect(clientUpdateButton, &ClientUpdateQuickSettingsWidget::checkStarted, this, [this] {
        clientUpdateChecking = true;
        updateClientUpdateButton();
    });
    connect(clientUpdateButton, &ClientUpdateQuickSettingsWidget::checkEnded, this, [this] {
        clientUpdateChecking = false;
        updateClientUpdateButton();
    });
    connect(clientUpdateButton, &ClientUpdateQuickSettingsWidget::checkFinished, this,
            &MainWindow::checkClientUpdatesFinished);
    connect(clientUpdateButton, &ClientUpdateQuickSettingsWidget::notesShown, this,
            &MainWindow::onClientUpdateNotesShown);
    connect(clientUpdateButton, &ClientUpdateQuickSettingsWidget::downloadCompleted, this,
            &MainWindow::onClientUpdateDownloaded);

    // Shown only while the tab in front has an unanswered introduction, so it
    // appears and disappears with the surface it describes.
    featureIntroButton = createCornerToolButton(tabSupervisor);
    featureIntroButton->setObjectName("featureIntroButton");
    featureIntroButton->setVisible(false);
    connect(featureIntroButton, &QToolButton::clicked, this, &MainWindow::showFeatureIntrosForCurrentSurface);

    auto *cornerWidget = new QWidget(tabSupervisor);
    // Named so the GUI test does not depend on the corner's unnamed-sibling index.
    cornerWidget->setObjectName(QStringLiteral("tabCornerWidget"));
    auto *cornerLayout = QtUtils::makeLayout<QHBoxLayout>(cornerWidget, 0);
    cornerLayout->addWidget(featureIntroButton);
    cornerLayout->addWidget(clientUpdateButton);
    cornerLayout->addWidget(settingsButton);
    tabSupervisor->setCornerWidget(cornerWidget, Qt::TopRightCorner);

    connect(tabSupervisor, &QTabWidget::currentChanged, this, &MainWindow::updateFeatureIntroButton);
    // The service records answers and the settings page writes the switch directly,
    // so the store's signals are the one place both paths meet.
    connect(&SettingsCache::instance().featureIntros(), &FeatureIntroSettings::stateChanged, this,
            &MainWindow::updateFeatureIntroButton);
    connect(&SettingsCache::instance().featureIntros(), &FeatureIntroSettings::globalEnabledChanged, this,
            &MainWindow::updateFeatureIntroButton);

    retranslateUi();

    if (!restoreGeometry(SettingsCache::instance().layouts().getMainWindowGeometry())) {
        setWindowState(Qt::WindowMaximized);
    }
    aFullScreen->setChecked(static_cast<bool>(windowState() & Qt::WindowFullScreen));

    if (QSystemTrayIcon::isSystemTrayAvailable()) {
        createTrayIcon();
    }

    // status bar
    connect(&SettingsCache::instance().userInterface(), &InterfaceSettings::showStatusBarChanged, this,
            [this](bool show) { statusBar()->setVisible(show); });
    statusBar()->setVisible(SettingsCache::instance().userInterface().getShowStatusBar());

    latencyStatus = new LatencyStatusWidget(this);
    statusBar()->addPermanentWidget(latencyStatus);

    connect(connectionController, &ConnectionController::pingStatsUpdated, latencyStatus,
            &LatencyStatusWidget::updateData);

    cardUpdateStatusBar = new CardDatabaseUpdateStatusBar(this);
    statusBar()->addPermanentWidget(cardUpdateStatusBar);
    connect(this, &MainWindow::cardDatabaseUpdateProgress, cardUpdateStatusBar,
            &CardDatabaseUpdateStatusBar::updateProgress);
    connect(this, &MainWindow::cardDatabaseUpdateFinished, cardUpdateStatusBar,
            &CardDatabaseUpdateStatusBar::updateFinished);

    connect(&SettingsCache::instance().shortcuts(), &ShortcutsSettings::shortCutChanged, this,
            &MainWindow::refreshShortcuts);
    refreshShortcuts();

    connect(CardDatabaseManager::getInstance(), &CardDatabase::cardDatabaseLoadingFailed, this,
            &MainWindow::cardDatabaseLoadingFailed);
    connect(CardDatabaseManager::getInstance(), &CardDatabase::cardDatabaseNewSetsFound, this,
            &MainWindow::cardDatabaseNewSetsFound);
    connect(CardDatabaseManager::getInstance(), &CardDatabase::cardDatabaseAllNewSetsEnabled, this,
            &MainWindow::cardDatabaseAllNewSetsEnabled);

    tip = new DlgTipOfTheDay();

    // run startup check async
    QTimer::singleShot(0, this, &MainWindow::startupConfigCheck);
    QTimer::singleShot(0, this, &MainWindow::applyStartupDestination);

#ifdef WITH_GUI_TEST
    testUtility = new pqTestUtility(this);
    testUtility->setRecordWithDialog(true);
    testUtility->addEventObserver("xml", new XMLEventObserver(this));
    testUtility->addEventSource("xml", new XMLEventSource(this));
    testUtility->eventPlayer()->addWidgetEventPlayer(new pqCockatriceEventPlayer(this));
    testUtility->eventPlayer()->addWidgetEventPlayer(new pqWidgetTestEventPlayer(this));
#endif
}

void MainWindow::startupConfigCheck()
{
    AtRiskDataWarning::warnAboutDataPathsInProgramDir(this);

    const bool isCleanInstall = SettingsCache::instance().network().getClientVersion() == CLIENT_INFO_NOT_SET;

    // Seed the feature introductions before setClientVersion() below overwrites the
    // version this install ran before: that comparison is what decides whether a
    // feature is genuinely new to this user. A clean install has no previous version,
    // so it must pass empty rather than the "notset" sentinel. The planner baselines
    // an empty previous version and stays quiet for the first-run user.
    const QString previousClientVersion =
        isCleanInstall ? QString() : SettingsCache::instance().network().getClientVersion();
    tabSupervisor->getFeatureIntroService()->seed(previousClientVersion, VERSION_STRING);
    // Seeding is what turns a catalog entry into Pending, so the glyph can only be
    // right after it runs.
    updateFeatureIntroButton();

    // The loader never runs checkUnknownSets() itself (see main.cpp): the
    // front-loaded parse runs before MainWindow exists, so
    // cardDatabaseNewSetsFound / cardDatabaseAllNewSetsEnabled would have no
    // receivers. MainWindow owns the check after startup.
    // On a clean install the onboarding wizard owns the first-run experience;
    // wait until it closes so the legacy "all sets enabled" welcome and the
    // Manage Sets dialog don't appear first.
    if (!isCleanInstall) {
        CardDatabaseManager::getInstance()->checkUnknownSets();
    }

    if (SettingsCache::instance().debug().getLocalGameOnStartup()) {
        LocalGameOptions options;
        options.numberPlayers = SettingsCache::instance().debug().getLocalGamePlayerCount();
        startLocalGame(options);
    }

    if (SettingsCache::instance().updates().getCheckUpdatesOnStartup()) {
        actCheckClientUpdates();
    }

    actCheckCommanderBracketDefinitionUpdates();

    if (isCleanInstall) {
        // no config found, 99% new clean install
        qCInfo(WindowMainStartupVersionLog)
            << "Startup: old client version empty, assuming first start after clean install";
        SettingsCache::instance().downloads().resetToDefaultURLs(); // populate the download urls
        SettingsCache::instance().network().setClientVersion(VERSION_STRING);
        actCheckServerUpdates();
        runFirstRunWizard(true);

        if (QString(VERSION_STRING).contains("custom", Qt::CaseInsensitive)) {
            SettingsCache::instance().updates().setCheckUpdatesOnStartup(false);
        } else if (QString(VERSION_STRING).contains("beta", Qt::CaseInsensitive)) {
            SettingsCache::instance().updates().setUpdateReleaseChannelIndex(1);
        }
    } else if (SettingsCache::instance().network().getClientVersion() != VERSION_STRING) {
        // config found, from another (presumably older) version
        qCInfo(WindowMainStartupVersionLog)
            << "Startup: old client version" << SettingsCache::instance().network().getClientVersion()
            << "differs, assuming first start after update";
        if (SettingsCache::instance().updates().getNotifyAboutNewVersion()) {
            alertForcedOracleRun(VERSION_STRING, true);
        }

        qCInfo(WindowMainStartupShortcutsLog) << "Migrating shortcuts after update detected.";
        SettingsCache::instance().shortcuts().migrateShortcuts();

        if (SettingsCache::instance().updates().getCheckUpdatesOnStartup()) {
            if (QString(VERSION_STRING).contains("custom", Qt::CaseInsensitive)) {
                qCInfo(WindowMainStartupShortcutsLog) << "Update has changed to custom version, disabling auto update";
                SettingsCache::instance().updates().setCheckUpdatesOnStartup(false);
            } else {
                int channel = 0;
                if (QString(VERSION_STRING).contains("beta", Qt::CaseInsensitive)) {
                    channel = 1;
                }
                if (SettingsCache::instance().getUpdateReleaseChannelIndex() != channel) {
                    qCInfo(WindowMainStartupShortcutsLog) << "Update has changed beta state, updating release channel.";
                    SettingsCache::instance().updates().setUpdateReleaseChannelIndex(channel);
                }
            }
        }

        SettingsCache::instance().network().setClientVersion(VERSION_STRING);
    } else {
        // previous config from this version found
        qCInfo(WindowMainStartupVersionLog) << "Startup: found config with current version";

        if (SettingsCache::instance().updates().getCardUpdateCheckRequired()) {
            if (SettingsCache::instance().updates().getStartupCardUpdateCheckPromptForUpdate()) {
                auto startupCardCheckDialog = new DlgStartupCardCheck(this);

                if (startupCardCheckDialog->exec() == QDialog::Accepted) {
                    switch (startupCardCheckDialog->group->checkedId()) {
                        case 0: // foreground
                            actCheckCardUpdates();
                            break;
                        case 1: // background
                            actCheckCardUpdatesBackground();
                            break;
                        case 2: // background + always
                            SettingsCache::instance().updates().setStartupCardUpdateCheckPromptForUpdate(false);
                            SettingsCache::instance().updates().setStartupCardUpdateCheckAlwaysUpdate(true);
                            actCheckCardUpdatesBackground();
                            break;
                        case 3: // don't prompt again + don't run
                            SettingsCache::instance().updates().setStartupCardUpdateCheckPromptForUpdate(false);
                            SettingsCache::instance().updates().setStartupCardUpdateCheckAlwaysUpdate(false);
                            break;
                        default:
                            break;
                    }
                }
            } else if (SettingsCache::instance().updates().getStartupCardUpdateCheckAlwaysUpdate()) {
                actCheckCardUpdatesBackground();
            }
        }

        // Run the tips dialog only on subsequent startups.
        // On the first run after an install/update the startup is already crowded enough
        if (tip->successfulInit && SettingsCache::instance().personal().getShowTipsOnStartup() &&
            tip->newTipsAvailable) {
            tip->raise();
            tip->show();
        }
    }
}

void MainWindow::runFirstRunWizard(bool firstRun)
{
    auto *wizard = new FirstRunWizard(this);
    wizard->setAttribute(Qt::WA_DeleteOnClose);

    connect(wizard, &FirstRunWizard::cardDatabaseUpdateRequested, this, &MainWindow::actCheckCardUpdatesBackground);
    connect(wizard, &FirstRunWizard::manualCardDatabaseSetupRequested, this, &MainWindow::actCheckCardUpdates);
    connect(this, &MainWindow::cardDatabaseUpdateFinished, wizard, &FirstRunWizard::onCardDatabaseUpdateFinished);
    connect(this, &MainWindow::cardDatabaseUpdateProgress, wizard, &FirstRunWizard::onCardDatabaseUpdateProgress);
    connect(wizard, &FirstRunWizard::registerRequested, connectionController, &ConnectionController::registerToServer);
    connect(wizard, &FirstRunWizard::connectRequested, connectionController, &ConnectionController::connectToServer);

    if (firstRun) {
        // The onboarding wizard owns set handling for a clean install. Suppress
        // the legacy set dialogs while it's open and run checkUnknownSets() once
        // it closes so the sets end up enabled in the right order.
        firstRunWizardActive = true;
        connect(wizard, &QDialog::finished, this, [this] {
            QTimer::singleShot(0, this, [this] {
                CardDatabaseManager::getInstance()->checkUnknownSets();
                firstRunWizardActive = false;
            });
        });
    }

    wizard->setModal(true);
    wizard->show();
}

/**
 * Drives the server-based startup destinations (Server lobby, Server Room) through the intent
 * system: fetch saved credentials, connect to the configured server, then land on the Lobby or
 * join the configured room by name.
 */
void MainWindow::applyStartupDestination()
{
    if (noConnect) {
        qCInfo(WindowMainStartupAutoconnectLog) << "Startup destination suppressed (--no-connect)";
        return;
    }

    // An explicit command-line connect takes precedence over the startup destination.
    if (!connectTo.isEmpty()) {
        return;
    }

    // A cockatrice:// link owns the startup connection while its chain runs;
    // connecting here would race (and tear down) the link's own connection.
    if (skipStartupAutoConnect) {
        return;
    }

    const int destination = SettingsCache::instance().tabs().getStartupTabIndex();
    if (destination != StartupTab::StartupTabServer && destination != StartupTab::StartupTabServerRoom) {
        return;
    }

    const QString host = SettingsCache::instance().tabs().getStartupServerHost();
    const QString port = SettingsCache::instance().tabs().getStartupServerPort();
    if (host.isEmpty() || port.isEmpty()) {
        qCWarning(WindowMainStartupLog) << "Startup destination needs a configured server";
        return;
    }

    auto serverContext = std::make_shared<ContextConnectToServer>();
    serverContext->hostname = host;
    serverContext->port = port;

    auto *credentials = new IntentGetLoginCredentials(serverContext.get());
    auto *connector = new IntentConnectToServer(getRemoteClient(), serverContext.get());

    connect(credentials, &Intent::finished, connector, &Intent::execute);
    connect(credentials, &Intent::failed, this, &MainWindow::startupDestinationFailed);
    connect(credentials, &Intent::cancelled, this, [this]() { startupDestinationFailed(tr("Sign-in cancelled")); });
    connect(connector, &Intent::finished, this,
            [this, destination, serverContext]() { onStartupDestinationConnected(destination, *serverContext); });
    connect(connector, &Intent::failed, this, &MainWindow::startupDestinationFailed);

    credentials->execute();
}

void MainWindow::onStartupDestinationConnected(int destination, const ContextConnectToServer &serverContext)
{
    // The server tab must exist: it is what requests the room list.
    if (!tabSupervisor->getTabServer()) {
        tabSupervisor->openTabServer();
    }

    if (destination == StartupTab::StartupTabServerRoom) {
        auto roomContext = std::make_unique<ContextJoinRoom>();
        roomContext->serverContext = serverContext;
        auto *roomIntent = new IntentOpenServerRoomByName(tabSupervisor, getRemoteClient(), std::move(roomContext),
                                                          SettingsCache::instance().tabs().getStartupRoomName());
        roomIntent->setParent(this);
        connect(roomIntent, &Intent::failed, this, &MainWindow::startupDestinationFailed);
        roomIntent->execute();
        return;
    }

    if (tabSupervisor->getTabServer()) {
        tabSupervisor->setCurrentWidget(tabSupervisor->getTabServer());
    } else {
        qCWarning(WindowMainStartupLog) << "Startup destination: server tab could not be opened";
    }
}

void MainWindow::startupDestinationFailed(const QString &reason)
{
    qCWarning(WindowMainStartupLog) << "Startup destination failed:" << reason;
}

bool MainWindow::startupDestinationConnectsToServer() const
{
    const int destination = SettingsCache::instance().tabs().getStartupTabIndex();
    return destination == StartupTab::StartupTabServer || destination == StartupTab::StartupTabServerRoom;
}

void MainWindow::alertForcedOracleRun(const QString &version, bool isUpdate)
{
    if (isUpdate) {
        QMessageBox::information(this, tr("New Version"),
                                 tr("Congratulations on updating to Cockatrice %1!\n"
                                    "Oracle will now launch to update your card database.")
                                     .arg(version));
    } else {
        QMessageBox::information(this, tr("Cockatrice installed"),
                                 tr("Congratulations on installing Cockatrice %1!\n"
                                    "Oracle will now launch to install the initial card database.")
                                     .arg(version));
    }

    actCheckCardUpdates();
    actCheckServerUpdates();
    actCheckCommanderBracketDefinitionUpdates();
}

MainWindow::~MainWindow()
{
    if (tip != nullptr) {
        delete tip;
        tip = nullptr;
    }
    if (trayIcon) {
        trayIcon->hide();
        trayIcon->deleteLater();
    }

    if (cardUpdateProcess) {
        cardUpdateProcess->disconnect(this);
        cardUpdateProcess->terminate();
        cardUpdateProcess->waitForFinished(1000);
        cardUpdateProcess = nullptr;
    }
}

void MainWindow::createTrayIcon()
{
    trayIconMenu = new QMenu(this);
    trayIconMenu->addAction(aShow);
    trayIconMenu->addSeparator();
    trayIconMenu->addAction(aSettings);
    trayIconMenu->addAction(aCheckCardUpdates);
    trayIconMenu->addAction(aAbout);
    trayIconMenu->addSeparator();
    trayIconMenu->addAction(aExit);

    trayIcon = new QSystemTrayIcon(this);
    trayIcon->setContextMenu(trayIconMenu);
    trayIcon->setIcon(themePixmap(QStringLiteral("cockatrice")));
    trayIcon->show();
}

void MainWindow::actShow()
{
    // wait 50 msec before actually checking the active window, this is because the trayicon menu will actually take
    // focus and we have to wait for the focus to come back to the application
    QTimer::singleShot(50, this, [this]() {
        if (isActiveWindow()) {
            showMinimized();
        } else {
            showNormal();
            activateWindow();
        }
    });
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    switch (shutdownState) {
        case ShutdownState::Accepted:
            // A duplicate close for a shutdown that already went through (Qt delivers the event
            // twice on some platforms). Accepting it again keeps the quit that is already under
            // way; ignoring it would cancel it.
            event->accept();
            return;
        case ShutdownState::Confirming:
            // A second close request arrived while one of our own confirmations is up. Another
            // program asking us to close - an installer replacing our files, for one - looks
            // exactly like this, and accepting it would be destructive: close() hides this
            // window, hides the dialog with it, and leaves the process running inside the nested
            // loop that dialog opened. Nothing can reach that loop afterwards, so the process
            // stays alive with no window and every later close request is accepted into the same
            // dead end. Refuse this one and leave the question in front of the user; the shutdown
            // that is already running finishes as soon as they answer it.
            event->ignore();
            return;
        case ShutdownState::Idle:
            break;
    }
    shutdownState = ShutdownState::Confirming;

    if (cardUpdateProcess && cardUpdateProcess->state() != QProcess::NotRunning) {
        const QString runningFor = cardUpdateStatusBar ? cardUpdateStatusBar->statusText() : QString();
        const QString message = runningFor.isEmpty()
                                    ? tr("A card database update is still running. Quitting now will cancel it.\n"
                                         "Are you sure you want to quit?")
                                    : tr("A card database update is still running: %1.\nQuitting now will cancel it.\n"
                                         "Are you sure you want to quit?")
                                          .arg(runningFor);
        if (!QtUtils::confirm(this, tr("Are you sure?"), message, QMessageBox::No)) {
            event->ignore();
            shutdownState = ShutdownState::Idle;
            return;
        }
    }

    if (!tabSupervisor->close()) {
        event->ignore();
        shutdownState = ShutdownState::Idle;
        return;
    }
    tip->close();

    event->accept();
    shutdownState = ShutdownState::Accepted;
    SettingsCache::instance().layouts().setMainWindowGeometry(saveGeometry());
    tabSupervisor->deleteLater();
}

bool MainWindow::closeForUpdate()
{
    // A shutdown is already being handled (e.g. this is reached from a nested event loop while
    // closeEvent() is blocked on a user prompt). close() would hit the re-entrancy guard and return
    // true without any shutdown having happened, so report faithfully instead: the caller must keep
    // the process alive until the user resolves whatever is blocking the close.
    if (shutdownState != ShutdownState::Idle) {
        return false;
    }
    return close();
}

void MainWindow::requestInstallerClose()
{
    // The same shutdown the in-app updater asks for: close the window, flush settings and let
    // the tabs answer their own prompts. Never a forced quit - ending a process that has not
    // agreed is the installer's separate force-close answer, not this one.
    if (closeForUpdate()) {
        QTimer::singleShot(0, qApp, [] { QCoreApplication::exit(0); });
        return;
    }
    // A confirmation is already up, or a shutdown is in progress. Bring it forward: an
    // installer prompt behind a hidden confirmation is the deadlock this request exists to
    // break, and the user has to be able to answer it. showWindowIfHidden() also clears
    // Qt::WindowMinimized, which raise() alone does not: a minimized window can keep the
    // confirmation behind the installer.
    showWindowIfHidden();
    if (QWidget *modal = QApplication::activeModalWidget()) {
        modal->raise();
        modal->activateWindow();
    }
    raise();
    activateWindow();
    QApplication::alert(this, 0);
}

void MainWindow::changeEvent(QEvent *event)
{
    if (event->type() == QEvent::LanguageChange) {
        retranslateUi();
    } else if (event->type() == QEvent::ActivationChange) {
        if (isActiveWindow() && !bHasActivated) {
            bHasActivated = true;
            attemptStartupAutoConnect();
        }
    }

    QMainWindow::changeEvent(event);
}

void MainWindow::pixmapCacheSizeChanged(int newSizeInMBs)
{
    // qDebug() << "Setting pixmap cache size to " << value << " MBs";
    // translate MBs to KBs
    QPixmapCache::setCacheLimit(newSizeInMBs * 1024);
}

void MainWindow::showWindowIfHidden()
{
    // keep the previous window state
    setWindowState(windowState() & ~Qt::WindowMinimized);
    show();
}

void MainWindow::handleCockatriceLink(const QString &url)
{
    urlParser->handle(url);
}

void MainWindow::attemptStartupAutoConnect()
{
    if (noConnect) {
        qCInfo(WindowMainStartupAutoconnectLog) << "Auto-connect suppressed (--no-connect)";
        return;
    }
    if (startupAutoConnectAttempted || skipStartupAutoConnect) {
        return;
    }
    startupAutoConnectAttempted = true;

    if (!connectTo.isEmpty()) {
        qCInfo(WindowMainStartupAutoconnectLog) << "Command line connect to " << connectTo;
        connectionController->connectToServerDirect(connectTo.host(), connectTo.port(), connectTo.userName(),
                                                    connectTo.password());
    } else if (SettingsCache::instance().servers().getAutoConnect() &&
               !SettingsCache::instance().debug().getLocalGameOnStartup() && !startupDestinationConnectsToServer()) {
        qCInfo(WindowMainStartupAutoconnectLog) << "Attempting auto-connect...";
        DlgConnect dlg(this);
        connectionController->connectToServerDirect(dlg.getHost(), static_cast<unsigned int>(dlg.getPort()),
                                                    dlg.getPlayerName(), dlg.getPassword(), dlg.getStoredVerifier(),
                                                    dlg.getSaveName(), dlg.getSavePassword());
    }
}

void MainWindow::onUrlChainFinished(bool connected)
{
    // A cockatrice:// link owns the startup connection while it runs. When its
    // chain ended without connecting (declined, invalid, offline), fall back to
    // the startup connection so the activation launch still behaves like a
    // normal launch.
    if (connected) {
        // The launch link connected, so the startup fallback has served its
        // purpose: drop the skip so a later mid-session link that ends declined
        // or offline cannot silently fire auto-connect or applyStartupDestination
        // again.
        skipStartupAutoConnect = false;
        return;
    }

    if (!skipStartupAutoConnect || getRemoteClient()->getStatus() != StatusDisconnected) {
        return;
    }

    if (startupDestinationConnectsToServer()) {
        // Users whose startup tab is a Server / Server Room connect through the
        // startup destination, not through auto-connect; retry that instead.
        qCInfo(WindowMainStartupAutoconnectLog) << "URL chain ended without a connection; retrying startup destination";
        skipStartupAutoConnect = false;
        applyStartupDestination();
        return;
    }

    qCInfo(WindowMainStartupAutoconnectLog) << "URL chain ended without a connection; retrying startup connect";
    skipStartupAutoConnect = false;
    attemptStartupAutoConnect();
}

void MainWindow::cardDatabaseLoadingFailed()
{
    if (askedForDbUpdater) {
        return;
    }
    askedForDbUpdater = true;
    QMessageBox msgBox;
    msgBox.setWindowTitle(tr("Card database"));
    msgBox.setIcon(QMessageBox::Question);
    msgBox.setText(tr("Cockatrice is unable to load the card database.\n"
                      "Do you want to update your card database now?\n"
                      "If unsure or first time user, choose \"Yes\""));

    QPushButton *yesButton = msgBox.addButton(tr("Yes"), QMessageBox::YesRole);
    msgBox.addButton(tr("No"), QMessageBox::NoRole);
    QPushButton *settingsButton = msgBox.addButton(tr("Open settings"), QMessageBox::ActionRole);
    msgBox.setDefaultButton(yesButton);

    msgBox.exec();

    if (msgBox.clickedButton() == yesButton) {
        actCheckCardUpdates();
    } else if (msgBox.clickedButton() == settingsButton) {
        actSettings();
    }
}

void MainWindow::cardDatabaseNewSetsFound(int numUnknownSets, QStringList unknownSetsNames)
{
    if (firstRunWizardActive || SettingsCache::instance().updates().getAlwaysEnableNewSets()) {
        CardDatabaseManager::getInstance()->enableAllUnknownSets();
        const auto reloadOk1 =
            QtConcurrent::run([] { CardDatabaseManager::getInstance()->reloadCardDatabasesAndNotify(); });
        return;
    }

    QMessageBox msgBox(this);
    msgBox.setWindowTitle(tr("New sets found"));
    msgBox.setIcon(QMessageBox::Question);
    msgBox.setText(tr("%n new set(s) found in the card database\n"
                      "Set code(s): %1\n"
                      "Do you want to enable it/them?",
                      "", numUnknownSets)
                       .arg(unknownSetsNames.join(", ")));

    QPushButton *yesButton = msgBox.addButton(tr("Yes"), QMessageBox::YesRole);
    QPushButton *yesAlwaysButton = msgBox.addButton(tr("Yes, always enable"), QMessageBox::YesRole);
    QPushButton *noButton = msgBox.addButton(tr("No"), QMessageBox::NoRole);
    QPushButton *settingsButton = msgBox.addButton(tr("View sets"), QMessageBox::ActionRole);
    msgBox.setDefaultButton(yesButton);

    msgBox.exec();

    if (msgBox.clickedButton() == yesButton) {
        CardDatabaseManager::getInstance()->enableAllUnknownSets();
        const auto reloadOk1 =
            QtConcurrent::run([] { CardDatabaseManager::getInstance()->reloadCardDatabasesAndNotify(); });
    } else if (msgBox.clickedButton() == yesAlwaysButton) {
        CardDatabaseManager::getInstance()->enableAllUnknownSets();
        const auto reloadOk1 =
            QtConcurrent::run([] { CardDatabaseManager::getInstance()->reloadCardDatabasesAndNotify(); });
        SettingsCache::instance().updates().setAlwaysEnableNewSets(true);
    } else if (msgBox.clickedButton() == noButton) {
        CardDatabaseManager::getInstance()->markAllSetsAsKnown();
    } else if (msgBox.clickedButton() == settingsButton) {
        CardDatabaseManager::getInstance()->markAllSetsAsKnown();
        actManageSets();
    }
}

void MainWindow::cardDatabaseAllNewSetsEnabled()
{
    auto *cardDatabase = CardDatabaseManager::getInstance();

    // With no card data there is nothing to have enabled and nothing to reparse.
    if (cardDatabase->getCardList().isEmpty()) {
        return;
    }

    // checkUnknownSets() enabled every set after the database had already been
    // parsed under the (empty) first-run enablement, so the parser dropped every
    // printing of every set. Reparse now that the sets are enabled, otherwise the
    // deck editor's card database display stays empty until the next launch.
    auto *watcher = new QFutureWatcher<void>(this);
    connect(watcher, &QFutureWatcher<void>::finished, this, [this, watcher] {
        watcher->deleteLater();
        if (firstRunWizardActive) {
            // The onboarding wizard owns the first-run messaging on a clean install.
            return;
        }
        QMessageBox::information(
            this, tr("Welcome"),
            tr("Hi! It seems like you're running this version of Cockatrice for the first time.\nAll the sets in the "
               "card "
               "database have been enabled.\nRead more about changing the set order or disabling specific sets and "
               "consequent effects in the \"Manage Sets\" dialog."));
        // The reload above replaces the set instances, so Manage Sets must open
        // only after the finished snapshot has been swapped in.
        actManageSets();
    });
    watcher->setFuture(QtConcurrent::run([cardDatabase] { cardDatabase->reloadCardDatabasesAndNotify(); }));
}

/* CARD UPDATER */
void MainWindow::actCheckCardUpdates()
{
    createCardUpdateProcess();
}

void MainWindow::actCheckCardUpdatesBackground()
{
    createCardUpdateProcess(true);
}

void MainWindow::createCardUpdateProcess(bool background)
{
    if (cardUpdateProcess) {
        qCDebug(CardDatabaseUpdateLog) << "A card database update is already running; asking it to come to the front";
        if (requestCardUpdateRaise()) {
            return;
        }
        if (background) {
            // A hidden run has nothing to raise: keep the user informed without blocking.
            announceCardUpdateRunning();
            return;
        }
        QMessageBox::information(this, tr("Information"),
                                 tr("The card database updater is already open.\n"
                                    "Look for the Oracle window - it may be behind this one."));
        return;
    }

    cardUpdateProcess = new QProcess(this);

    connect(cardUpdateProcess, &QProcess::errorOccurred, this, &MainWindow::cardUpdateError);
    connect(cardUpdateProcess, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this,
            &MainWindow::cardUpdateFinished);
    connect(cardUpdateProcess, &QProcess::readyReadStandardOutput, this, &MainWindow::cardUpdateProgressOutput);
    connect(cardUpdateProcess, &QProcess::readyReadStandardError, this, &MainWindow::cardUpdateStandardError);

    // full "run the update" command; leave empty if not present
    QString updaterCmd;
    QString binaryName;
    QDir dir = QDir(QApplication::applicationDirPath());

#if defined(Q_OS_MACOS)
    /*
     * bypass app translocation: quarantined application will be started from a temporary directory eg.
     * /private/var/folders/tk/qx76cyb50jn5dvj7rrgfscz40000gn/T/AppTranslocation/A0CBBD5A-9264-4106-8547-36B84DB161E2/d/oracle/
     */
    if (dir.absolutePath().startsWith("/private/var/folders")) {
        dir.setPath("/Applications/");
    } else {
        // exit from the Cockatrice application bundle
        dir.cdUp();
        dir.cdUp();
        dir.cdUp();
    }

    binaryName = getCardUpdaterBinaryName();

    dir.cd(binaryName + ".app");
    dir.cd("Contents");
    dir.cd("MacOS");
#elif defined(Q_OS_WIN)
    binaryName = getCardUpdaterBinaryName() + ".exe";
#else
    binaryName = getCardUpdaterBinaryName();
#endif

    if (dir.exists(binaryName)) {
        updaterCmd = dir.absoluteFilePath(binaryName);
    } else { // try and find the directory Oracle is stored in the build directory
        QDir findLocalDir(dir);
        findLocalDir.cdUp();
        findLocalDir.cd(getCardUpdaterBinaryName());
        if (findLocalDir.exists(binaryName)) {
            dir = findLocalDir;
            updaterCmd = dir.absoluteFilePath(binaryName);
        }
    }

    if (updaterCmd.isEmpty()) {
        qCWarning(CardDatabaseUpdateLog) << "Unable to locate the card database updater; looked for"
                                         << dir.absoluteFilePath(binaryName);
        QMessageBox::warning(this, tr("Error"),
                             tr("Unable to run the card database updater: ") + dir.absoluteFilePath(binaryName));
        exitCardDatabaseUpdate(false);
        emit cardDatabaseUpdateFinished(false);
        return;
    }

    cardUpdateOutputBuffer.clear();
    cardUpdateErrorOutput.clear();
    cardUpdateErrorPartial.clear();
    cardUpdateLoggedStage = CardUpdateStage::Unknown;
    cardUpdateProgressLogTimer.start();

    qCInfo(CardDatabaseUpdateLog) << "Starting the card database updater" << updaterCmd << "background:" << background;
    cardUpdateStatusBar->updateStarted();

    if (!background) {
        cardUpdateProcess->start(updaterCmd, QStringList());
    } else {
        cardUpdateProcess->start(updaterCmd, QStringList("-b"));
        statusBar()->showMessage(tr("Card database update running."));
        if (trayIcon && SettingsCache::instance().updates().getCardDatabaseUpdateTrayNotification()) {
            trayIcon->showMessage(tr("Card database update started"),
                                  tr("Cockatrice is updating the card database in the background."));
        }
    }
}

void MainWindow::cardUpdateProgressOutput()
{
    if (!cardUpdateProcess) {
        return;
    }
    cardUpdateOutputBuffer.append(cardUpdateProcess->readAllStandardOutput());
    while (true) {
        const int newline = cardUpdateOutputBuffer.indexOf('\n');
        if (newline < 0) {
            break;
        }
        const QByteArray line = cardUpdateOutputBuffer.left(newline);
        cardUpdateOutputBuffer.remove(0, newline + 1);
        // Protocol emitted by `oracle`: "PROGRESS <stage> <done> <total>"
        const std::optional<CardUpdateProgress> progress = CardUpdateProgress::fromProtocolLine(line);
        if (!progress.has_value()) {
            continue;
        }
        // Log stage changes and, while a stage runs, one line per second at most, so the
        // debug log shows liveness without flooding it.
        if (progress->stage != cardUpdateLoggedStage || cardUpdateProgressLogTimer.elapsed() >= 1000) {
            qCDebug(CardDatabaseUpdateLog)
                << "Card database update" << progress->stageToken() << progress->done << "/" << progress->total;
            cardUpdateLoggedStage = progress->stage;
            cardUpdateProgressLogTimer.restart();
        }
        emit cardDatabaseUpdateProgress(progress.value());
    }
}

void MainWindow::cardUpdateStandardError()
{
    if (!cardUpdateProcess) {
        return;
    }
    const QByteArray chunk = cardUpdateProcess->readAllStandardError();
    if (chunk.isEmpty()) {
        return;
    }
    cardUpdateErrorOutput.append(chunk);
    cardUpdateErrorPartial.append(chunk);
    int newline;
    while ((newline = cardUpdateErrorPartial.indexOf('\n')) >= 0) {
        const QByteArray line = cardUpdateErrorPartial.left(newline).trimmed();
        cardUpdateErrorPartial.remove(0, newline + 1);
        if (!line.isEmpty()) {
            qCWarning(CardDatabaseUpdateLog) << "Card database updater:" << line;
        }
    }
}

void MainWindow::exitCardDatabaseUpdate(bool doReload)
{
    if (!cardUpdateProcess) {
        return;
    }
    cardUpdateProcess->deleteLater();
    cardUpdateProcess = nullptr;
    statusBar()->clearMessage();

    if (doReload) {
        // This can be the first successful load of the session (e.g. the onboarding
        // download), so it must own the set check for that load.
        reloadCardDatabaseAndCheckSets();
    }
}

void MainWindow::reloadCardDatabaseAndCheckSets()
{
    auto *watcher = new QFutureWatcher<void>(this);
    connect(watcher, &QFutureWatcher<void>::finished, this, [watcher] {
        watcher->deleteLater();
        CardDatabaseManager::getInstance()->checkUnknownSets();
    });
    watcher->setFuture(QtConcurrent::run([] { CardDatabaseManager::getInstance()->loadCardDatabases(); }));
}

void MainWindow::cardUpdateError(QProcess::ProcessError err)
{
    QString error;
    switch (err) {
        case QProcess::FailedToStart:
            error = tr("Failed to start. The file might be missing, or permissions might be incorrect.");
            break;
        case QProcess::Crashed:
            error = tr("The process crashed some time after starting successfully.");
            break;
        case QProcess::Timedout:
            error = tr("Timed out. The process took too long to respond. The last waitFor...() function timed out.");
            break;
        case QProcess::WriteError:
            error = tr("An error occurred when attempting to write to the process. For example, the process may "
                       "not be running, or it may have closed its input channel.");
            break;
        case QProcess::ReadError:
            error = tr("An error occurred when attempting to read from the process. For example, the process may "
                       "not be running.");
            break;
        case QProcess::UnknownError:
        default:
            error = tr("Unknown error occurred.");
            break;
    }

    if (!cardUpdateErrorOutput.isEmpty()) {
        error += "\n\n" + tr("Error output:") + "\n" + QString::fromUtf8(cardUpdateErrorOutput);
        cardUpdateErrorOutput.clear();
    }

    qCWarning(CardDatabaseUpdateLog) << "The card database updater exited with an error:" << error;
    exitCardDatabaseUpdate(false);
    QMessageBox::warning(this, tr("Error"), tr("The card database updater exited with an error:\n%1").arg(error));
    emit cardDatabaseUpdateFinished(false);
}

void MainWindow::cardUpdateFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    if (!cardUpdateProcess) {
        return;
    }
    cardUpdateProgressOutput(); // drain any progress lines not yet parsed

    const bool success = (exitStatus == QProcess::NormalExit) && (exitCode == 0);
    if (success) {
        SettingsCache::instance().updates().setLastCardUpdateCheck(QDateTime::currentDateTime().date());
    } else if (exitStatus == QProcess::NormalExit) {
        statusBar()->showMessage(tr("Card database update cancelled."), 10000);
    }
    qCInfo(CardDatabaseUpdateLog) << "The card database updater finished with exit code" << exitCode << "exit status"
                                  << static_cast<int>(exitStatus) << "success:" << success;
    exitCardDatabaseUpdate(success);
    notifyCardUpdateFinishedFromTray(success);
    emit cardDatabaseUpdateFinished(success);
}

bool MainWindow::requestCardUpdateRaise()
{
    const QString serverName = scopedLocalServerName(QStringLiteral("CockatriceOracleRaise"));
    QLocalSocket socket;
    socket.connectToServer(serverName);
    if (!socket.waitForConnected(250)) {
        return false;
    }
    socket.write("RAISE\n");
    const bool acked = socket.waitForBytesWritten(250);
    socket.disconnectFromServer();
    return acked;
}

void MainWindow::announceCardUpdateRunning()
{
    if (SettingsCache::instance().userInterface().getShowStatusBar()) {
        statusBar()->showMessage(tr("Card database update running."));
    } else if (trayIcon && SettingsCache::instance().updates().getCardDatabaseUpdateTrayNotification()) {
        trayIcon->showMessage(tr("Card database update running"),
                              tr("Cockatrice is updating the card database in the background."));
    }
}

void MainWindow::notifyCardUpdateFinishedFromTray(bool success)
{
    if (SettingsCache::instance().userInterface().getShowStatusBar() || !trayIcon ||
        !SettingsCache::instance().updates().getCardDatabaseUpdateTrayNotification()) {
        return;
    }
    trayIcon->showMessage(tr("Card database update finished"),
                          success ? tr("The card database is up to date.") : tr("The card database update failed."));
}

void MainWindow::actCheckServerUpdates()
{
    auto hps = new HandlePublicServers(this);
    hps->downloadPublicServers();
    connect(hps, &HandlePublicServers::sigPublicServersDownloadedSuccessfully, [=]() { hps->deleteLater(); });
}

void MainWindow::actCheckClientUpdates()
{
    auto checker = new ClientUpdateChecker(this);
    connect(checker, &ClientUpdateChecker::finishedCheck, this, &MainWindow::checkClientUpdatesFinished);
    checker->check();
}

void MainWindow::checkClientUpdatesFinished(bool needToUpdate, bool isCompatible, Release *release)
{
    setPendingClientUpdate(needToUpdate ? release : nullptr, isCompatible);
    // Drop a release fetched on the channel the user has since left.
    syncPendingClientUpdateChannel();
}

void MainWindow::setPendingClientUpdate(Release *release, bool isCompatible)
{
    // A release that replaces another one has not been downloaded yet.
    if (pendingClientUpdate != release) {
        clientUpdateDownloaded = false;
    }
    pendingClientUpdate = release;
    pendingClientUpdateCompatible = isCompatible;
    updateClientUpdateButton();
}

void MainWindow::onClientUpdateNotesShown(Release *release)
{
    if (release == nullptr) {
        return;
    }

    SettingsCache::instance().updates().setLastSeenReleaseNotes(release->getName());
    // Still pending; only the unread mark is gone.
    updateClientUpdateButton();
}

/** @brief The popup and the dialog answer here, so the glyph can report a finished download. */
void MainWindow::onClientUpdateDownloaded()
{
    if (pendingClientUpdate == nullptr) {
        return;
    }

    clientUpdateDownloaded = true;
    updateClientUpdateButton();
}

void MainWindow::syncPendingClientUpdateChannel()
{
    if (pendingClientUpdate == nullptr) {
        return;
    }

    Release *channelRelease = SettingsCache::instance().getUpdateReleaseChannel()->getLastRelease();
    if (channelRelease != pendingClientUpdate) {
        qCInfo(MainWindowLog) << "Update glyph cleared: the pending release no longer belongs to the selected channel";
        setPendingClientUpdate(nullptr, false);
    }
}

void MainWindow::updateClientUpdateButton()
{
    const bool pending = pendingClientUpdate != nullptr;
    // The popup hosts the same card as the dialog, with the release the startup check fetched.
    clientUpdateButton->setPendingRelease(pendingClientUpdate, pendingClientUpdateCompatible);
    // A running check needs the glyph too: the wait card lives in its popup.
    clientUpdateButton->setVisible(pending || clientUpdateChecking);
    // The glyph is pointer-only, so mirror the state onto the Help menu action.
    aUpdate->setText(pending ? tr("Check for Client Updates (Update Available!)") : tr("Check for Client Updates"));

    QString description = tr("Check the release channel for client updates");
    IconTint tint = IconTint::primary();
    if (pending) {
        const QString name = pendingClientUpdate->getName();
        if (clientUpdateDownloaded) {
            description = tr("Client update '%1' is downloaded and the installer is starting.").arg(name);
            // Green for the finished transfer; the unread mark no longer matters.
            tint = IconTint(AppColor::Positive, IconEmphasis::Primary);
        } else {
            description =
                tr("Client update '%1' is available. Open for the release notes or another update channel.").arg(name);
            // Amber while the notes are unread; neutral once the popup or the dialog has shown them.
            if (SettingsCache::instance().updates().getLastSeenReleaseNotes() != name) {
                tint = IconTint(AppColor::Marked, IconEmphasis::Primary);
            }
        }
    }

    clientUpdateButton->setButtonDescription(description);
    clientUpdateButton->setButtonIcon(loadThemedIcon(QStringLiteral("icons/arrow_to_bottom"), tint));
}

void MainWindow::actCheckCommanderBracketDefinitionUpdates()
{
    auto *handler = new HandleCommanderBrackets(this);

    connect(handler, &HandleCommanderBrackets::sigBracketDefinitionsDownloaded, this,
            []() { qDebug() << "Bracket definitions loaded"; });

    handler->downloadBracketDefinitions();
}

void MainWindow::refreshShortcuts()
{
    ShortcutsSettings &shortcuts = SettingsCache::instance().shortcuts();
    aConnect->setShortcuts(shortcuts.getShortcut("MainWindow/aConnect"));
    aDisconnect->setShortcuts(shortcuts.getShortcut("MainWindow/aDisconnect"));
    aSinglePlayer->setShortcuts(shortcuts.getShortcut("MainWindow/aSinglePlayer"));
    aWatchReplay->setShortcuts(shortcuts.getShortcut("MainWindow/aWatchReplay"));
    aFullScreen->setShortcuts(shortcuts.getShortcut("MainWindow/aFullScreen"));
    aRegister->setShortcuts(shortcuts.getShortcut("MainWindow/aRegister"));
    aSettings->setShortcuts(shortcuts.getShortcut("MainWindow/aSettings"));
    aExit->setShortcuts(shortcuts.getShortcut("MainWindow/aExit"));
    aManageSets->setShortcuts(shortcuts.getShortcut("MainWindow/aManageSets"));
    aEditTokens->setShortcuts(shortcuts.getShortcut("MainWindow/aEditTokens"));
    aOpenCustomFolder->setShortcuts(shortcuts.getShortcut("MainWindow/aOpenCustomFolder"));
    aCheckCardUpdates->setShortcuts(shortcuts.getShortcut("MainWindow/aCheckCardUpdates"));
    aStatusBar->setShortcuts(shortcuts.getShortcut("MainWindow/aStatusBar"));
}

void MainWindow::actOpenCustomFolder()
{
    QString dir = SettingsCache::instance().paths().getCustomPicsPath();
    QtUtils::openPathInFileManager(dir);
}

void MainWindow::actOpenCustomsetsFolder()
{
    QString dir = SettingsCache::instance().getCustomCardDatabasePath();
    QtUtils::openPathInFileManager(dir);
}

void MainWindow::actAddCustomSet()
{
    QFileDialog dialog(this, tr("Load sets/cards"), QDir::homePath());
    dialog.setNameFilters(MainWindow::fileNameFilters);
    if (!dialog.exec()) {
        return;
    }

    QString fullFilePath = dialog.selectedFiles().at(0);

    if (!QFile::exists(fullFilePath)) {
        QMessageBox::warning(this, tr("Load sets/cards"), tr("Selected file cannot be found."));
        return;
    }

    if (QFileInfo(fullFilePath).suffix() != "xml") // fileName = *.xml
    {
        QMessageBox::warning(this, tr("Load sets/cards"), tr("You can only import XML databases at this time."));
        return;
    }

    QDir dir = SettingsCache::instance().getCustomCardDatabasePath();
    int nextPrefix = getNextCustomSetPrefix(dir);

    bool res;

    QString fileName = QFileInfo(fullFilePath).fileName();
    if (fileName.compare("spoiler.xml", Qt::CaseInsensitive) == 0) {
        /*
         * If the file being added is "spoiler.xml"
         * then we'll want to overwrite the old version
         * and replace it with the new one
         */
        if (QFile::exists(dir.absolutePath() + "/spoiler.xml")) {
            QFile::remove(dir.absolutePath() + "/spoiler.xml");
        }

        res = QFile::copy(fullFilePath, dir.absolutePath() + "/spoiler.xml");
    } else {
        res = QFile::copy(fullFilePath, dir.absolutePath() + "/" + (nextPrefix > 9 ? "" : "0") +
                                            QString::number(nextPrefix) + "." + fileName);
    }

    if (res) {
        QMessageBox::information(
            this, tr("Load sets/cards"),
            tr("The new sets/cards have been added successfully.\nCockatrice will now reload the card database."));
        // Imported files can introduce sets the config has never seen.
        reloadCardDatabaseAndCheckSets();
    } else {
        QMessageBox::warning(this, tr("Load sets/cards"), tr("Sets/cards failed to import."));
    }
}

int MainWindow::getNextCustomSetPrefix(QDir dataDir)
{
    QStringList files = dataDir.entryList();
    int maxIndex = 0;

    QStringList::const_iterator filesIterator;
    for (filesIterator = files.constBegin(); filesIterator != files.constEnd(); ++filesIterator) {
        int fileIndex = (*filesIterator).split(".").at(0).toInt();
        if (fileIndex > maxIndex) {
            maxIndex = fileIndex;
        }
    }

    return maxIndex + 1;
}

void MainWindow::actReloadCardDatabase()
{
    const auto reloadOk1 = QtConcurrent::run([] {
        CardDatabaseManager::getInstance()->reloadCardDatabasesAndNotify();
        SettingsCache::instance().downloads().sync();
    });
}

void MainWindow::actManageSets()
{
    wndSets = new WndSets(this);
    wndSets->show();
}

void MainWindow::actEditTokens()
{
    DlgEditTokens dlg(this);
    dlg.exec();
    CardDatabaseManager::getInstance()->saveCustomTokensToFile();
}
