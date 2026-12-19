#include "discord_presence_settings.h"

#include "libcockatrice/settings/settings_manager.h"

#include <QVariant>

class QObject;

DiscordPresenceSettings::DiscordPresenceSettings(const QString &settingPath, QObject *parent)
    : SettingsManager(settingPath + "discord_presence.ini", "discord_presence", QString(), parent)
{
}

bool DiscordPresenceSettings::getEnabled() const
{
    return getValue("enabled", QString(), QString(), false).toBool();
}

QString DiscordPresenceSettings::getApplicationId() const
{
    return getValue("applicationId", QString(), QString(), QString()).toString();
}

void DiscordPresenceSettings::setEnabled(bool value)
{
    if (value == getEnabled()) {
        return;
    }
    setValue(value, "enabled");
    emit enabledChanged(value);
}

void DiscordPresenceSettings::setApplicationId(const QString &value)
{
    const QString trimmed = value.trimmed();
    if (trimmed == getApplicationId()) {
        return;
    }
    setValue(trimmed, "applicationId");
    emit applicationIdChanged(trimmed);
}
