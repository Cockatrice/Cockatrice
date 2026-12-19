#include "presence_settings_group.h"

#include "../../../client/presence/discord_presence_identity.h"

#include <QGridLayout>
#include <QKeyEvent>
#include <QLineEdit>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QStringLiteral>
#include <libcockatrice/settings/discord_presence_settings.h>
#include <libcockatrice/utility/macros.h>

namespace
{
/// Discord snowflake IDs for applications are 17 to 20 decimal digits; empty is "not set".
const QRegularExpression &applicationIdPattern()
{
    static const QRegularExpression pattern(QStringLiteral("^$|^[0-9]{17,20}$"));
    return pattern;
}
} // namespace

PresenceSettingsGroup::PresenceSettingsGroup(DiscordPresenceSettings &settings,
                                             const QString &compiledApplicationId,
                                             QWidget *parent)
    : QGroupBox(parent), settings(settings), compiledApplicationId(compiledApplicationId.trimmed())
{
    setObjectName(QStringLiteral("presenceSettingsGroup"));

    enabledCheckBox.setObjectName(QStringLiteral("presenceEnabledCheckBox"));
    enabledCheckBox.setChecked(settings.getEnabled());
    connect(&enabledCheckBox, &QCheckBox::QT_STATE_CHANGED, &settings, &DiscordPresenceSettings::setEnabled);
    // The menu action is a second editor of the same flag; reflect it here too.
    connect(&settings, &DiscordPresenceSettings::enabledChanged, &enabledCheckBox, &QCheckBox::setChecked);

    applicationIdEdit = new QLineEdit(settings.getApplicationId(), this);
    applicationIdEdit->setObjectName(QStringLiteral("presenceApplicationIdEdit"));
    applicationIdEdit->setClearButtonEnabled(true);
    // The field stays editable while presence is paused, otherwise a runtime ID could
    // never be entered.
    applicationIdEdit->setValidator(new QRegularExpressionValidator(applicationIdPattern(), this));
    connect(applicationIdEdit, &QLineEdit::editingFinished, this, &PresenceSettingsGroup::storeApplicationId);
    // QLineEdit suppresses editingFinished and returnPressed on Return while the validator
    // says the text is not acceptable, so Return needs its own route to the revert.
    applicationIdEdit->installEventFilter(this);
    applicationIdLabel.setBuddy(applicationIdEdit);

    applicationIdNoteLabel.setObjectName(QStringLiteral("presenceApplicationIdNoteLabel"));
    applicationIdNoteLabel.setWordWrap(true);

    auto *grid = new QGridLayout;
    grid->addWidget(&enabledCheckBox, 0, 0, 1, 2);
    grid->addWidget(&applicationIdLabel, 1, 0);
    grid->addWidget(applicationIdEdit, 1, 1);
    grid->addWidget(&applicationIdNoteLabel, 2, 1);
    setLayout(grid);

    connect(&settings, &DiscordPresenceSettings::enabledChanged, this, &PresenceSettingsGroup::updateAvailability);
    connect(&settings, &DiscordPresenceSettings::applicationIdChanged, this,
            &PresenceSettingsGroup::updateAvailability);

    retranslateUi();
}

void PresenceSettingsGroup::storeApplicationId()
{
    const QString candidate = applicationIdEdit->text().trimmed();
    // Only a complete, well-formed ID is stored; an unacceptable entry reverts to
    // whatever the manager already holds.
    if (applicationIdPattern().match(candidate).hasMatch()) {
        settings.setApplicationId(candidate);
    }
    applicationIdEdit->setText(settings.getApplicationId());
}

bool PresenceSettingsGroup::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == applicationIdEdit && event->type() == QEvent::KeyPress) {
        const int key = static_cast<QKeyEvent *>(event)->key();
        if (key == Qt::Key_Return || key == Qt::Key_Enter) {
            // QLineEdit only emits editingFinished for acceptable text, so the revert
            // for a malformed entry has to happen here.
            storeApplicationId();
        }
    }
    return QGroupBox::eventFilter(watched, event);
}

void PresenceSettingsGroup::updateAvailability()
{
    const QString resolved = resolveDiscordApplicationId(settings.getApplicationId(), compiledApplicationId);
    const bool usable = !resolved.isEmpty();

    // The opt-in stays offered and editable in every state. It is the user's choice,
    // it is the single source of truth for publication, and a missing application ID
    // only pauses the effect - it must never strand the flag on with no way back.
    if (usable) {
        applicationIdNoteLabel.setText(
            tr("17 to 20 digits. Leaving it empty falls back to the application ID this build was configured "
               "with, if any."));
        return;
    }

    const QString paused = tr("Presence is paused: this build has no Discord application ID. "
                              "Paste a 17-20 digit ID below.");
    applicationIdNoteLabel.setText(
        settings.getEnabled() ? paused + QStringLiteral(" ") + tr("Publication resumes once an ID is set.") : paused);
}

void PresenceSettingsGroup::retranslateUi()
{
    setTitle(tr("Discord Rich Presence"));
    enabledCheckBox.setText(tr("Publish my &activity to Discord"));
    applicationIdLabel.setText(tr("Application &ID:"));
    applicationIdEdit->setPlaceholderText(tr("Discord application ID"));
    updateAvailability();
}
