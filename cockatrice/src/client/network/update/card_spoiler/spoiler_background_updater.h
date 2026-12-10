/**
 * @file spoiler_background_updater.h
 * @ingroup Client
 */

#ifndef COCKATRICE_SPOILER_DOWNLOADER_H
#define COCKATRICE_SPOILER_DOWNLOADER_H

#include "spoiler_update_state.h"

#include <QByteArray>
#include <QLoggingCategory>
#include <QObject>
#include <QPointer>
#include <QString>
#include <qtmetamacros.h>

class QNetworkAccessManager;
class QNetworkReply;
class QSystemTrayIcon;
class QUrl;

inline Q_LOGGING_CATEGORY(SpoilerBackgroundUpdaterLog, "spoiler_background_updater");

class SpoilerBackgroundUpdater : public QObject
{
    Q_OBJECT
public:
    using State = SpoilerUpdateState;

    explicit SpoilerBackgroundUpdater(QObject *parent = nullptr, bool forceReload = false);

    [[nodiscard]] State getState() const
    {
        return state;
    }

    inline QString getCardUpdaterBinaryName()
    {
        return "oracle";
    }
    // Queues removal and reload; the application owns the returned updater and
    // deletes it on completion. Callers can connect its failure/completion signals.
    static SpoilerBackgroundUpdater *deleteSpoilerFile();
    // The operation currently running, if any. The updater outlives the page that
    // started it, so a reopened page uses this to observe the in-flight update.
    static SpoilerBackgroundUpdater *current();

private slots:
    void begin();
    void actDownloadFinishedSpoilersFile();
    void actCheckIfSpoilerSeasonEnabled();
    void cancelIfSettingsChanged();

private:
    const bool enabledAtStart;
    const bool forceReload;
    const QString targetPath;
    const quint64 operationId;
    QNetworkAccessManager *manager;
    QPointer<QNetworkReply> activeReply;
    QPointer<QSystemTrayIcon> notificationIcon;
    QByteArray spoilerData;
    bool seasonEnded = false; ///< outcome flag for the terminal notification, not a lifecycle stage
    bool reloadOnly = false;  ///< whether this operation deletes the spoiler file instead of updating it
    State state = State::Idle;

    bool isCurrent() const;
    bool isTerminal() const;
    bool isCancelling() const;
    void setState(State next);
    void cancel();
    void finish(const QString &error = {}, bool updated = false);
    /** @brief The terminal state `finish()` lands in; cancelling wins over every outcome. */
    [[nodiscard]] State terminalState(const QString &error, bool updated) const;
    void downloadFromURL(const QUrl &url, bool saveResults);
    void reloadDatabase(bool updated);

signals:
    void spoilerCheckerDone();
    void spoilerUpdateFailed(const QString &message);
};

#endif // COCKATRICE_SPOILER_DOWNLOADER_H
