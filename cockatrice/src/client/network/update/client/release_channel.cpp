#include "release_channel.h"

#include "version_string.h"

#include <QByteArray>
#include <QDebug>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>
#include <QMap>
#include <QMessageLogger>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QRegularExpressionMatch>
#include <QUrl>
#include <QVariant>
#include <QVariantMap>
#include <QtGlobal>
#include <libcockatrice/network/network_manager.h>
#include <optional>
#include <qnamespace.h>
#include <qprocessordetection.h>

#if defined(Q_OS_MACOS)
#include <sys/sysctl.h>
#include <sys/types.h>
#endif

#define STABLERELEASE_URL "https://api.github.com/repos/Cockatrice/Cockatrice/releases/latest"
#define STABLEMANUALDOWNLOAD_URL "https://github.com/Cockatrice/Cockatrice/releases/latest"

#define BETARELEASE_URL "https://api.github.com/repos/Cockatrice/Cockatrice/releases"
#define BETAMANUALDOWNLOAD_URL "https://github.com/Cockatrice/Cockatrice/releases/"

#define TAG_COMMIT_URL "https://api.github.com/repos/Cockatrice/Cockatrice/commits/"
#define GIT_SHORT_HASH_LEN 7

namespace
{

#if defined(Q_OS_MACOS) || defined(Q_OS_WIN)
// QSysInfo::productVersion() is not guaranteed to start with a number, e.g. it returns
// "Server 2022" on Windows Server. Use the first numeric token as the major host version.
std::optional<int> getProductVersionMajor()
{
    const QString versionString = QSysInfo::productVersion();
    bool ok = false;
    static const QRegularExpression firstNumber(R"((\d+))");
    const auto match = firstNumber.match(versionString);
    const int version = match.hasMatch() ? match.captured(1).toInt(&ok) : 0;
    if (!ok) {
        qCWarning(ReleaseChannelLog) << "Unable to determine OS version from" << versionString;
        return std::nullopt;
    }
    return version;
}
#endif

} // namespace

ReleaseChannel::ReleaseChannel() : netMan(NetworkManagerFactory::create(this)), response(nullptr), lastRelease(nullptr)
{
}

ReleaseChannel::~ReleaseChannel()
{
    netMan->deleteLater();
}

void ReleaseChannel::checkForUpdates()
{
    QString releaseChannelUrl = getReleaseChannelUrl();
    qCInfo(ReleaseChannelLog) << "Searching for updates on the channel: " << releaseChannelUrl;
    response = netMan->get(QNetworkRequest(releaseChannelUrl));
    connect(response, &QNetworkReply::finished, this, &ReleaseChannel::releaseListFinished);
}

// Find assets compatible with host platform (Linux is not supported by in-client updater)
std::optional<int> ReleaseChannel::getTargetVersionForCurrentOS(const QString &fileName)
{
#if defined(Q_OS_WIN) && Q_PROCESSOR_WORDSIZE == 4
    // The published Windows assets are 64-bit only
    Q_UNUSED(fileName);
    return std::nullopt;
#endif

    const QRegularExpression *regex = nullptr;

    // Only platforms shipping updater assets (macOS, Windows) need the host version
    static const std::optional<int> systemVersion =
#if defined(Q_OS_MACOS) || defined(Q_OS_WIN)
        getProductVersionMajor();
#else
        std::nullopt;
#endif

    if (!systemVersion) {
        return std::nullopt;
    }

#if defined(Q_OS_MACOS)
    static const bool isIntel = [] {
        // QSysInfo does not go through translation layers
        // We need to use sysctl to reliably detect the underlying architecture
        char arch[255];
        size_t len = sizeof(arch);
        if (sysctlbyname("machdep.cpu.brand_string", arch, &len, nullptr, 0) == 0) {
            return QString::fromUtf8(arch).contains("Intel");
        }
        return false;
    }();

    // Apple (ARM) --> Cockatrice-3.0.0-macOS15.dmg
    // Apple (x86) --> Cockatrice-3.0.0-macOS15_Intel.dmg
    static const QRegularExpression macIntelRegex(R"(-macOS(\d+)_Intel\.[^.]+$)",
                                                  QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression macRegex(R"(-macOS(\d+)\.[^.]+$)", QRegularExpression::CaseInsensitiveOption);
    regex = isIntel ? &macIntelRegex : &macRegex;

#elif defined(Q_OS_WIN)
    // Windows (x86) --> Cockatrice-3.0.0-Windows10.exe
    static const QRegularExpression winRegex(R"(-(?:Win|Windows)(\d+)\.[^.]+$)",
                                             QRegularExpression::CaseInsensitiveOption);
    regex = &winRegex;

#else // if the OS doesn't fit one of the above #defines, then it will never match
    Q_UNUSED(fileName);
    return std::nullopt;
#endif

    // Any asset targeting an OS version up to the current host version works
    auto match = regex->match(fileName);
    if (!match.hasMatch()) {
        return std::nullopt;
    }
    const int targetVersion = match.captured(1).toInt();
    if (targetVersion > *systemVersion) {
        return std::nullopt;
    }
    return targetVersion;
}

// Pick newest targeted version (highest number) amongst all compatible ones
QString ReleaseChannel::findBestDownloadUrl(const QVariantList &assets)
{
    QString bestUrl;
    int bestVersion = -1;
    for (const auto &rawAsset : assets) {
        QVariantMap asset = rawAsset.toMap();
        QString name = asset["name"].toString();
        QString url = asset["browser_download_url"].toString();
        auto version = getTargetVersionForCurrentOS(name);
        if (!version) {
            continue;
        }
        if (*version > bestVersion) {
            bestVersion = *version;
            bestUrl = url;
        }
    }
    if (!bestUrl.isEmpty()) {
        qCInfo(ReleaseChannelLog) << "Best compatible asset=" << bestUrl;
    }
    return bestUrl;
}

QString StableReleaseChannel::getManualDownloadUrl() const
{
    return QString(STABLEMANUALDOWNLOAD_URL);
}

QString StableReleaseChannel::getName() const
{
    return tr("Default");
}

QString StableReleaseChannel::getReleaseChannelUrl() const
{
    return QString(STABLERELEASE_URL);
}

void StableReleaseChannel::releaseListFinished()
{
    auto *reply = static_cast<QNetworkReply *>(sender());
    QJsonParseError parseError{};
    QJsonDocument jsonResponse = QJsonDocument::fromJson(reply->readAll(), &parseError);
    reply->deleteLater();
    if (parseError.error != QJsonParseError::NoError) {
        qCWarning(ReleaseChannelLog) << "No reply received from the release update server.";
        emit error(tr("No reply received from the release update server."));
        return;
    }

    QVariantMap resultMap = jsonResponse.toVariant().toMap();
    if (!(resultMap.contains("name") && resultMap.contains("html_url") && resultMap.contains("tag_name") &&
          resultMap.contains("published_at"))) {
        qCWarning(ReleaseChannelLog) << "Invalid received from the release update server:" << resultMap;
        emit error(tr("Invalid reply received from the release update server."));
        return;
    }

    if (!lastRelease) {
        lastRelease = new Release;
    }

    lastRelease->setName(resultMap["name"].toString());
    lastRelease->setDescriptionUrl(resultMap["html_url"].toString());
    lastRelease->setPublishDate(resultMap["published_at"].toDate());
    lastRelease->setChangelog(resultMap["body"].toString());

    const QString downloadUrl = findBestDownloadUrl(resultMap["assets"].toList());
    if (!downloadUrl.isEmpty()) {
        lastRelease->setDownloadUrl(downloadUrl);
    }

    QString shortHash = lastRelease->getCommitHash().left(GIT_SHORT_HASH_LEN);
    QString myHash = QString(VERSION_COMMIT);
    qCInfo(ReleaseChannelLog) << "Current hash=" << myHash << "update hash=" << shortHash;

    qCInfo(ReleaseChannelLog) << "Got reply from release server, name=" << lastRelease->getName()
                              << "date=" << lastRelease->getPublishDate() << "notes=" << lastRelease->getDescriptionUrl();

    const QString &tagName = resultMap["tag_name"].toString();
    QString tagUrl = QString(TAG_COMMIT_URL) + tagName;
    qCInfo(ReleaseChannelLog) << "Searching for commit hash corresponding to stable channel tag: " << tagName;
    response = netMan->get(QNetworkRequest(tagUrl));
    connect(response, &QNetworkReply::finished, this, &StableReleaseChannel::tagListFinished);
}

void StableReleaseChannel::tagListFinished()
{
    auto *reply = static_cast<QNetworkReply *>(sender());
    QJsonParseError parseError{};
    QJsonDocument jsonResponse = QJsonDocument::fromJson(reply->readAll(), &parseError);
    reply->deleteLater();
    if (parseError.error != QJsonParseError::NoError) {
        qCWarning(ReleaseChannelLog) << "No reply received from the GitHub API.";
        emit error(tr("No reply received from the GitHub API."));
        return;
    }

    QVariantMap resultMap = jsonResponse.toVariant().toMap();
    if (!resultMap.contains("sha")) {
        emit error(tr("Invalid reply received from the GitHub API."));
        return;
    }

    lastRelease->setCommitHash(resultMap["sha"].toString());
    qCInfo(ReleaseChannelLog) << "Got reply from GitHub API, commit=" << lastRelease->getCommitHash();

    QString shortHash = lastRelease->getCommitHash().left(GIT_SHORT_HASH_LEN);
    QString myHash = QString(VERSION_COMMIT);
    qCInfo(ReleaseChannelLog) << "Current hash=" << myHash << "update hash=" << shortHash;
    const bool needToUpdate = (QString::compare(shortHash, myHash, Qt::CaseInsensitive) != 0);

    emit finishedCheck(needToUpdate, lastRelease->isCompatibleVersionFound(), lastRelease);
}

void StableReleaseChannel::fileListFinished()
{
    // Only implemented to satisfy interface
}

QString BetaReleaseChannel::getManualDownloadUrl() const
{
    return QString(BETAMANUALDOWNLOAD_URL);
}

QString BetaReleaseChannel::getName() const
{
    return tr("Beta");
}

QString BetaReleaseChannel::getReleaseChannelUrl() const
{
    return QString(BETARELEASE_URL);
}

void BetaReleaseChannel::releaseListFinished()
{
    auto *reply = static_cast<QNetworkReply *>(sender());
    QByteArray jsonData = reply->readAll();
    reply->deleteLater();

    QJsonDocument doc = QJsonDocument::fromJson(jsonData);
    QJsonArray array = doc.array();

    /*
     * Get the latest release on GitHub
     * This can be either a pre-release or a published release
     * depending on timing. Both are acceptable.
     */
    QVariantMap resultMap = array.at(0).toObject().toVariantMap();

    if (array.empty() || resultMap.empty()) {
        qCWarning(ReleaseChannelLog) << "No reply received from the release update server:" << QString(jsonData);
        emit error(tr("No reply received from the release update server."));
        return;
    }

    // Make sure resultMap has all elements we'll need
    if (!resultMap.contains("assets") || !resultMap.contains("author") || !resultMap.contains("tag_name") ||
        !resultMap.contains("html_url") || !resultMap.contains("published_at")) {
        qCWarning(ReleaseChannelLog) << "Invalid received from the release update server:" << resultMap;
        emit error(tr("Invalid reply received from the release update server."));
        return;
    }

    if (lastRelease == nullptr) {
        lastRelease = new Release;
    }

    lastRelease->setName(resultMap["tag_name"].toString());
    lastRelease->setDescriptionUrl(resultMap["html_url"].toString());
    lastRelease->setPublishDate(resultMap["published_at"].toDate());
    lastRelease->setChangelog(resultMap["body"].toString());
    qCInfo(ReleaseChannelLog) << "Got reply from release server, size=" << resultMap.size()
                              << "name=" << lastRelease->getName() << "date=" << lastRelease->getPublishDate()
                              << "notes=" << lastRelease->getDescriptionUrl();

    const QString downloadUrl = findBestDownloadUrl(resultMap["assets"].toList());
    if (!downloadUrl.isEmpty()) {
        lastRelease->setDownloadUrl(downloadUrl);
    }

    const QString tagName = resultMap["tag_name"].toString();
    const QString tagUrl = QString(TAG_COMMIT_URL) + tagName;
    qCInfo(ReleaseChannelLog) << "Searching for commit hash corresponding to beta channel tag: " << tagName;
    response = netMan->get(QNetworkRequest(tagUrl));
    connect(response, &QNetworkReply::finished, this, &BetaReleaseChannel::tagListFinished);
}

void BetaReleaseChannel::tagListFinished()
{
    auto *reply = static_cast<QNetworkReply *>(sender());
    QJsonParseError parseError{};
    QJsonDocument jsonResponse = QJsonDocument::fromJson(reply->readAll(), &parseError);
    reply->deleteLater();

    if (parseError.error != QJsonParseError::NoError) {
        qCWarning(ReleaseChannelLog) << "No reply received from the beta tag update server.";
        emit error(tr("No reply received from the tag update server."));
        return;
    }

    QVariantMap resultMap = jsonResponse.toVariant().toMap();
    if (!resultMap.contains("sha")) {
        emit error(tr("Invalid reply received from the GitHub API."));
        return;
    }

    lastRelease->setCommitHash(resultMap["sha"].toString());

    const QString shortHash = lastRelease->getCommitHash().left(GIT_SHORT_HASH_LEN);
    const QString myHash = QString(VERSION_COMMIT);
    const bool needToUpdate = (QString::compare(shortHash, myHash, Qt::CaseInsensitive) != 0);

    emit finishedCheck(needToUpdate, lastRelease->isCompatibleVersionFound(), lastRelease);
}

void BetaReleaseChannel::fileListFinished()
{
    auto *reply = static_cast<QNetworkReply *>(sender());
    QJsonParseError parseError{};
    QJsonDocument jsonResponse = QJsonDocument::fromJson(reply->readAll(), &parseError);
    reply->deleteLater();
    if (parseError.error != QJsonParseError::NoError) {
        qCWarning(ReleaseChannelLog) << "No reply received from the file update server.";
        emit error(tr("No reply received from the file update server."));
        return;
    }

    QVariantList resultList = jsonResponse.toVariant().toList();
    QString shortHash = lastRelease->getCommitHash().left(GIT_SHORT_HASH_LEN);
    QString myHash = QString(VERSION_COMMIT);
    qCInfo(ReleaseChannelLog) << "Current hash=" << myHash << "update hash=" << shortHash;

    bool needToUpdate = (QString::compare(shortHash, myHash, Qt::CaseInsensitive) != 0);
    bool compatibleVersion = false;

    QString downloadUrl = findBestDownloadUrl(resultList);
    if (!downloadUrl.isEmpty()) {
        compatibleVersion = true;
        lastRelease->setDownloadUrl(downloadUrl);
    }

    emit finishedCheck(needToUpdate, compatibleVersion, lastRelease);
}
