#ifndef DISCORD_PRESENCE_SETTINGS_H
#define DISCORD_PRESENCE_SETTINGS_H

#include "settings_manager.h"

#include <QString>
#include <qtmetamacros.h>

class QObject;

/**
 * @brief Opt-in settings for the Discord Rich Presence client.
 *
 * The client ships disabled and without an application ID, so a build that does
 * not configure one stays completely inert.
 */
class DiscordPresenceSettings : public SettingsManager
{
    Q_OBJECT
    friend class SettingsCache;

public:
    [[nodiscard]] bool getEnabled() const;
    [[nodiscard]] QString getApplicationId() const;

    void setEnabled(bool value);
    void setApplicationId(const QString &value);

signals:
    void enabledChanged(bool enabled);
    void applicationIdChanged(const QString &applicationId);

public:
    explicit DiscordPresenceSettings(const QString &settingPath, QObject *parent = nullptr);

private:
    DiscordPresenceSettings(const DiscordPresenceSettings & /*other*/);
};

#endif // DISCORD_PRESENCE_SETTINGS_H
