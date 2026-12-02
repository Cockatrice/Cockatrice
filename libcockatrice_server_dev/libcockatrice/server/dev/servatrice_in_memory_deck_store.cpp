#include "libcockatrice/server/dev/servatrice_in_memory_deck_store.h"

#include "deck_tag_serialization.h"
#include "libcockatrice/deck_list/deck_list.h"
#include "libcockatrice/protocol/pb/response.pb.h"

#include <QDateTime>
#include <QMutexLocker>
#include <QUuid>

namespace
{

constexpr int effectivePublicAncestorGuard = 100;

qint64 nowSecs()
{
    return QDateTime::currentSecsSinceEpoch();
}

} // namespace

Servatrice_InMemoryDeckStore::Servatrice_InMemoryDeckStore()
{
}

int Servatrice_InMemoryDeckStore::addFolder(int parentId, int userId, const QString &name, bool isPublic)
{
    QMutexLocker locker(&mutex);

    const int id = nextFolderId++;
    folders.insert(id, FolderRow{.id = id, .parentId = parentId, .userId = userId, .name = name, .isPublic = isPublic});
    return id;
}

int Servatrice_InMemoryDeckStore::addDeck(int folderId,
                                          int userId,
                                          const QString &name,
                                          const QString &content,
                                          const QString &guid,
                                          const QString &hash)
{
    QMutexLocker locker(&mutex);

    const qint64 now = nowSecs();
    const int id = nextFileId++;
    files.insert(id, FileRow{.id = id,
                             .folderId = folderId,
                             .userId = userId,
                             .name = name,
                             .uploadTime = now,
                             .content = content,
                             .isPublic = false,
                             .bannerCardName = {},
                             .bannerCardProvider = {},
                             .colorIdentity = {},
                             .tagsJson = {},
                             .guid = guid,
                             .hash = hash,
                             .lastModified = now,
                             .deleted = false});
    return id;
}

bool Servatrice_InMemoryDeckStore::addVersion(int deckId,
                                              const QString &content,
                                              const QString &hash,
                                              const QString &clientId)
{
    QMutexLocker locker(&mutex);

    QMap<int, VersionRow> &deckVersions = versions[deckId];
    const int versionNo = deckVersions.isEmpty() ? 1 : deckVersions.lastKey() + 1;
    deckVersions.insert(
        versionNo,
        VersionRow{
            .versionNo = versionNo, .createdAt = nowSecs(), .clientId = clientId, .hash = hash, .content = content});
    return true;
}

bool Servatrice_InMemoryDeckStore::getDeckListFolders(int folderId, int userId, QList<DeckListFolderRecord> &folders)
{
    QMutexLocker locker(&mutex);

    for (const FolderRow &row : this->folders) {
        if (row.parentId != folderId || row.userId != userId) {
            continue;
        }
        folders.append(DeckListFolderRecord{.id = row.id, .name = row.name, .isPublic = row.isPublic});
    }
    return true;
}

bool Servatrice_InMemoryDeckStore::getDeckListFiles(int folderId, int userId, QList<DeckListFileRecord> &files)
{
    QMutexLocker locker(&mutex);

    for (const FileRow &row : this->files) {
        if (row.folderId != folderId || row.userId != userId || row.deleted) {
            continue;
        }
        files.append(DeckListFileRecord{.id = row.id,
                                        .name = row.name,
                                        .uploadTime = row.uploadTime,
                                        .isPublic = row.isPublic,
                                        .bannerCardName = row.bannerCardName,
                                        .bannerCardProvider = row.bannerCardProvider,
                                        .colorIdentity = row.colorIdentity,
                                        .tags = deserializeDeckTags(row.tagsJson),
                                        .guid = row.guid,
                                        .hash = row.hash,
                                        .lastModified = row.lastModified});
    }
    return true;
}

int Servatrice_InMemoryDeckStore::getDeckPathId(const QString &path, int userId)
{
    QMutexLocker locker(&mutex);

    const QStringList parts = path.split("/");
    if (parts.isEmpty() || parts.first().isEmpty()) {
        return 0;
    }

    int currentId = 0;
    for (const QString &part : parts) {
        // The MySQL walk returns the root when an empty segment follows a separator.
        if (part.isEmpty()) {
            return 0;
        }

        int matchId = -1;
        for (const FolderRow &row : folders) {
            if (row.parentId == currentId && row.userId == userId && row.name.compare(part, Qt::CaseInsensitive) == 0) {
                matchId = row.id;
                break;
            }
        }
        if (matchId < 0) {
            return -1;
        }
        currentId = matchId;
    }
    return currentId;
}

int Servatrice_InMemoryDeckStore::getDeckOwnerId(int deckId)
{
    QMutexLocker locker(&mutex);

    const auto it = files.constFind(deckId);
    return it == files.constEnd() ? -1 : it->userId;
}

bool Servatrice_InMemoryDeckStore::isDeckEffectivelyPublic(int deckId)
{
    QMutexLocker locker(&mutex);

    const auto fileIt = files.constFind(deckId);
    if (fileIt == files.constEnd()) {
        return false;
    }
    if (fileIt->isPublic) {
        return true;
    }

    int folderId = fileIt->folderId;
    int guard = 0;
    while (folderId != 0 && guard < effectivePublicAncestorGuard) {
        const auto folderIt = folders.constFind(folderId);
        if (folderIt == folders.constEnd()) {
            return false;
        }
        if (folderIt->isPublic) {
            return true;
        }
        folderId = folderIt->parentId;
        ++guard;
    }
    return false;
}

Servatrice_InMemoryDeckStore::DeckStorageResult
Servatrice_InMemoryDeckStore::setDeckVisibility(int deckId, int userId, bool isPublic)
{
    QMutexLocker locker(&mutex);

    const auto it = files.find(deckId);
    if (it == files.end() || it->userId != userId || it->deleted) {
        return DeckStorageResult::NotFound;
    }
    it->isPublic = isPublic;
    return DeckStorageResult::Ok;
}

Servatrice_InMemoryDeckStore::DeckStorageResult
Servatrice_InMemoryDeckStore::setDeckFolderVisibility(int folderId, int userId, bool isPublic)
{
    QMutexLocker locker(&mutex);

    // MySQL does not check the affected rows here, so an absent folder is still Ok.
    const auto it = folders.find(folderId);
    if (it != folders.end() && it->userId == userId) {
        it->isPublic = isPublic;
    }
    return DeckStorageResult::Ok;
}

Servatrice_InMemoryDeckStore::DeckStorageResult
Servatrice_InMemoryDeckStore::createDeckFolder(int parentId, int userId, const QString &name)
{
    QMutexLocker locker(&mutex);

    const int id = nextFolderId++;
    folders.insert(id, FolderRow{.id = id, .parentId = parentId, .userId = userId, .name = name, .isPublic = false});
    return DeckStorageResult::Ok;
}

void Servatrice_InMemoryDeckStore::deleteDeckFolderTree(int folderId)
{
    QList<int> children;
    for (auto it = folders.constBegin(); it != folders.constEnd(); ++it) {
        if (it->parentId == folderId) {
            children.append(it.key());
        }
    }
    for (const int childId : children) {
        deleteDeckFolderTree(childId);
    }

    const qint64 now = nowSecs();
    for (FileRow &row : files) {
        if (row.folderId == folderId && !row.deleted) {
            row.deleted = true;
            row.lastModified = now;
        }
    }

    folders.remove(folderId);
}

void Servatrice_InMemoryDeckStore::deleteDeckFolder(int folderId)
{
    QMutexLocker locker(&mutex);

    deleteDeckFolderTree(folderId);
}

Servatrice_InMemoryDeckStore::DeckFileWriteResult
Servatrice_InMemoryDeckStore::createDeckFile(int folderId, int userId, const DeckFileData &data)
{
    QMutexLocker locker(&mutex);

    DeckFileWriteResult result;
    const qint64 now = nowSecs();

    // A tombstone with the same guid is revived rather than joined by a second row, so the
    // deck keeps one identity and one version history.
    auto tombstoneIt = files.end();
    for (auto it = files.begin(); it != files.end(); ++it) {
        if (it->userId != userId || it->guid != data.guid || !it->deleted) {
            continue;
        }
        if (tombstoneIt == files.end() || it->lastModified > tombstoneIt->lastModified) {
            tombstoneIt = it;
        }
    }

    if (tombstoneIt != files.end()) {
        FileRow &row = *tombstoneIt;
        row.folderId = folderId;
        row.name = data.name;
        row.uploadTime = now;
        row.content = data.content;
        row.isPublic = data.isPublic;
        row.bannerCardName = data.bannerCardName;
        row.bannerCardProvider = data.bannerCardProvider;
        row.colorIdentity = data.colorIdentity;
        row.tagsJson = data.tagsJson;
        row.hash = data.hash;
        row.lastModified = now;
        row.deleted = false;
        result.deckId = row.id;
        result.isPublic = row.isPublic;
        result.creationTime = row.uploadTime;
        result.lastModified = row.lastModified;
    } else {
        const int id = nextFileId++;
        files.insert(id, FileRow{.id = id,
                                 .folderId = folderId,
                                 .userId = userId,
                                 .name = data.name,
                                 .uploadTime = now,
                                 .content = data.content,
                                 .isPublic = data.isPublic,
                                 .bannerCardName = data.bannerCardName,
                                 .bannerCardProvider = data.bannerCardProvider,
                                 .colorIdentity = data.colorIdentity,
                                 .tagsJson = data.tagsJson,
                                 .guid = data.guid,
                                 .hash = data.hash,
                                 .lastModified = now,
                                 .deleted = false});
        result.deckId = id;
        result.isPublic = data.isPublic;
        result.creationTime = now;
        result.lastModified = now;
    }

    result.result = DeckStorageResult::Ok;
    result.guid = data.guid;
    result.hash = data.hash;
    return result;
}

Servatrice_InMemoryDeckStore::DeckFileWriteResult
Servatrice_InMemoryDeckStore::updateDeckFile(int deckId, int userId, const DeckFileData &data, bool updateVisibility)
{
    QMutexLocker locker(&mutex);

    const auto it = files.find(deckId);
    if (it == files.end() || it->userId != userId) {
        DeckFileWriteResult result;
        result.result = DeckStorageResult::NotFound;
        return result;
    }

    FileRow &row = *it;
    DeckFileWriteResult result;
    result.oldHash = row.hash;
    result.guid = QUuid::fromString(row.guid).isNull() ? data.guid : row.guid;
    result.hash = data.hash;

    const qint64 now = nowSecs();
    row.name = data.name;
    row.uploadTime = now;
    row.content = data.content;
    if (updateVisibility) {
        row.isPublic = data.isPublic;
    }
    row.bannerCardName = data.bannerCardName;
    row.bannerCardProvider = data.bannerCardProvider;
    row.colorIdentity = data.colorIdentity;
    row.tagsJson = data.tagsJson;
    row.guid = result.guid;
    row.hash = data.hash;
    row.lastModified = now;
    row.deleted = false;

    result.result = DeckStorageResult::Ok;
    result.deckId = deckId;
    result.isPublic = row.isPublic;
    result.creationTime = row.uploadTime;
    result.lastModified = row.lastModified;
    return result;
}

Servatrice_InMemoryDeckStore::DeckStorageResult Servatrice_InMemoryDeckStore::deleteDeckFile(int deckId, int userId)
{
    QMutexLocker locker(&mutex);

    const auto it = files.find(deckId);
    if (it == files.end() || it->userId != userId || it->deleted) {
        return DeckStorageResult::NotFound;
    }
    it->deleted = true;
    it->lastModified = nowSecs();
    return DeckStorageResult::Ok;
}

bool Servatrice_InMemoryDeckStore::getDeckFileSync(int deckId, int userId, DeckListFileRecord &file)
{
    QMutexLocker locker(&mutex);

    const auto it = files.constFind(deckId);
    if (it == files.constEnd() || it->userId != userId) {
        return false;
    }

    file.id = deckId;
    file.guid = it->guid;
    file.hash = it->hash;
    file.lastModified = it->lastModified;
    return true;
}

bool Servatrice_InMemoryDeckStore::storeDeckVersion(int deckId,
                                                    const QString &content,
                                                    const QString &hash,
                                                    const QString &clientId,
                                                    int maxVersions)
{
    QMutexLocker locker(&mutex);

    QMap<int, VersionRow> &deckVersions = versions[deckId];
    const int nextVersion = deckVersions.isEmpty() ? 1 : deckVersions.lastKey() + 1;
    deckVersions.insert(
        nextVersion,
        VersionRow{
            .versionNo = nextVersion, .createdAt = nowSecs(), .clientId = clientId, .hash = hash, .content = content});

    const int minKeptVersion = nextVersion - maxVersions;
    for (auto it = deckVersions.begin(); it != deckVersions.end();) {
        if (it.key() <= minKeptVersion) {
            it = deckVersions.erase(it);
        } else {
            ++it;
        }
    }
    return true;
}

bool Servatrice_InMemoryDeckStore::hasDeckVersion(int deckId, const QString &hash)
{
    QMutexLocker locker(&mutex);

    const auto deckIt = versions.constFind(deckId);
    if (deckIt == versions.constEnd()) {
        return false;
    }
    for (const VersionRow &row : deckIt.value()) {
        if (row.hash == hash) {
            return true;
        }
    }
    return false;
}

bool Servatrice_InMemoryDeckStore::getDeckSyncChanges(int userId,
                                                      qint64 sinceSecs,
                                                      QList<DeckSyncChangeRecord> &changes)
{
    QMutexLocker locker(&mutex);

    for (const FileRow &row : files) {
        if (row.userId != userId || row.lastModified < sinceSecs) {
            continue;
        }
        changes.append(DeckSyncChangeRecord{.deckId = row.id,
                                            .guid = row.guid,
                                            .hash = row.hash,
                                            .lastModified = row.lastModified,
                                            .deleted = row.deleted});
    }
    return true;
}

qint64 Servatrice_InMemoryDeckStore::getServerTime()
{
    return nowSecs();
}

bool Servatrice_InMemoryDeckStore::getDeckVersions(int deckId, int limit, QList<DeckVersionRecord> &versions)
{
    QMutexLocker locker(&mutex);

    const auto deckIt = this->versions.constFind(deckId);
    if (deckIt == this->versions.constEnd()) {
        return true;
    }

    const QMap<int, VersionRow> &deckVersions = deckIt.value();
    const int maxVersions = qMax(1, limit);
    int taken = 0;
    for (auto it = deckVersions.constEnd(); it != deckVersions.constBegin() && taken < maxVersions;) {
        --it;
        versions.append(DeckVersionRecord{.versionNo = it->versionNo,
                                          .createdAt = it->createdAt,
                                          .clientId = it->clientId,
                                          .hash = it->hash,
                                          .content = it->content});
        ++taken;
    }
    return true;
}

void Servatrice_InMemoryDeckStore::purgeDeckTombstones(int olderThanDays)
{
    QMutexLocker locker(&mutex);

    const qint64 cutoff = nowSecs() - qMax(0, olderThanDays) * 86400LL;
    for (auto it = files.begin(); it != files.end();) {
        if (it->deleted && it->lastModified < cutoff) {
            it = files.erase(it);
        } else {
            ++it;
        }
    }
}

DeckList *Servatrice_InMemoryDeckStore::getDeckFromDatabase(int deckId, int userId)
{
    QString content;
    {
        QMutexLocker locker(&mutex);

        const auto it = files.constFind(deckId);
        if (it == files.constEnd() || it->userId != userId || it->deleted) {
            throw Response::RespNameNotFound;
        }
        content = it->content;
    }

    auto *deck = new DeckList;
    deck->loadFromString_Native(content);
    return deck;
}

bool Servatrice_InMemoryDeckStore::getDeckFilesInFolder(int folderId, int userId, QList<DeckFileListItem> &files)
{
    QMutexLocker locker(&mutex);

    for (const FileRow &row : this->files) {
        if (row.folderId != folderId || row.userId != userId || row.deleted) {
            continue;
        }
        files.append(DeckFileListItem{.id = row.id, .colorIdentity = row.colorIdentity});
    }
    return true;
}
