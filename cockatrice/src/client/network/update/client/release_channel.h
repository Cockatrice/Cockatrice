/**
 * @file release_channel.h
 * @ingroup ClientUpdate
 */
//! \todo Document this file.

#ifndef RELEASECHANNEL_H
#define RELEASECHANNEL_H

#include <QDate>
#include <QList>
#include <QLoggingCategory>
#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>
#include <optional>
#include <qtmetamacros.h>
#include <utility>

inline Q_LOGGING_CATEGORY(ReleaseChannelLog, "release_channel");

class QNetworkReply;
class QNetworkAccessManager;

class Release
{
    friend class ReleaseChannel;
    friend class StableReleaseChannel;
    friend class BetaReleaseChannel;

public:
    Release() = default;
    ~Release() = default;

private:
    QString name, tagName, descriptionUrl, downloadUrl, commitHash, changelog;
    QDate publishDate;
    QList<Release> intermediateReleases;
    bool compatibleVersionFound = false;

protected:
    void setName(QString _name)
    {
        name = std::move(_name);
    }
    void setTagName(QString _tagName)
    {
        tagName = std::move(_tagName);
    }
    void setIntermediateReleases(QList<Release> _intermediateReleases)
    {
        intermediateReleases = std::move(_intermediateReleases);
    }
    void setDescriptionUrl(QString _descriptionUrl)
    {
        descriptionUrl = std::move(_descriptionUrl);
    }
    void setDownloadUrl(QString _downloadUrl)
    {
        downloadUrl = std::move(_downloadUrl);
        compatibleVersionFound = true;
    }
    void setCommitHash(QString _commitHash)
    {
        commitHash = std::move(_commitHash);
    }
    void setPublishDate(QDate _publishDate)
    {
        publishDate = _publishDate;
    }
    void setChangelog(QString _changelog)
    {
        changelog = std::move(_changelog);
    }

public:
    [[nodiscard]] QString getName() const
    {
        return name;
    }
    [[nodiscard]] QString getTagName() const
    {
        return tagName;
    }
    /** @brief Releases published after the installed version and before this one, newest first. */
    [[nodiscard]] const QList<Release> &getIntermediateReleases() const
    {
        return intermediateReleases;
    }
    [[nodiscard]] QString getDescriptionUrl() const
    {
        return descriptionUrl;
    }
    [[nodiscard]] QString getDownloadUrl() const
    {
        return downloadUrl;
    }
    [[nodiscard]] QString getCommitHash() const
    {
        return commitHash;
    }
    [[nodiscard]] QDate getPublishDate() const
    {
        return publishDate;
    }
    [[nodiscard]] QString getChangelog() const
    {
        return changelog;
    }
    [[nodiscard]] bool isCompatibleVersionFound() const
    {
        return compatibleVersionFound;
    }
};

class ReleaseChannel : public QObject
{
    Q_OBJECT
public:
    explicit ReleaseChannel();
    ~ReleaseChannel() override;

protected:
    QNetworkAccessManager *netMan;
    QNetworkReply *response;
    Release *lastRelease;

protected:
    // Major OS version an installer asset targets, parsed from its file name; std::nullopt when
    // the asset has to be skipped: the name carries no target version, that version is newer
    // than this host's OS, or the platform publishes no updater assets (Linux, 32-bit Windows).
    // nullopt therefore means "not for this host", not "unknown version".
    static std::optional<int> getTargetVersionForCurrentOS(const QString &fileName);
    static QString findBestDownloadUrl(const QVariantList &assets);
    [[nodiscard]] virtual QString getReleaseChannelUrl() const = 0;
    /** Whether a release map carries every field the updater needs for an offered release. */
    [[nodiscard]] static bool isValidReleaseMap(const QVariantMap &map);
    /** Copies the fields of a GitHub release object into @p release. */
    static void populateRelease(Release &release, const QVariantMap &map);
    /** Parses a GitHub releases response, fills lastRelease, and resolves its tag to a commit. */
    void handleReleaseList(const QByteArray &jsonData, bool stableOnly);
    /** Asks the commits API to resolve @p tagName and reports the result through tagListFinished(). */
    void requestCommitForTag(const QString &tagName);

public:
    Release *getLastRelease()
    {
        return lastRelease;
    }
    [[nodiscard]] virtual QString getManualDownloadUrl() const = 0;
    [[nodiscard]] virtual QString getName() const = 0;
    /** @brief One sentence on what the channel offers, shown next to its selector. */
    [[nodiscard]] virtual QString getDescription() const = 0;
    void checkForUpdates();
signals:
    void finishedCheck(bool needToUpdate, bool isCompatible, Release *release);
    void error(QString errorString);
protected slots:
    virtual void releaseListFinished() = 0;
    /** Resolves the tag to a commit and reports the finished check. */
    void tagListFinished();
};

class StableReleaseChannel : public ReleaseChannel
{
    Q_OBJECT
public:
    explicit StableReleaseChannel() = default;
    ~StableReleaseChannel() override = default;

    [[nodiscard]] QString getManualDownloadUrl() const override;

    [[nodiscard]] QString getName() const override;

    [[nodiscard]] QString getDescription() const override;

protected:
    [[nodiscard]] QString getReleaseChannelUrl() const override;
protected slots:
    void releaseListFinished() override;
};

class BetaReleaseChannel : public ReleaseChannel
{
    Q_OBJECT
public:
    BetaReleaseChannel() = default;
    ~BetaReleaseChannel() override = default;

    [[nodiscard]] QString getManualDownloadUrl() const override;

    [[nodiscard]] QString getName() const override;

    [[nodiscard]] QString getDescription() const override;

protected:
    [[nodiscard]] QString getReleaseChannelUrl() const override;
protected slots:
    void releaseListFinished() override;
};

#endif