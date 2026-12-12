#ifndef FEEDBACK_SETTINGS_H
#define FEEDBACK_SETTINGS_H

#include "settings_manager.h"

#include <QString>
#include <QStringList>
#include <qtmetamacros.h>

class QObject;

/**
 * @brief Local state of the anonymous feedback feature (file `feedback.ini`).
 *
 * Holds the per-install identifier that lets us recognise repeated reporters
 * without an account, and the timestamps of the reports already sent, which the
 * client-side rate limiter reads. Nothing here is ever sent on its own: the
 * identifier is included only in a report the user explicitly sends.
 */
class FeedbackSettings : public SettingsManager
{
    Q_OBJECT
    friend class SettingsCache;

public:
    /**
     * @brief The random per-install identifier, or an empty string before one has
     * been generated. FeedbackIdentity fills it on first use.
     */
    [[nodiscard]] QString getInstallId() const;
    void setInstallId(const QString &installId);

    /**
     * @brief ISO-8601 UTC strings of the reports already sent, oldest first.
     */
    [[nodiscard]] QStringList getSendTimestamps() const;
    void setSendTimestamps(const QStringList &timestamps);

signals:
    void installIdChanged(const QString &installId);

public:
    explicit FeedbackSettings(const QString &settingPath, QObject *parent = nullptr);

private:
    FeedbackSettings(const FeedbackSettings &) = delete;
    FeedbackSettings &operator=(const FeedbackSettings &) = delete;
};

#endif // FEEDBACK_SETTINGS_H
