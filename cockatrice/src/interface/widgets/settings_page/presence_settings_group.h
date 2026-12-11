#ifndef COCKATRICE_PRESENCE_SETTINGS_GROUP_H
#define COCKATRICE_PRESENCE_SETTINGS_GROUP_H

#include <QCheckBox>
#include <QGroupBox>
#include <QLabel>
#include <qtmetamacros.h>

class DiscordPresenceSettings;
class QLineEdit;

/**
 * @brief The Discord Rich Presence opt-in and its optional application ID.
 *
 * The settings arrive by reference rather than through the SettingsCache, so the
 * controls can be exercised without a running client.
 */
class PresenceSettingsGroup : public QGroupBox
{
    Q_OBJECT
public:
    explicit PresenceSettingsGroup(DiscordPresenceSettings &settings, QWidget *parent = nullptr);

    void retranslateUi();

private:
    void storeApplicationId();

    DiscordPresenceSettings &settings;
    QCheckBox enabledCheckBox;
    QLabel applicationIdLabel;
    QLineEdit *applicationIdEdit;
    QLabel applicationIdNoteLabel;
};

#endif // COCKATRICE_PRESENCE_SETTINGS_GROUP_H
