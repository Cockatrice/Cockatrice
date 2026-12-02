#include "update_downloader.h"

#include <QDir>
#include <QFileInfo>
#include <QIODevice>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QSaveFile>
#include <QTemporaryDir>
#include <QUrl>
#include <QVariant>
#include <libcockatrice/network/network_manager.h>
#include <utility>

UpdateDownloader::UpdateDownloader(QObject *parent) : QObject(parent)
{
    netMan = NetworkManagerFactory::create(this);
    // The dialog owns this object for its whole lifetime, so one connection covers
    // every transfer. beginDownload() used to add another one per download.
    connect(this, &UpdateDownloader::stopDownload, this, &UpdateDownloader::cancelDownload);
}

bool UpdateDownloader::canTransition(State from, State to)
{
    switch (from) {
        case State::Idle:
            return to == State::Downloading;
        case State::Downloading:
            // Downloading -> Downloading is a restart that supersedes the current reply.
            return to == State::Downloading || to == State::Cancelling || to == State::Finished || to == State::Failed;
        case State::Cancelling:
            return to == State::Cancelled || to == State::Downloading;
        case State::Finished:
        case State::Failed:
        case State::Cancelled:
            return to == State::Downloading;
    }
    return false;
}

void UpdateDownloader::setState(State next)
{
    // Every edge is listed in canTransition(); a call that is not legal is a bug in
    // this class, not a condition a caller can recover from. Release builds still
    // assign so a missed assert cannot strand the machine.
    Q_ASSERT(canTransition(state, next));
    state = next;
}

void UpdateDownloader::fail(const QString &message)
{
    setState(State::Failed);
    emit error(message);
}

void UpdateDownloader::forgetReply()
{
    if (response != nullptr) {
        response->deleteLater();
        response = nullptr;
    }
}

void UpdateDownloader::abortReply()
{
    if (auto *old = std::exchange(response, nullptr)) {
        old->abort();
        old->deleteLater();
    }
}

void UpdateDownloader::beginDownload(QUrl downloadUrl)
{
    // Save the original URL because we need it for the filename
    if (originalUrl.isEmpty()) {
        originalUrl = downloadUrl;
    }

    // A transfer that is still in flight is superseded; its late signals are dropped
    // by the sender checks in the slots.
    abortReply();
    setState(State::Downloading);

    // The transfer timeout comes from the manager (NetworkManagerFactory).
    response = netMan->get(QNetworkRequest(downloadUrl));
    connect(response, &QNetworkReply::finished, this, &UpdateDownloader::fileFinished);
    connect(response, &QNetworkReply::errorOccurred, this, &UpdateDownloader::downloadError);
    connect(response, &QNetworkReply::downloadProgress, this, &UpdateDownloader::downloadProgress);
}

void UpdateDownloader::downloadError(QNetworkReply::NetworkError networkError)
{
    // A reply that was superseded by beginDownload(), already failed, or belongs to a
    // cancel the user asked for must not be reported against the current transfer.
    if (state != State::Downloading || response == nullptr || sender() != response) {
        return;
    }

    // A transfer timeout aborts the reply, so it arrives as OperationCanceledError.
    // A cancel the user asked for arrives in Cancelling and never reaches this point.
    if (networkError == QNetworkReply::OperationCanceledError) {
        fail(tr("The download timed out. Check your connection and try again."));
        return;
    }

    fail(response->errorString());
}

void UpdateDownloader::cancelDownload()
{
    if (state != State::Downloading || response == nullptr) {
        return;
    }

    setState(State::Cancelling);
    response->abort();
}

void UpdateDownloader::fileFinished()
{
    // An aborted, superseded reply also emits finished(). Only the reply currently
    // stored in response may be consumed.
    if (response == nullptr || sender() != response) {
        return;
    }

    // The user asked for this abort, so its finished() is not an outcome to report.
    if (state == State::Cancelling) {
        forgetReply();
        setState(State::Cancelled);
        return;
    }

    // errorOccurred normally reports this first; keep the check for errors that only
    // surface when the reply finishes.
    if (response->error() != QNetworkReply::NoError) {
        downloadError(response->error());
        forgetReply();
        return;
    }

    // Give the update its own private directory. The name is unpredictable, so a
    // local user cannot pre-create or symlink the path, and the original file
    // name (including the installer suffix) is preserved inside it.
    QTemporaryDir downloadDir(QDir::temp().filePath(QStringLiteral("cockatrice-update-XXXXXX")));
    if (!downloadDir.isValid()) {
        fail(tr("Could not create a temporary directory for the download."));
        forgetReply();
        return;
    }
    downloadDir.setAutoRemove(false);

    const QString remoteName = QFileInfo(originalUrl.path()).fileName();
    const QString fileName = downloadDir.filePath(remoteName.isEmpty() ? QStringLiteral("update") : remoteName);

    QSaveFile file(fileName);
    if (!file.open(QIODevice::WriteOnly)) {
        downloadDir.remove();
        fail(tr("Could not open the file for writing: %1").arg(file.errorString()));
        forgetReply();
        return;
    }

    const QByteArray data = response->readAll();
    if (file.write(data) != data.size()) {
        file.cancelWriting();
        downloadDir.remove();
        fail(tr("Could not write the downloaded file to disk."));
        forgetReply();
        return;
    }

    if (!file.commit()) {
        downloadDir.remove();
        fail(tr("Could not save the downloaded file: %1").arg(file.errorString()));
        forgetReply();
        return;
    }

    forgetReply();
    setState(State::Finished);

    // Emit the success signal with a URL to the download file
    emit downloadSuccessful(QUrl::fromLocalFile(fileName));
}

void UpdateDownloader::downloadProgress(qint64 bytesRead, qint64 totalBytes)
{
    emit progressMade(bytesRead, totalBytes);
}
