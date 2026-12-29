#include "feedback_identity.h"

#include <QUuid>
#include <libcockatrice/settings/feedback_settings.h>

FeedbackIdentity::FeedbackIdentity(FeedbackSettings &_settings) : settings(_settings)
{
}

QString FeedbackIdentity::id()
{
    QString installId = settings.getInstallId();
    if (installId.isEmpty()) {
        installId = QUuid::createUuid().toString(QUuid::WithoutBraces);
        settings.setInstallId(installId);
    }
    return installId;
}

void FeedbackIdentity::reset()
{
    settings.setInstallId(QUuid::createUuid().toString(QUuid::WithoutBraces));
}

QString FeedbackIdentity::display() const
{
    return settings.getInstallId().left(8);
}
