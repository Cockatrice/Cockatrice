/**
 * @file spoiler_background_updater.h
 * @ingroup Client
 */

#ifndef COCKATRICE_SPOILER_DOWNLOADER_H
#define COCKATRICE_SPOILER_DOWNLOADER_H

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
    /**
     * @brief Where the update is in its lifecycle.
     *
     * The phases replace the completed / cancelled / reloading booleans: a
     * terminal state is what used to be completed, Cancelling is what used to be
     * cancelled, and Reloading is what used to be reloading. CancellingReload keeps
     * the cancellation pending until the database worker, which cannot be aborted,
     * reports back.
     */
    enum class State
    {
        Idle,
        CheckingSeason,
        Downloading,
        Reloading,
        Cancelling,
        CancellingReload,
        Finished,
        Updated,
        Failed,
        SeasonEnded,
        Cancelled,
    };

    explicit SpoilerBackgroundUpdater(QObject *parent = nullptr, bool forceReload = false);

    [[nodiscard]] State getState() const
    {
        return state;
    }

    /**
     * @brief Whether the update may move from one state to another.
     *
     * Exposed so the transition table can be tested without a network reply.
     */
    [[nodiscard]] static bool canTransition(State from, State to)
    {
        switch (from) {
            case State::Idle:
                return to == State::CheckingSeason || to == State::Reloading || to == State::Cancelling ||
                       to == State::Finished;
            case State::CheckingSeason:
                return to == State::Downloading || to == State::Reloading || to == State::Cancelling ||
                       to == State::Failed || to == State::Finished;
            case State::Downloading:
                return to == State::Reloading || to == State::Cancelling || to == State::Failed ||
                       to == State::Finished;
            case State::Reloading:
                return to == State::Updated || to == State::SeasonEnded || to == State::Failed ||
                       to == State::Finished || to == State::CancellingReload;
            case State::Cancelling:
            case State::CancellingReload:
                return to == State::Cancelled;
            case State::Finished:
            case State::Updated:
            case State::Failed:
            case State::SeasonEnded:
            case State::Cancelled:
                return false;
        }
        return false;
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
    //! Outcome flag for the terminal notification; the lifecycle itself is state.
    bool seasonEnded = false;
    //! Whether this operation deletes the spoiler file instead of updating it.
    bool reloadOnly = false;
    State state = State::Idle;

    bool isCurrent() const;
    bool isTerminal() const;
    bool isCancelling() const;
    void setState(State next);
    void cancel();
    void finish(const QString &error = {}, bool updated = false);
    void downloadFromURL(const QUrl &url, bool saveResults);
    void reloadDatabase(bool updated);

signals:
    void spoilerCheckerDone();
    void spoilerUpdateFailed(const QString &message);
};

#endif // COCKATRICE_SPOILER_DOWNLOADER_H
