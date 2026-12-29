#include "tabs_settings.h"

#include "libcockatrice/settings/settings_manager.h"

#include <QSharedPointer>
#include <QVariant>

class QObject;

TabsSettings::TabsSettings(const QString &settingPath, QObject *parent)
    : SettingsManager(settingPath + "tabs.ini", "tabs", QString(), parent)
{
}

int TabsSettings::getStartupTabIndex() const
{
    return getValue("startupTab", QString(), QString(), StartupTab::StartupTabHome).toInt();
}

QString TabsSettings::getStartupServerHost() const
{
    return getValue("startupServerHost", QString(), QString(), QString()).toString();
}

QString TabsSettings::getStartupServerPort() const
{
    return getValue("startupServerPort", QString(), QString(), QString()).toString();
}

QString TabsSettings::getStartupRoomName() const
{
    return getValue("startupRoomName", QString(), QString(), QString()).toString();
}

bool TabsSettings::getTabVisualDeckStorageOpen() const
{
    return getValue("visualDeckStorage", QString(), QString(), true).toBool();
}

bool TabsSettings::getTabVisualDatabaseDisplayOpen() const
{
    return getValue("visualDatabaseDisplay", QString(), QString(), true).toBool();
}

bool TabsSettings::getTabEdhRecOpen() const
{
    return getValue("edhrec", QString(), QString(), false).toBool();
}

bool TabsSettings::getTabArchidektOpen() const
{
    return getValue("archidekt", QString(), QString(), false).toBool();
}

bool TabsSettings::getTabServerOpen() const
{
    return getValue("server", QString(), QString(), true).toBool();
}

bool TabsSettings::getTabAccountOpen() const
{
    return getValue("account", QString(), QString(), true).toBool();
}

bool TabsSettings::getTabDeckStorageOpen() const
{
    return getValue("deckStorage", QString(), QString(), true).toBool();
}

bool TabsSettings::getTabReplaysOpen() const
{
    return getValue("replays", QString(), QString(), true).toBool();
}

bool TabsSettings::getTabAdminOpen() const
{
    return getValue("admin", QString(), QString(), true).toBool();
}

bool TabsSettings::getTabLogOpen() const
{
    return getValue("log", QString(), QString(), true).toBool();
}

void TabsSettings::setStartupTabIndex(int value)
{
    if (getStartupTabIndex() == value) {
        return;
    }
    setValue(value, "startupTab");
    emit startupTabIndexChanged(value);
}

void TabsSettings::setStartupServerHost(const QString &host)
{
    if (getStartupServerHost() == host) {
        return;
    }
    setValue(host, "startupServerHost");
    emit startupServerHostChanged(host);
}

void TabsSettings::setStartupServerPort(const QString &port)
{
    if (getStartupServerPort() == port) {
        return;
    }
    setValue(port, "startupServerPort");
    emit startupServerPortChanged(port);
}

void TabsSettings::setStartupRoomName(const QString &roomName)
{
    if (getStartupRoomName() == roomName) {
        return;
    }
    setValue(roomName, "startupRoomName");
    emit startupRoomNameChanged(roomName);
}

bool TabsSettings::getTabReportOpen() const
{
    return getValue("report", QString(), QString(), false).toBool();
}

bool TabsSettings::getTabModerationOpen() const
{
    return getValue("moderation", QString(), QString(), false).toBool();
}

bool TabsSettings::getTabCardArtRulesOpen() const
{
    return getValue("cardArtRules", QString(), QString(), false).toBool();
}

void TabsSettings::setTabVisualDeckStorageOpen(bool value)
{
    setValue(value, "visualDeckStorage");
}

void TabsSettings::setTabVisualDatabaseDisplayOpen(bool value)
{
    setValue(value, "visualDatabaseDisplay");
}

void TabsSettings::setTabEdhRecOpen(bool value)
{
    setValue(value, "edhrec");
}

void TabsSettings::setTabArchidektOpen(bool value)
{
    setValue(value, "archidekt");
}

void TabsSettings::setTabServerOpen(bool value)
{
    setValue(value, "server");
}

void TabsSettings::setTabAccountOpen(bool value)
{
    setValue(value, "account");
}

void TabsSettings::setTabDeckStorageOpen(bool value)
{
    setValue(value, "deckStorage");
}

void TabsSettings::setTabReplaysOpen(bool value)
{
    setValue(value, "replays");
}

void TabsSettings::setTabAdminOpen(bool value)
{
    setValue(value, "admin");
}

void TabsSettings::setTabLogOpen(bool value)
{
    setValue(value, "log");
}

void TabsSettings::setTabReportOpen(bool value)
{
    setValue(value, "report");
}

void TabsSettings::setTabModerationOpen(bool value)
{
    setValue(value, "moderation");
}

void TabsSettings::setTabCardArtRulesOpen(bool value)
{
    setValue(value, "cardArtRules");
}
