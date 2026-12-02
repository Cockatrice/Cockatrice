#ifndef SERVATRICE_IN_MEMORY_DECK_STORE_H
#define SERVATRICE_IN_MEMORY_DECK_STORE_H

#include "server_database_interface.h"

#include <QMap>
#include <QMutex>
#include <QString>
#include <QStringList>

class DeckList;

/**
 * @brief In-memory mirror of the MySQL deck-storage tables for tests and the dev server.
 *
 * Holds the decklist folders, deck files and deck versions the shipped server keeps in
 * `cockatrice_decklist_folders`, `cockatrice_decklist_files` and `cockatrice_deck_versions`,
 * including the tombstones a deleted deck leaves behind for the sync feed. Every method
 * mirrors the SQL statements in Servatrice_DatabaseInterface, so a client sees the same
 * behavior as it would against MySQL.
 *
 * The store is shared through Servatrice_InMemoryDatabaseInterface::State; every public
 * method locks its own mutex, which is independent of the interface's state mutex.
 */
class Servatrice_InMemoryDeckStore
{
public:
    using DeckStorageResult = Server_DatabaseInterface::DeckStorageResult;
    using DeckFileData = Server_DatabaseInterface::DeckFileData;
    using DeckFileWriteResult = Server_DatabaseInterface::DeckFileWriteResult;
    using DeckListFolderRecord = Server_DatabaseInterface::DeckListFolderRecord;
    using DeckListFileRecord = Server_DatabaseInterface::DeckListFileRecord;
    using DeckSyncChangeRecord = Server_DatabaseInterface::DeckSyncChangeRecord;
    using DeckVersionRecord = Server_DatabaseInterface::DeckVersionRecord;
    using DeckFileListItem = Server_DatabaseInterface::DeckFileListItem;

    Servatrice_InMemoryDeckStore();

    /** @brief Seeds a folder row and returns its id. */
    int addFolder(int parentId, int userId, const QString &name, bool isPublic = false);
    /** @brief Seeds a deck file row and returns its id. */
    int addDeck(int folderId,
                int userId,
                const QString &name,
                const QString &content,
                const QString &guid = {},
                const QString &hash = {});
    /** @brief Seeds a version row for a deck, appended after the newest one. */
    bool addVersion(int deckId, const QString &content, const QString &hash, const QString &clientId = {});

    bool getDeckListFolders(int folderId, int userId, QList<DeckListFolderRecord> &folders);
    bool getDeckListFiles(int folderId, int userId, QList<DeckListFileRecord> &files);
    int getDeckPathId(const QString &path, int userId);
    int getDeckOwnerId(int deckId);
    bool isDeckEffectivelyPublic(int deckId);
    DeckStorageResult setDeckVisibility(int deckId, int userId, bool isPublic);
    DeckStorageResult setDeckFolderVisibility(int folderId, int userId, bool isPublic);
    DeckStorageResult createDeckFolder(int parentId, int userId, const QString &name);
    void deleteDeckFolder(int folderId);
    DeckFileWriteResult createDeckFile(int folderId, int userId, const DeckFileData &data);
    DeckFileWriteResult updateDeckFile(int deckId, int userId, const DeckFileData &data, bool updateVisibility);
    DeckStorageResult deleteDeckFile(int deckId, int userId);
    bool getDeckFileSync(int deckId, int userId, DeckListFileRecord &file);
    bool
    storeDeckVersion(int deckId, const QString &content, const QString &hash, const QString &clientId, int maxVersions);
    bool hasDeckVersion(int deckId, const QString &hash);
    bool getDeckSyncChanges(int userId, qint64 sinceSecs, QList<DeckSyncChangeRecord> &changes);
    qint64 getServerTime();
    bool getDeckVersions(int deckId, int limit, QList<DeckVersionRecord> &versions);
    void purgeDeckTombstones(int olderThanDays);
    DeckList *getDeckFromDatabase(int deckId, int userId);
    bool getDeckFilesInFolder(int folderId, int userId, QList<DeckFileListItem> &files);

private:
    /** @brief One row of `cockatrice_decklist_folders`. */
    struct FolderRow
    {
        int id = 0;
        int parentId = 0;
        int userId = 0;
        QString name;
        bool isPublic = false;
    };

    /** @brief One row of `cockatrice_decklist_files`, tombstones included. */
    struct FileRow
    {
        int id = 0;
        int folderId = 0;
        int userId = 0;
        QString name;
        qint64 uploadTime = 0;
        QString content;
        bool isPublic = false;
        QString bannerCardName;
        QString bannerCardProvider;
        QString colorIdentity;
        QString tagsJson;
        QString guid;
        QString hash;
        qint64 lastModified = 0;
        bool deleted = false;
    };

    /** @brief One row of `cockatrice_deck_versions`. */
    struct VersionRow
    {
        int versionNo = 0;
        qint64 createdAt = 0;
        QString clientId;
        QString hash;
        QString content;
    };

    /** @brief Deletes a folder subtree; the caller holds the mutex. */
    void deleteDeckFolderTree(int folderId);

    QMap<int, FolderRow> folders;
    QMap<int, FileRow> files;
    QMap<int, QMap<int, VersionRow>> versions;
    int nextFolderId = 1;
    int nextFileId = 1;
    QMutex mutex;
};

#endif // SERVATRICE_IN_MEMORY_DECK_STORE_H
