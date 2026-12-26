#ifndef COCKATRICE_PRESENCE_SETTINGS_GROUP_H
#define COCKATRICE_PRESENCE_SETTINGS_GROUP_H

#include <QCheckBox>
#include <QGroupBox>
#include <QLabel>
#include <QString>
#include <qtmetamacros.h>

class DiscordPresenceSettings;
class QEvent;
class QLineEdit;

/**
 * @brief The Discord Rich Presence opt-in and its optional application ID.
 *
 * The settings arrive by reference rather than through the SettingsCache, so the
 * controls can be exercised without a running client. Publication needs an
 * application ID, resolved from the field or from @p compiledApplicationId; while
 * none resolves the note says so and the opt-in stays offered.
 */
class PresenceSettingsGroup : public QGroupBox
{
    Q_OBJECT
public:
    explicit PresenceSettingsGroup(DiscordPresenceSettings &settings,
                                   const QString &compiledApplicationId,
                                   QWidget *parent = nullptr);

    void retranslateUi();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void storeApplicationId();
    void updateAvailability();

    DiscordPresenceSettings &settings;
    QString compiledApplicationId;
    QCheckBox enabledCheckBox;
    QLabel applicationIdLabel;
    QLineEdit *applicationIdEdit;
    QLabel applicationIdNoteLabel;
};

#endif // COCKATRICE_PRESENCE_SETTINGS_GROUP_H
