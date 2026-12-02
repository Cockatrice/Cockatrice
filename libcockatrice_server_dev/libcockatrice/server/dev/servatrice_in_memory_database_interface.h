#ifndef SERVATRICE_IN_MEMORY_DATABASE_INTERFACE_H
#define SERVATRICE_IN_MEMORY_DATABASE_INTERFACE_H

#include "libcockatrice/server/dev/servatrice_in_memory_deck_store.h"
#include "server_database_interface.h"

#include <QHash>
#include <QList>
#include <QMutex>
#include <QString>
#include <memory>

/**
 * @brief In-memory Server_DatabaseInterface for tests and the dev server.
 *
 * Holds the little state a server needs to come up without a SQL database:
 * registered users, the authentication outcome, the logged messages, the active
 * user count and the game/replay id allocators. Calls that need persistence keep
 * the interface's fail-closed defaults.
 */
class Servatrice_InMemoryDatabaseInterface : public Server_DatabaseInterface
{
public:
    /** @brief One recorded logMessage() call. */
    struct LogEntry
    {
        QString senderName;
        QString message;
        LogMessage_TargetType targetType;
        int targetId;
        QString targetName;
        QString channel;
    };

    explicit Servatrice_InMemoryDatabaseInterface(QObject *parent = nullptr);

    /** @brief Registers the user getUserData() returns; the id is only exposed to withId lookups. */
    void addUser(const ServerInfo_User &user);
    /** @brief Sets the result every checkUserPassword() call returns. */
    void setAuthenticationResult(AuthenticationResult result);
    /** @brief Sets the value getActiveUserCount() reports. */
    void setActiveUserCount(int count);
    /** @brief Adds a room the SQL room bootstrap returns, in insertion order. */
    void addRoom(const BootstrapRoomRecord &room);

    /** @brief The deck storage every worker interface shares, for seeding from the dev server and tests. */
    Servatrice_InMemoryDeckStore &deckStore() const;

    QList<LogEntry> getLogEntries() const;

    AuthenticationResult checkUserPassword(Server_ProtocolHandler * /* handler */,
                                           const QString & /* user */,
                                           const QString & /* password */,
                                           const QString & /* clientId */,
                                           QString & /* reasonStr */,
                                           int & /* secondsLeft */,
                                           bool /* passwordNeedsHash */) override;
    ServerInfo_User getUserData(const QString &name, bool withId = false) override;
    int getNextGameId() override;
    int getNextReplayId() override;
    int getActiveUserCount(QString connectionType = QString()) override;
    QList<BootstrapRoomRecord> getBootstrapRooms(int serverId) override;
    Server_DatabaseInterface *createWorkerInterface(int instanceId) override;
    void logMessage(const int /* senderId */,
                    const QString &senderName,
                    const QString & /* senderIp */,
                    const QString &logMessage,
                    LogMessage_TargetType targetType,
                    const int targetId,
                    const QString &targetName,
                    const QString &channel = QString()) override;

    DeckList *getDeckFromDatabase(int deckId, int userId) override;
    bool getDeckListFolders(int folderId, int userId, QList<DeckListFolderRecord> &folders) override;
    bool getDeckListFiles(int folderId, int userId, QList<DeckListFileRecord> &files) override;
    int getDeckPathId(const QString &path, int userId) override;
    int getDeckOwnerId(int deckId) override;
    bool isDeckEffectivelyPublic(int deckId) override;
    DeckStorageResult setDeckVisibility(int deckId, int userId, bool isPublic) override;
    DeckStorageResult setDeckFolderVisibility(int folderId, int userId, bool isPublic) override;
    DeckStorageResult createDeckFolder(int parentId, int userId, const QString &name) override;
    void deleteDeckFolder(int folderId) override;
    DeckFileWriteResult createDeckFile(int folderId, int userId, const DeckFileData &data) override;
    DeckFileWriteResult
    updateDeckFile(int deckId, int userId, const DeckFileData &data, bool updateVisibility) override;
    DeckStorageResult deleteDeckFile(int deckId, int userId) override;
    void purgeDeckTombstones(int olderThanDays) override;
    bool getDeckFileSync(int deckId, int userId, DeckListFileRecord &file) override;
    bool storeDeckVersion(int deckId,
                          const QString &content,
                          const QString &hash,
                          const QString &clientId,
                          int maxVersions) override;
    bool hasDeckVersion(int deckId, const QString &hash) override;
    bool getDeckSyncChanges(int userId, qint64 sinceSecs, QList<DeckSyncChangeRecord> &changes) override;
    qint64 getServerTime() override;
    bool getDeckVersions(int deckId, int limit, QList<DeckVersionRecord> &versions) override;
    bool getDeckFilesInFolder(int folderId, int userId, QList<DeckFileListItem> &files) override;

protected:
    /** @brief Creates a fresh interface of this class; createWorkerInterface() then shares the state. */
    virtual Servatrice_InMemoryDatabaseInterface *createWorkerInstance();

private:
    /** @brief The state every interface created by createWorkerInterface() shares. */
    struct State
    {
        QHash<QString, ServerInfo_User> users;
        AuthenticationResult authenticationResult = NotLoggedIn;
        int activeUserCount = 0;
        int nextGameId = 1;
        int nextReplayId = 1;
        QList<BootstrapRoomRecord> rooms;
        QList<LogEntry> logEntries;
        Servatrice_InMemoryDeckStore deckStore;
        mutable QMutex mutex;
    };

    std::shared_ptr<State> state;
};

#endif // SERVATRICE_IN_MEMORY_DATABASE_INTERFACE_H
