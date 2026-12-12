#include "feedback_settings.h"

#include <QSettings>

namespace
{
constexpr auto ROOT_GROUP = "feedback";
} // namespace

FeedbackSettings::FeedbackSettings(const QString &settingPath, QObject *parent)
    : SettingsManager(settingPath + "feedback.ini", QString(), QString(), parent)
{
}

QString FeedbackSettings::getInstallId() const
{
    return getValue(QStringLiteral("installId"), ROOT_GROUP, QString(), QString()).toString();
}

void FeedbackSettings::setInstallId(const QString &installId)
{
    setValue(installId, QStringLiteral("installId"), ROOT_GROUP);
    emit installIdChanged(installId);
}

QStringList FeedbackSettings::getSendTimestamps() const
{
    return getValue(QStringLiteral("sendTimestamps"), ROOT_GROUP, QString(), QStringList()).toStringList();
}

void FeedbackSettings::setSendTimestamps(const QStringList &timestamps)
{
    setValue(timestamps, QStringLiteral("sendTimestamps"), ROOT_GROUP);
}
