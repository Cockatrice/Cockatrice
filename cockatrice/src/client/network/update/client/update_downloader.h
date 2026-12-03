/**
 * @file update_downloader.h
 * @ingroup ClientUpdate
 *
 * Downloads the client update file. The transfer is an explicit state machine so a
 * superseded reply, a transfer timeout and a cancel the user asked for cannot be
 * mistaken for one another: only a reply in Downloading may be consumed, and only a
 * request the user cancelled lands in Cancelled instead of Failed.
 */
//! \todo Document this file.

#ifndef COCKATRICE_UPDATEDOWNLOADER_H
#define COCKATRICE_UPDATEDOWNLOADER_H

#include <QNetworkReply>
#include <QObject>
#include <QString>
#include <QUrl>
#include <QtGlobal>
#include <qtmetamacros.h>

class QNetworkAccessManager;

class UpdateDownloader : public QObject
{
    Q_OBJECT
public:
    /**
     * @brief Where the transfer is in its lifetime.
     *
     * Idle is the state before the first beginDownload(). Finished, Failed and
     * Cancelled are terminal until the next beginDownload() starts Downloading
     * again, but they stay distinct so the outcome is readable after the fact.
     */
    enum class State
    {
        Idle,
        Downloading,
        Cancelling,
        Finished,
        Failed,
        Cancelled,
    };

    explicit UpdateDownloader(QObject *parent);

    /**
     * @brief Starts a transfer and supersedes any reply still in flight.
     *
     * A cancelled or failed download can be restarted on the same object, and late
     * signals from the superseded reply are dropped instead of reported.
     */
    void beginDownload(QUrl url);

    [[nodiscard]] State getState() const
    {
        return state;
    }

    /**
     * @brief Whether the machine may move from one state to another.
     *
     * Public so the transition table can be tested without a network reply.
     */
    [[nodiscard]] static bool canTransition(State from, State to);

signals:
    void downloadSuccessful(QUrl filepath);
    void progressMade(qint64 bytesRead, qint64 totalBytes);
    void error(QString errorString);
    void stopDownload();

private:
    void setState(State next);
    void fail(const QString &message);

    /** @brief Drops the current reply after it finished. The object is only deleted later. */
    void forgetReply();

    /** @brief Aborts and drops a reply that may still be in flight. */
    void abortReply();

    QUrl originalUrl;
    QNetworkAccessManager *netMan;
    QNetworkReply *response = nullptr;
    State state = State::Idle;

private slots:
    void fileFinished();
    void downloadProgress(qint64 bytesRead, qint64 totalBytes);
    void downloadError(QNetworkReply::NetworkError);
    void cancelDownload();
};

#endif // COCKATRICE_UPDATEDOWNLOADER_H
