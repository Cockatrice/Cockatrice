#ifndef FEEDBACK_SETTINGS_H
#define FEEDBACK_SETTINGS_H

#include "settings_manager.h"

#include <QString>
#include <qtmetamacros.h>

class QObject;

/**
 * @brief Local state of the anonymous feedback feature (file `feedback.ini`).
 *
 * Holds the per-install identifier that lets us recognise repeated reporters
 * without an account. Nothing here is ever sent on its own: the identifier is
 * included only in a report the user explicitly sends.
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

signals:
    void installIdChanged(const QString &installId);

public:
    explicit FeedbackSettings(const QString &settingPath, QObject *parent = nullptr);

private:
    FeedbackSettings(const FeedbackSettings &) = delete;
    FeedbackSettings &operator=(const FeedbackSettings &) = delete;
};

#endif // FEEDBACK_SETTINGS_H
