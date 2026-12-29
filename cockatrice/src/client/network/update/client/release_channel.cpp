#include "release_channel.h"

#include "release_history.h"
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

#define RELEASES_URL "https://api.github.com/repos/Cockatrice/Cockatrice/releases?per_page=100"
#define STABLERELEASE_URL RELEASES_URL
#define STABLEMANUALDOWNLOAD_URL "https://github.com/Cockatrice/Cockatrice/releases/latest"

#define BETARELEASE_URL RELEASES_URL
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

QString StableReleaseChannel::getDescription() const
{
    return tr("The Default channel follows stable releases: fully tested and recommended for most users.");
}

QString StableReleaseChannel::getReleaseChannelUrl() const
{
    return QString(STABLERELEASE_URL);
}

bool ReleaseChannel::isValidReleaseMap(const QVariantMap &map)
{
    return map.contains("assets") && map.contains("name") && map.contains("tag_name") && map.contains("published_at") &&
           map.contains("html_url");
}

void ReleaseChannel::populateRelease(Release &release, const QVariantMap &map)
{
    const QString tagName = map["tag_name"].toString();
    const QString releaseName = map["name"].toString();
    release.setName(releaseName.isEmpty() ? tagName : releaseName);
    release.setTagName(tagName);
    release.setDescriptionUrl(map["html_url"].toString());
    release.setPublishDate(map["published_at"].toDate());
    release.setChangelog(map["body"].toString());

    const QString downloadUrl = findBestDownloadUrl(map["assets"].toList());
    if (!downloadUrl.isEmpty()) {
        release.setDownloadUrl(downloadUrl);
    }
}

void ReleaseChannel::handleReleaseList(const QByteArray &jsonData, bool stableOnly)
{
    QJsonParseError parseError{};
    const QJsonDocument jsonResponse = QJsonDocument::fromJson(jsonData, &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        qCWarning(ReleaseChannelLog) << "No reply received from the release update server.";
        emit error(tr("No reply received from the release update server."));
        return;
    }

    QList<QVariantMap> entries;
    if (jsonResponse.isArray()) {
        for (const QJsonValue &value : jsonResponse.array()) {
            if (value.isObject()) {
                entries.append(value.toObject().toVariantMap());
            }
        }
    } else if (jsonResponse.isObject()) {
        // Kept for the single-release /releases/latest response shape.
        entries.append(jsonResponse.object().toVariantMap());
    }

    QVariantMap latestMap;
    for (const QVariantMap &map : entries) {
        if (map["draft"].toBool() || (stableOnly && map["prerelease"].toBool())) {
            continue;
        }
        if (!isValidReleaseMap(map)) {
            qCWarning(ReleaseChannelLog) << "Invalid received from the release update server:" << map;
            continue;
        }
        latestMap = map;
        break;
    }
    if (latestMap.isEmpty()) {
        qCWarning(ReleaseChannelLog) << "No valid release received from the release update server:" << entries;
        emit error(tr("Invalid reply received from the release update server."));
        return;
    }

    if (!lastRelease) {
        lastRelease = new Release;
    }
    populateRelease(*lastRelease, latestMap);

    const QString latestTag = latestMap["tag_name"].toString();
    QList<Release> candidates;
    for (const QVariantMap &map : entries) {
        if (map["draft"].toBool() || (stableOnly && map["prerelease"].toBool())) {
            continue;
        }
        if (map["tag_name"].toString() == latestTag || !isValidReleaseMap(map)) {
            continue;
        }
        Release candidate;
        populateRelease(candidate, map);
        candidates.append(candidate);
    }
    lastRelease->setIntermediateReleases(
        ReleaseHistory::releasesBetween(candidates, QString::fromUtf8(VERSION_STRING), *lastRelease));

    qCInfo(ReleaseChannelLog) << "Got reply from release server, name=" << lastRelease->getName()
                              << "desc=" << lastRelease->getDescriptionUrl() << "date=" << lastRelease->getPublishDate()
                              << "url=" << lastRelease->getDownloadUrl()
                              << "intermediate=" << lastRelease->getIntermediateReleases().size();

    qCInfo(ReleaseChannelLog) << "Searching for commit hash corresponding to release tag: " << latestTag;
    requestCommitForTag(latestTag);
}

void StableReleaseChannel::releaseListFinished()
{
    auto *reply = static_cast<QNetworkReply *>(sender());
    const QByteArray jsonData = reply->readAll();
    reply->deleteLater();
    handleReleaseList(jsonData, true);
}

void ReleaseChannel::requestCommitForTag(const QString &tagName)
{
    response = netMan->get(QNetworkRequest(QString(TAG_COMMIT_URL) + tagName));
    connect(response, &QNetworkReply::finished, this, &ReleaseChannel::tagListFinished);
}

void ReleaseChannel::tagListFinished()
{
    auto *reply = static_cast<QNetworkReply *>(sender());
    QJsonParseError parseError{};
    QJsonDocument jsonResponse = QJsonDocument::fromJson(reply->readAll(), &parseError);
    reply->deleteLater();
    if (parseError.error != QJsonParseError::NoError) {
        qCWarning(ReleaseChannelLog) << "No reply received from the commit update server.";
        emit error(tr("No reply received from the commit update server."));
        return;
    }

    QVariantMap resultMap = jsonResponse.toVariant().toMap();
    if (!resultMap.contains("sha")) {
        qCWarning(ReleaseChannelLog) << "Invalid reply received from the commit update server.";
        emit error(tr("Invalid reply received from the commit update server."));
        return;
    }

    if (lastRelease == nullptr) {
        qCWarning(ReleaseChannelLog) << "Commit reply arrived without a release to attach it to.";
        emit error(tr("Invalid reply received from the commit update server."));
        return;
    }

    lastRelease->setCommitHash(resultMap["sha"].toString());
    qCInfo(ReleaseChannelLog) << "Got reply from commit server, commit=" << lastRelease->getCommitHash();

    const QString shortHash = lastRelease->getCommitHash().left(GIT_SHORT_HASH_LEN);
    const QString myHash = QString(VERSION_COMMIT);
    qCInfo(ReleaseChannelLog) << "Current hash=" << myHash << "update hash=" << shortHash;
    const bool needToUpdate = (QString::compare(shortHash, myHash, Qt::CaseInsensitive) != 0);

    emit finishedCheck(needToUpdate, lastRelease->isCompatibleVersionFound(), lastRelease);
}

QString BetaReleaseChannel::getManualDownloadUrl() const
{
    return QString(BETAMANUALDOWNLOAD_URL);
}

QString BetaReleaseChannel::getName() const
{
    return tr("Beta");
}

QString BetaReleaseChannel::getDescription() const
{
    return tr("The Beta channel previews new features before they reach stable, but it can still contain bugs.");
}

QString BetaReleaseChannel::getReleaseChannelUrl() const
{
    return QString(BETARELEASE_URL);
}

void BetaReleaseChannel::releaseListFinished()
{
    auto *reply = static_cast<QNetworkReply *>(sender());
    const QByteArray jsonData = reply->readAll();
    reply->deleteLater();

    /*
     * The beta channel takes the latest published release on GitHub. This can be either a
     * pre-release or a published release depending on timing - both are acceptable.
     * Unauthenticated requests only include published, non-draft releases.
     */
    handleReleaseList(jsonData, false);
}
