#include "presence_settings_group.h"

#include <QGridLayout>
#include <QLineEdit>
#include <QStringLiteral>
#include <libcockatrice/settings/discord_presence_settings.h>
#include <libcockatrice/utility/macros.h>

PresenceSettingsGroup::PresenceSettingsGroup(DiscordPresenceSettings &settings, QWidget *parent)
    : QGroupBox(parent), settings(settings)
{
    enabledCheckBox.setObjectName(QStringLiteral("presenceEnabledCheckBox"));
    enabledCheckBox.setChecked(settings.getEnabled());
    connect(&enabledCheckBox, &QCheckBox::QT_STATE_CHANGED, &settings, &DiscordPresenceSettings::setEnabled);
    // The menu action is a second editor of the same flag; reflect it here too.
    connect(&settings, &DiscordPresenceSettings::enabledChanged, &enabledCheckBox, &QCheckBox::setChecked);

    applicationIdEdit = new QLineEdit(settings.getApplicationId(), this);
    applicationIdEdit->setObjectName(QStringLiteral("presenceApplicationIdEdit"));
    applicationIdEdit->setClearButtonEnabled(true);
    connect(applicationIdEdit, &QLineEdit::editingFinished, this, &PresenceSettingsGroup::storeApplicationId);
    applicationIdLabel.setBuddy(applicationIdEdit);

    applicationIdNoteLabel.setWordWrap(true);

    auto *grid = new QGridLayout;
    grid->addWidget(&enabledCheckBox, 0, 0, 1, 2);
    grid->addWidget(&applicationIdLabel, 1, 0);
    grid->addWidget(applicationIdEdit, 1, 1);
    grid->addWidget(&applicationIdNoteLabel, 2, 1);
    setLayout(grid);

    retranslateUi();
}

void PresenceSettingsGroup::storeApplicationId()
{
    settings.setApplicationId(applicationIdEdit->text());
    // Show what the manager actually stored, which is the trimmed value.
    applicationIdEdit->setText(settings.getApplicationId());
}

void PresenceSettingsGroup::retranslateUi()
{
    setTitle(tr("Discord Rich Presence"));
    enabledCheckBox.setText(tr("Publish my &activity to Discord"));
    applicationIdLabel.setText(tr("Application &ID:"));
    applicationIdEdit->setPlaceholderText(tr("Discord application ID"));
    applicationIdNoteLabel.setText(
        tr("Optional. Leave this empty to use the application ID that a packaged build ships with."));
}
