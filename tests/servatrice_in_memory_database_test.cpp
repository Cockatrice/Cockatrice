/** @file servatrice_in_memory_database_test.cpp
 *  @brief Tests for the in-memory server database shared between the main interface and its workers.
 *  @ingroup Tests
 */

#include "libcockatrice/server/dev/servatrice_in_memory_database_interface.h"

#include <QString>
#include <QUuid>
#include <gtest/gtest.h>
#include <libcockatrice/deck_list/deck_list.h>
#include <libcockatrice/protocol/pb/response.pb.h>
#include <libcockatrice/rng/rng_abstract.h>
#include <memory>

RNG_Abstract *rng = nullptr; // referenced by the server_remote library

namespace
{

TEST(ServatriceInMemoryDatabaseTest, WorkersShareTheSeededState)
{
    Servatrice_InMemoryDatabaseInterface mainDatabase;
    mainDatabase.setAuthenticationResult(UnknownUser);

    ServerInfo_User user;
    user.set_name("tester");
    user.set_id(7);
    mainDatabase.addUser(user);

    Server_DatabaseInterface::BootstrapRoomRecord room;
    room.id = 3;
    room.name = "Lobby";
    mainDatabase.addRoom(room);

    std::unique_ptr<Server_DatabaseInterface> worker(mainDatabase.createWorkerInterface(0));
    ASSERT_NE(nullptr, worker);

    QString reason;
    int secondsLeft = 0;
    EXPECT_EQ(UnknownUser, worker->checkUserPassword(nullptr, "tester", "", "", reason, secondsLeft, false));

    const ServerInfo_User fetched = worker->getUserData("tester", true);
    EXPECT_EQ(7, fetched.id());
    EXPECT_FALSE(worker->getUserData("tester", false).has_id());

    const auto rooms = worker->getBootstrapRooms(0);
    ASSERT_EQ(1, rooms.size());
    EXPECT_EQ(3, rooms.first().id);
    EXPECT_EQ("Lobby", rooms.first().name);

    // A worker records the messages it logs, and the main interface sees them.
    worker->logMessage(1, "tester", "127.0.0.1", "hello", Server_DatabaseInterface::MessageTargetRoom, 3, "Lobby");
    EXPECT_EQ(1, mainDatabase.getLogEntries().size());
}

TEST(ServatriceInMemoryDatabaseTest, UnknownUsersAreNamedLikeTheMySqlImplementation)
{
    Servatrice_InMemoryDatabaseInterface database;

    const ServerInfo_User guest = database.getUserData("stranger", true);
    EXPECT_EQ("stranger", QString::fromStdString(guest.name()));
    EXPECT_EQ(ServerInfo_User::IsUser, guest.user_level());
}

TEST(ServatriceInMemoryDatabaseTest, IdsAdvancePerInterfaceState)
{
    Servatrice_InMemoryDatabaseInterface database;

    EXPECT_EQ(1, database.getNextGameId());
    EXPECT_EQ(2, database.getNextGameId());
    EXPECT_EQ(1, database.getNextReplayId());
}

using Result = Server_DatabaseInterface::DeckStorageResult;

QString deckContent(const QString &name, int boltCount = 4)
{
    return QStringLiteral(R"(<?xml version="1.0"?><cockatrice_deck version="1">)"
                          R"(<deckname>%1</deckname><comments></comments>)"
                          R"(<zone name="main"><card number="%2" name="Lightning Bolt"/></zone>)"
                          R"(</cockatrice_deck>)")
        .arg(name, QString::number(boltCount));
}

Server_DatabaseInterface::DeckFileData deckData(const QString &name, const QString &content, const QString &guid = {})
{
    Server_DatabaseInterface::DeckFileData data;
    data.name = name;
    data.content = content;
    data.guid = guid;
    data.hash = DeckList::contentHash(content);
    return data;
}

QString newGuid()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

TEST(ServatriceInMemoryDeckStoreTest, WalksFolderPathsCaseInsensitivelyPerUser)
{
    Servatrice_InMemoryDeckStore store;
    const int alpha = store.addFolder(0, 1, QStringLiteral("Alpha"));
    const int beta = store.addFolder(alpha, 1, QStringLiteral("Beta"));
    const int otherAlpha = store.addFolder(0, 2, QStringLiteral("Alpha"));
    ASSERT_GT(alpha, 0);
    ASSERT_GT(beta, alpha);
    ASSERT_GT(otherAlpha, beta);

    EXPECT_EQ(0, store.getDeckPathId(QString(), 1));
    EXPECT_EQ(0, store.getDeckPathId(QStringLiteral("/"), 1));
    EXPECT_EQ(alpha, store.getDeckPathId(QStringLiteral("Alpha"), 1));
    EXPECT_EQ(beta, store.getDeckPathId(QStringLiteral("alpha/bETA"), 1));
    EXPECT_EQ(otherAlpha, store.getDeckPathId(QStringLiteral("Alpha"), 2));
    EXPECT_EQ(-1, store.getDeckPathId(QStringLiteral("Alpha/Missing"), 1));
    // A trailing separator makes the MySQL walk return the root.
    EXPECT_EQ(0, store.getDeckPathId(QStringLiteral("Alpha/"), 1));

    QList<Servatrice_InMemoryDeckStore::DeckListFolderRecord> folders;
    ASSERT_TRUE(store.getDeckListFolders(0, 1, folders));
    ASSERT_EQ(1, folders.size());
    EXPECT_EQ(alpha, folders.first().id);
    EXPECT_EQ(QStringLiteral("Alpha"), folders.first().name);

    EXPECT_EQ(Result::Ok, store.createDeckFolder(alpha, 1, QStringLiteral("Gamma")));
    EXPECT_GT(store.getDeckPathId(QStringLiteral("Alpha/Gamma"), 1), 0);
}

TEST(ServatriceInMemoryDeckStoreTest, OwnershipIgnoresTombstonesAndVisibilityNeedsTheOwner)
{
    Servatrice_InMemoryDeckStore store;
    const QString content = deckContent(QStringLiteral("Burn"));
    const int deckId = store.addDeck(0, 1, QStringLiteral("Burn"), content, newGuid(), DeckList::contentHash(content));
    ASSERT_GT(deckId, 0);

    EXPECT_EQ(1, store.getDeckOwnerId(deckId));
    EXPECT_EQ(-1, store.getDeckOwnerId(999));

    EXPECT_EQ(Result::NotFound, store.setDeckVisibility(deckId, 2, true));
    EXPECT_EQ(Result::Ok, store.setDeckVisibility(deckId, 1, true));
    EXPECT_TRUE(store.isDeckEffectivelyPublic(deckId));

    // MySQL does not check affected rows on folder visibility.
    EXPECT_EQ(Result::Ok, store.setDeckFolderVisibility(999, 1, true));

    EXPECT_EQ(Result::Ok, store.deleteDeckFile(deckId, 1));
    EXPECT_EQ(1, store.getDeckOwnerId(deckId));
    EXPECT_EQ(Result::NotFound, store.setDeckVisibility(deckId, 1, false));
}

TEST(ServatriceInMemoryDeckStoreTest, PublicFolderMakesItsDecksEffectivelyPublic)
{
    Servatrice_InMemoryDeckStore store;
    const int publicFolder = store.addFolder(0, 1, QStringLiteral("Shared"), true);
    const int privateFolder = store.addFolder(publicFolder, 1, QStringLiteral("Private"));
    const int privateDeck =
        store.addDeck(privateFolder, 1, QStringLiteral("Nested"), deckContent(QStringLiteral("Nested")));

    EXPECT_TRUE(store.isDeckEffectivelyPublic(privateDeck));

    const int otherDeck = store.addDeck(0, 2, QStringLiteral("Mine"), deckContent(QStringLiteral("Mine")));
    EXPECT_FALSE(store.isDeckEffectivelyPublic(otherDeck));
    EXPECT_FALSE(store.isDeckEffectivelyPublic(999));
}

TEST(ServatriceInMemoryDeckStoreTest, CreateUpdateDeleteAndReviveKeepOneDeckIdentity)
{
    Servatrice_InMemoryDeckStore store;
    const QString guid = newGuid();
    const QString firstContent = deckContent(QStringLiteral("Burn"), 2);
    const QString secondContent = deckContent(QStringLiteral("Burn v2"), 4);

    const auto created = store.createDeckFile(0, 1, deckData(QStringLiteral("Burn"), firstContent, guid));
    ASSERT_EQ(Result::Ok, created.result);
    ASSERT_GT(created.deckId, 0);
    EXPECT_EQ(guid, created.guid);
    EXPECT_EQ(DeckList::contentHash(firstContent), created.hash);
    EXPECT_GT(created.creationTime, 0);
    EXPECT_EQ(created.creationTime, created.lastModified);

    const auto updated =
        store.updateDeckFile(created.deckId, 1, deckData(QStringLiteral("Burn v2"), secondContent, newGuid()), false);
    ASSERT_EQ(Result::Ok, updated.result);
    EXPECT_EQ(guid, updated.guid); // an update keeps a stored uuid guid
    EXPECT_EQ(DeckList::contentHash(firstContent), updated.oldHash);
    EXPECT_EQ(DeckList::contentHash(secondContent), updated.hash);

    std::unique_ptr<DeckList> deck(store.getDeckFromDatabase(created.deckId, 1));
    ASSERT_NE(nullptr, deck);
    EXPECT_EQ(QStringLiteral("Burn v2"), deck->getName());

    EXPECT_EQ(Result::Ok, store.deleteDeckFile(created.deckId, 1));
    EXPECT_EQ(Result::NotFound, store.deleteDeckFile(created.deckId, 1));
    EXPECT_THROW(store.getDeckFromDatabase(created.deckId, 1), Response::ResponseCode);

    // Uploading the same guid again revives the tombstone instead of creating a second row.
    const auto revived = store.createDeckFile(0, 1, deckData(QStringLiteral("Burn"), firstContent, guid));
    ASSERT_EQ(Result::Ok, revived.result);
    EXPECT_EQ(created.deckId, revived.deckId);

    QList<Servatrice_InMemoryDeckStore::DeckListFileRecord> files;
    ASSERT_TRUE(store.getDeckListFiles(0, 1, files));
    ASSERT_EQ(1, files.size());
    EXPECT_EQ(created.deckId, files.first().id);
}

TEST(ServatriceInMemoryDeckStoreTest, VersionsAppendPruneAndListNewestFirst)
{
    Servatrice_InMemoryDeckStore store;
    const int deckId = store.addDeck(0, 1, QStringLiteral("Burn"), deckContent(QStringLiteral("Burn"), 0), newGuid());

    for (int i = 1; i <= 4; ++i) {
        const QString content = deckContent(QStringLiteral("Burn"), i);
        ASSERT_TRUE(store.storeDeckVersion(deckId, content, DeckList::contentHash(content), QStringLiteral("test"), 2));
    }

    QList<Servatrice_InMemoryDeckStore::DeckVersionRecord> versions;
    ASSERT_TRUE(store.getDeckVersions(deckId, 10, versions));
    ASSERT_EQ(2, versions.size());
    EXPECT_EQ(4, versions[0].versionNo);
    EXPECT_EQ(3, versions[1].versionNo);
    EXPECT_EQ(DeckList::contentHash(deckContent(QStringLiteral("Burn"), 4)), versions[0].hash);
    EXPECT_EQ(QStringLiteral("test"), versions[0].clientId);

    EXPECT_TRUE(store.hasDeckVersion(deckId, DeckList::contentHash(deckContent(QStringLiteral("Burn"), 3))));
    EXPECT_FALSE(store.hasDeckVersion(deckId, DeckList::contentHash(deckContent(QStringLiteral("Burn"), 1))));

    versions.clear();
    ASSERT_TRUE(store.getDeckVersions(deckId, 0, versions));
    ASSERT_EQ(1, versions.size()); // limit is clamped to 1
    EXPECT_EQ(4, versions.first().versionNo);
}

TEST(ServatriceInMemoryDeckStoreTest, SyncFeedIncludesTombstonesAndPurgeKeepsRecentOnes)
{
    Servatrice_InMemoryDeckStore store;
    const QString content = deckContent(QStringLiteral("Burn"));
    const QString guid = newGuid();
    const int deckId = store.addDeck(0, 1, QStringLiteral("Burn"), content, guid, DeckList::contentHash(content));

    QList<Servatrice_InMemoryDeckStore::DeckSyncChangeRecord> changes;
    ASSERT_TRUE(store.getDeckSyncChanges(1, 0, changes));
    ASSERT_EQ(1, changes.size());
    EXPECT_EQ(deckId, changes.first().deckId);
    EXPECT_EQ(guid, changes.first().guid);
    EXPECT_FALSE(changes.first().deleted);

    ASSERT_EQ(Result::Ok, store.deleteDeckFile(deckId, 1));
    changes.clear();
    ASSERT_TRUE(store.getDeckSyncChanges(1, 0, changes));
    ASSERT_EQ(1, changes.size());
    EXPECT_TRUE(changes.first().deleted);

    const qint64 deletedAt = changes.first().lastModified;
    changes.clear();
    ASSERT_TRUE(store.getDeckSyncChanges(1, deletedAt + 1, changes));
    EXPECT_TRUE(changes.isEmpty());

    // A tombstone deleted just now is far inside a 30-day grace period.
    store.purgeDeckTombstones(30);
    EXPECT_EQ(1, store.getDeckOwnerId(deckId));
}

TEST(ServatriceInMemoryDeckStoreTest, DeletingAFolderTombstonesItsDeepDecks)
{
    Servatrice_InMemoryDeckStore store;
    const int parent = store.addFolder(0, 1, QStringLiteral("Parent"));
    const int child = store.addFolder(parent, 1, QStringLiteral("Child"));
    const int deckId = store.addDeck(child, 1, QStringLiteral("Deep"), deckContent(QStringLiteral("Deep")));

    store.deleteDeckFolder(parent);

    EXPECT_EQ(-1, store.getDeckPathId(QStringLiteral("Parent"), 1));
    EXPECT_EQ(-1, store.getDeckPathId(QStringLiteral("Parent/Child"), 1));

    QList<Servatrice_InMemoryDeckStore::DeckListFileRecord> files;
    ASSERT_TRUE(store.getDeckListFiles(child, 1, files));
    EXPECT_TRUE(files.isEmpty());

    QList<Servatrice_InMemoryDeckStore::DeckSyncChangeRecord> changes;
    ASSERT_TRUE(store.getDeckSyncChanges(1, 0, changes));
    ASSERT_EQ(1, changes.size());
    EXPECT_EQ(deckId, changes.first().deckId);
    EXPECT_TRUE(changes.first().deleted);
}

TEST(ServatriceInMemoryDeckStoreTest, WorkerInterfaceSharesTheDeckTree)
{
    Servatrice_InMemoryDatabaseInterface mainDatabase;
    std::unique_ptr<Server_DatabaseInterface> worker(mainDatabase.createWorkerInterface(0));
    ASSERT_NE(nullptr, worker);

    const auto created = worker->createDeckFile(
        0, 5, deckData(QStringLiteral("Worker Deck"), deckContent(QStringLiteral("Worker Deck"))));
    ASSERT_EQ(Result::Ok, created.result);
    EXPECT_EQ(5, mainDatabase.deckStore().getDeckOwnerId(created.deckId));

    Server_DatabaseInterface::DeckListFileRecord syncRecord;
    ASSERT_TRUE(mainDatabase.deckStore().getDeckFileSync(created.deckId, 5, syncRecord));
    EXPECT_EQ(created.hash, syncRecord.hash);

    QList<Server_DatabaseInterface::DeckFileListItem> items;
    ASSERT_TRUE(mainDatabase.deckStore().getDeckFilesInFolder(0, 5, items));
    ASSERT_EQ(1, items.size());
    EXPECT_EQ(created.deckId, items.first().id);

    QList<Server_DatabaseInterface::DeckListFileRecord> listed;
    ASSERT_TRUE(worker->getDeckListFiles(0, 5, listed));
    ASSERT_EQ(1, listed.size());
    EXPECT_EQ(created.deckId, listed.first().id);

    QList<Server_DatabaseInterface::DeckSyncChangeRecord> changes;
    ASSERT_TRUE(worker->getDeckSyncChanges(5, 0, changes));
    ASSERT_EQ(1, changes.size());
    EXPECT_EQ(created.deckId, changes.first().deckId);
}

TEST(ServatriceInMemoryDeckStoreTest, ServerTimeIsRealAndMonotonic)
{
    Servatrice_InMemoryDeckStore store;
    const qint64 first = store.getServerTime();
    EXPECT_GT(first, 0);
    EXPECT_GE(store.getServerTime(), first);
}

} // namespace
