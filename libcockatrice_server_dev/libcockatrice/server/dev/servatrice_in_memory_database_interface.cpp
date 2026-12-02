#include "libcockatrice/server/dev/servatrice_in_memory_database_interface.h"

Servatrice_InMemoryDatabaseInterface::Servatrice_InMemoryDatabaseInterface(QObject *parent)
    : Server_DatabaseInterface(parent), state(std::make_shared<State>())
{
}

void Servatrice_InMemoryDatabaseInterface::addUser(const ServerInfo_User &user)
{
    state->users.insert(QString::fromStdString(user.name()), user);
}

void Servatrice_InMemoryDatabaseInterface::setAuthenticationResult(AuthenticationResult result)
{
    state->authenticationResult = result;
}

void Servatrice_InMemoryDatabaseInterface::setActiveUserCount(int count)
{
    state->activeUserCount = count;
}

void Servatrice_InMemoryDatabaseInterface::addRoom(const BootstrapRoomRecord &room)
{
    state->rooms.append(room);
}

QList<Servatrice_InMemoryDatabaseInterface::LogEntry> Servatrice_InMemoryDatabaseInterface::getLogEntries() const
{
    QMutexLocker locker(&state->mutex);
    return state->logEntries;
}

AuthenticationResult Servatrice_InMemoryDatabaseInterface::checkUserPassword(Server_ProtocolHandler *,
                                                                             const QString &,
                                                                             const QString &,
                                                                             const QString &,
                                                                             QString &,
                                                                             int &,
                                                                             bool)
{
    return state->authenticationResult;
}

ServerInfo_User Servatrice_InMemoryDatabaseInterface::getUserData(const QString &name, bool withId)
{
    const auto it = state->users.constFind(name);
    if (it == state->users.constEnd()) {
        // The MySQL implementation always names the requested user, with the base user level.
        ServerInfo_User user;
        user.set_name(name.toStdString());
        user.set_user_level(ServerInfo_User::IsUser);
        return user;
    }

    ServerInfo_User user = *it;
    if (!withId) {
        user.clear_id();
    }
    return user;
}

int Servatrice_InMemoryDatabaseInterface::getNextGameId()
{
    QMutexLocker locker(&state->mutex);
    return state->nextGameId++;
}

int Servatrice_InMemoryDatabaseInterface::getNextReplayId()
{
    QMutexLocker locker(&state->mutex);
    return state->nextReplayId++;
}

int Servatrice_InMemoryDatabaseInterface::getActiveUserCount(QString)
{
    return state->activeUserCount;
}

QList<Server_DatabaseInterface::BootstrapRoomRecord> Servatrice_InMemoryDatabaseInterface::getBootstrapRooms(int)
{
    return state->rooms;
}

Servatrice_InMemoryDatabaseInterface *Servatrice_InMemoryDatabaseInterface::createWorkerInstance()
{
    return new Servatrice_InMemoryDatabaseInterface();
}

Server_DatabaseInterface *Servatrice_InMemoryDatabaseInterface::createWorkerInterface(int)
{
    auto *worker = createWorkerInstance();
    worker->state = state;
    return worker;
}

Servatrice_InMemoryDeckStore &Servatrice_InMemoryDatabaseInterface::deckStore() const
{
    return state->deckStore;
}

void Servatrice_InMemoryDatabaseInterface::logMessage(const int,
                                                      const QString &senderName,
                                                      const QString &,
                                                      const QString &logMessage,
                                                      LogMessage_TargetType targetType,
                                                      const int targetId,
                                                      const QString &targetName,
                                                      const QString &channel)
{
    QMutexLocker locker(&state->mutex);
    state->logEntries.append(LogEntry{.senderName = senderName,
                                      .message = logMessage,
                                      .targetType = targetType,
                                      .targetId = targetId,
                                      .targetName = targetName,
                                      .channel = channel});
}

DeckList *Servatrice_InMemoryDatabaseInterface::getDeckFromDatabase(int deckId, int userId)
{
    return state->deckStore.getDeckFromDatabase(deckId, userId);
}

bool Servatrice_InMemoryDatabaseInterface::getDeckListFolders(int folderId,
                                                              int userId,
                                                              QList<DeckListFolderRecord> &folders)
{
    return state->deckStore.getDeckListFolders(folderId, userId, folders);
}

bool Servatrice_InMemoryDatabaseInterface::getDeckListFiles(int folderId, int userId, QList<DeckListFileRecord> &files)
{
    return state->deckStore.getDeckListFiles(folderId, userId, files);
}

int Servatrice_InMemoryDatabaseInterface::getDeckPathId(const QString &path, int userId)
{
    return state->deckStore.getDeckPathId(path, userId);
}

int Servatrice_InMemoryDatabaseInterface::getDeckOwnerId(int deckId)
{
    return state->deckStore.getDeckOwnerId(deckId);
}

bool Servatrice_InMemoryDatabaseInterface::isDeckEffectivelyPublic(int deckId)
{
    return state->deckStore.isDeckEffectivelyPublic(deckId);
}

Servatrice_InMemoryDatabaseInterface::DeckStorageResult
Servatrice_InMemoryDatabaseInterface::setDeckVisibility(int deckId, int userId, bool isPublic)
{
    return state->deckStore.setDeckVisibility(deckId, userId, isPublic);
}

Servatrice_InMemoryDatabaseInterface::DeckStorageResult
Servatrice_InMemoryDatabaseInterface::setDeckFolderVisibility(int folderId, int userId, bool isPublic)
{
    return state->deckStore.setDeckFolderVisibility(folderId, userId, isPublic);
}

Servatrice_InMemoryDatabaseInterface::DeckStorageResult
Servatrice_InMemoryDatabaseInterface::createDeckFolder(int parentId, int userId, const QString &name)
{
    return state->deckStore.createDeckFolder(parentId, userId, name);
}

void Servatrice_InMemoryDatabaseInterface::deleteDeckFolder(int folderId)
{
    state->deckStore.deleteDeckFolder(folderId);
}

Servatrice_InMemoryDatabaseInterface::DeckFileWriteResult
Servatrice_InMemoryDatabaseInterface::createDeckFile(int folderId, int userId, const DeckFileData &data)
{
    return state->deckStore.createDeckFile(folderId, userId, data);
}

Servatrice_InMemoryDatabaseInterface::DeckFileWriteResult
Servatrice_InMemoryDatabaseInterface::updateDeckFile(int deckId,
                                                     int userId,
                                                     const DeckFileData &data,
                                                     bool updateVisibility)
{
    return state->deckStore.updateDeckFile(deckId, userId, data, updateVisibility);
}

Servatrice_InMemoryDatabaseInterface::DeckStorageResult Servatrice_InMemoryDatabaseInterface::deleteDeckFile(int deckId,
                                                                                                             int userId)
{
    return state->deckStore.deleteDeckFile(deckId, userId);
}

void Servatrice_InMemoryDatabaseInterface::purgeDeckTombstones(int olderThanDays)
{
    state->deckStore.purgeDeckTombstones(olderThanDays);
}

bool Servatrice_InMemoryDatabaseInterface::getDeckFileSync(int deckId, int userId, DeckListFileRecord &file)
{
    return state->deckStore.getDeckFileSync(deckId, userId, file);
}

bool Servatrice_InMemoryDatabaseInterface::storeDeckVersion(int deckId,
                                                            const QString &content,
                                                            const QString &hash,
                                                            const QString &clientId,
                                                            int maxVersions)
{
    return state->deckStore.storeDeckVersion(deckId, content, hash, clientId, maxVersions);
}

bool Servatrice_InMemoryDatabaseInterface::hasDeckVersion(int deckId, const QString &hash)
{
    return state->deckStore.hasDeckVersion(deckId, hash);
}

bool Servatrice_InMemoryDatabaseInterface::getDeckSyncChanges(int userId,
                                                              qint64 sinceSecs,
                                                              QList<DeckSyncChangeRecord> &changes)
{
    return state->deckStore.getDeckSyncChanges(userId, sinceSecs, changes);
}

qint64 Servatrice_InMemoryDatabaseInterface::getServerTime()
{
    return state->deckStore.getServerTime();
}

bool Servatrice_InMemoryDatabaseInterface::getDeckVersions(int deckId, int limit, QList<DeckVersionRecord> &versions)
{
    return state->deckStore.getDeckVersions(deckId, limit, versions);
}

bool Servatrice_InMemoryDatabaseInterface::getDeckFilesInFolder(int folderId,
                                                                int userId,
                                                                QList<DeckFileListItem> &files)
{
    return state->deckStore.getDeckFilesInFolder(folderId, userId, files);
}
