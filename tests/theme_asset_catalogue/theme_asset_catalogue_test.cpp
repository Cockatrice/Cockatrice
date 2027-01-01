#include "interface/theme_asset_catalogue.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QIODevice>
#include <QSet>
#include <QSize>
#include <QString>
#include <QStringList>
#include <QTemporaryDir>
#include <gtest/gtest.h>

namespace
{
void writeAsset(const QString &root, const QString &relativePath)
{
    const QString filePath = QDir(root).absoluteFilePath(relativePath);
    ASSERT_TRUE(QDir().mkpath(QFileInfo(filePath).absolutePath()));
    QFile file(filePath);
    ASSERT_TRUE(file.open(QIODevice::WriteOnly));
    file.write("asset");
    file.close();
}

QStringList idsOf(const QList<ThemeAssetSlot> &slotList)
{
    QStringList ids;
    for (const ThemeAssetSlot &slot : slotList) {
        ids.append(slot.id);
    }
    return ids;
}
} // namespace

TEST(ThemeAssetCatalogueTest, CuratedSlotsHaveStableOrderAndLabels)
{
    const ThemeAssetCatalogue catalogue({});
    const QList<ThemeAssetSlot> slotList = catalogue.allSlots();
    const QStringList expectedIds = {
        QStringLiteral("cardback"),
        QStringLiteral("zones/handzone"),
        QStringLiteral("zones/playerzone"),
        QStringLiteral("zones/stackzone"),
        QStringLiteral("zones/tablezone"),
        QStringLiteral("backgrounds/home"),
        QStringLiteral("backgrounds/card_triplet"),
        QStringLiteral("backgrounds/placeholder_printing_selector"),
        QStringLiteral("cockatrice"),
        QStringLiteral("cockatrice-logo-white"),
    };
    const QStringList expectedGroups = {
        QStringLiteral("cardback"), QStringLiteral("zones"), QStringLiteral("zones"), QStringLiteral("zones"),
        QStringLiteral("zones"),    QStringLiteral("art"),   QStringLiteral("art"),   QStringLiteral("art"),
        QStringLiteral("logo"),     QStringLiteral("logo"),
    };
    const QList<bool> expectedSchemeSplit = {true, true, true, true, true, true, false, false, false, false};

    ASSERT_EQ(slotList.size(), expectedIds.size());
    for (int i = 0; i < expectedIds.size(); ++i) {
        EXPECT_EQ(slotList.at(i).id, expectedIds.at(i));
        EXPECT_EQ(slotList.at(i).groupId, expectedGroups.at(i));
        EXPECT_FALSE(slotList.at(i).label.isEmpty());
        EXPECT_EQ(slotList.at(i).schemeSplit, expectedSchemeSplit.at(i));
        EXPECT_TRUE(slotList.at(i).curated);
    }
}

TEST(ThemeAssetCatalogueTest, CuratedSlotsCarryRecommendedSizes)
{
    const ThemeAssetCatalogue catalogue({});
    const QList<ThemeAssetSlot> slotList = catalogue.allSlots();
    const QList<QSize> expectedSizes = {
        QSize(750, 1050),  QSize(256, 256), QSize(256, 256), QSize(256, 256), QSize(256, 256),
        QSize(1920, 1080), QSize(250, 232), QSize(173, 213), QSize(300, 300), QSize(300, 300),
    };

    ASSERT_EQ(slotList.size(), expectedSizes.size());
    for (int i = 0; i < expectedSizes.size(); ++i) {
        EXPECT_TRUE(slotList.at(i).curated);
        EXPECT_TRUE(slotList.at(i).recommendedSize.isValid());
        EXPECT_EQ(slotList.at(i).recommendedSize, expectedSizes.at(i));
    }
}

TEST(ThemeAssetCatalogueTest, UserDirectoryWinsOverBundledDirectory)
{
    QTemporaryDir userDir;
    QTemporaryDir bundledDir;
    ASSERT_TRUE(userDir.isValid());
    ASSERT_TRUE(bundledDir.isValid());
    writeAsset(userDir.path(), QStringLiteral("zones/handzone.png"));
    writeAsset(bundledDir.path(), QStringLiteral("zones/handzone.png"));

    const ThemeAssetCatalogue catalogue({userDir.path(), bundledDir.path()});
    const QString userFile = QDir(userDir.path()).absoluteFilePath(QStringLiteral("zones/handzone.png"));
    const QString bundledFile = QDir(bundledDir.path()).absoluteFilePath(QStringLiteral("zones/handzone.png"));

    EXPECT_EQ(catalogue.previewPath(QStringLiteral("zones/handzone"), false), userFile);
    EXPECT_EQ(catalogue.filesFor(QStringLiteral("zones/handzone")), QStringList({userFile, bundledFile}));
}

TEST(ThemeAssetCatalogueTest, PreviewPathPrefersSchemeVariantThenPlain)
{
    QTemporaryDir userDir;
    QTemporaryDir bundledDir;
    ASSERT_TRUE(userDir.isValid());
    ASSERT_TRUE(bundledDir.isValid());
    writeAsset(userDir.path(), QStringLiteral("cardback.png"));
    writeAsset(userDir.path(), QStringLiteral("cardback-dark.jpg"));
    writeAsset(bundledDir.path(), QStringLiteral("cardback-light.svg"));
    writeAsset(userDir.path(), QStringLiteral("zones/tablezone.png"));
    writeAsset(userDir.path(), QStringLiteral("cockatrice.svg"));
    writeAsset(bundledDir.path(), QStringLiteral("cockatrice.png"));
    writeAsset(userDir.path(), QStringLiteral("cockatrice-logo-white.png"));
    writeAsset(bundledDir.path(), QStringLiteral("cockatrice-logo-white.svg"));

    const ThemeAssetCatalogue catalogue({userDir.path(), bundledDir.path()});
    const QString userDirPath = userDir.path();

    EXPECT_EQ(catalogue.previewPath(QStringLiteral("cardback"), true),
              QDir(userDirPath).absoluteFilePath(QStringLiteral("cardback-dark.jpg")));
    // A plain file in the higher-priority user directory wins over a scheme
    // variant in the bundled directory.
    EXPECT_EQ(catalogue.previewPath(QStringLiteral("cardback"), false),
              QDir(userDirPath).absoluteFilePath(QStringLiteral("cardback.png")));
    EXPECT_EQ(catalogue.previewPath(QStringLiteral("zones/tablezone"), false),
              QDir(userDirPath).absoluteFilePath(QStringLiteral("zones/tablezone.png")));
    EXPECT_EQ(catalogue.previewPath(QStringLiteral("cockatrice"), false),
              QDir(userDirPath).absoluteFilePath(QStringLiteral("cockatrice.svg")));
    EXPECT_EQ(catalogue.previewPath(QStringLiteral("cockatrice-logo-white"), false),
              QDir(userDirPath).absoluteFilePath(QStringLiteral("cockatrice-logo-white.png")));
    EXPECT_TRUE(catalogue.previewPath(QStringLiteral("missing"), true).isEmpty());
    EXPECT_TRUE(catalogue.previewPath(QStringLiteral("missing"), false).isEmpty());
}

TEST(ThemeAssetCatalogueTest, UserPlainFileBeatsLowerPrioritySchemeVariants)
{
    QTemporaryDir userDir;
    QTemporaryDir bundledDir;
    ASSERT_TRUE(userDir.isValid());
    ASSERT_TRUE(bundledDir.isValid());
    writeAsset(userDir.path(), QStringLiteral("backgrounds/home.png"));
    writeAsset(bundledDir.path(), QStringLiteral("backgrounds/home-light.jpg"));
    writeAsset(bundledDir.path(), QStringLiteral("backgrounds/home-dark.jpg"));
    writeAsset(userDir.path(), QStringLiteral("zones/handzone.jpg"));
    writeAsset(bundledDir.path(), QStringLiteral("zones/handzone.png"));
    writeAsset(bundledDir.path(), QStringLiteral("zones/handzone-light.png"));

    const ThemeAssetCatalogue catalogue({userDir.path(), bundledDir.path()});
    const QString userHome = QDir(userDir.path()).absoluteFilePath(QStringLiteral("backgrounds/home.png"));
    const QString userHandzone = QDir(userDir.path()).absoluteFilePath(QStringLiteral("zones/handzone.jpg"));

    EXPECT_EQ(catalogue.previewPath(QStringLiteral("backgrounds/home"), false), userHome);
    EXPECT_EQ(catalogue.previewPath(QStringLiteral("backgrounds/home"), true), userHome);
    EXPECT_EQ(catalogue.previewPath(QStringLiteral("zones/handzone"), false), userHandzone);
    EXPECT_EQ(catalogue.previewPath(QStringLiteral("zones/handzone"), true), userHandzone);
}

TEST(ThemeAssetCatalogueTest, FilesForListsVariantsAcrossExtensionsInDeterministicOrder)
{
    QTemporaryDir userDir;
    QTemporaryDir bundledDir;
    ASSERT_TRUE(userDir.isValid());
    ASSERT_TRUE(bundledDir.isValid());
    writeAsset(userDir.path(), QStringLiteral("icons/search.png"));
    writeAsset(userDir.path(), QStringLiteral("icons/search.jpg"));
    writeAsset(userDir.path(), QStringLiteral("icons/search-dark.svg"));
    writeAsset(userDir.path(), QStringLiteral("icons/search-light.png"));
    writeAsset(bundledDir.path(), QStringLiteral("icons/search.png"));
    writeAsset(bundledDir.path(), QStringLiteral("icons/search-dark.png"));

    const ThemeAssetCatalogue catalogue({userDir.path(), userDir.path(), bundledDir.path()});
    const QString userDirPath = userDir.path();
    const QString bundledDirPath = bundledDir.path();
    const QStringList expected = {
        QDir(userDirPath).absoluteFilePath(QStringLiteral("icons/search.png")),
        QDir(userDirPath).absoluteFilePath(QStringLiteral("icons/search.jpg")),
        QDir(userDirPath).absoluteFilePath(QStringLiteral("icons/search-dark.svg")),
        QDir(userDirPath).absoluteFilePath(QStringLiteral("icons/search-light.png")),
        QDir(bundledDirPath).absoluteFilePath(QStringLiteral("icons/search.png")),
        QDir(bundledDirPath).absoluteFilePath(QStringLiteral("icons/search-dark.png")),
    };

    EXPECT_EQ(catalogue.filesFor(QStringLiteral("icons/search")), expected);
    EXPECT_TRUE(catalogue.has(QStringLiteral("icons/search")));
    EXPECT_FALSE(catalogue.has(QStringLiteral("icons/missing")));
}

TEST(ThemeAssetCatalogueTest, DiscoversFamilyStemsAcrossDirectories)
{
    QTemporaryDir firstDir;
    QTemporaryDir secondDir;
    ASSERT_TRUE(firstDir.isValid());
    ASSERT_TRUE(secondDir.isValid());
    writeAsset(firstDir.path(), QStringLiteral("icons/search.svg"));
    writeAsset(firstDir.path(), QStringLiteral("icons/search-dark.svg"));
    writeAsset(firstDir.path(), QStringLiteral("icons/search.jpg"));
    writeAsset(firstDir.path(), QStringLiteral("icons/other.png"));
    writeAsset(firstDir.path(), QStringLiteral("icons/.hidden.png"));
    writeAsset(firstDir.path(), QStringLiteral("icons/notes.txt"));
    writeAsset(firstDir.path(), QStringLiteral("icons/mana/W.png"));
    writeAsset(firstDir.path(), QStringLiteral("counters/+1/+1.png"));
    writeAsset(firstDir.path(), QStringLiteral("phases/main1.svg"));
    writeAsset(firstDir.path(), QStringLiteral("countries/us.svg"));
    writeAsset(firstDir.path(), QStringLiteral("usericons/foo_1.svg"));
    writeAsset(secondDir.path(), QStringLiteral("icons/search-light.svg"));
    writeAsset(secondDir.path(), QStringLiteral("icons/mana/U.svg"));
    writeAsset(secondDir.path(), QStringLiteral("counters/+1/+1-dark.png"));

    const ThemeAssetCatalogue catalogue({firstDir.path(), secondDir.path()});
    const QList<ThemeAssetSlot> slotList = catalogue.allSlots();
    ASSERT_EQ(slotList.size(), 18);
    for (int i = 0; i < 10; ++i) {
        EXPECT_TRUE(slotList.at(i).curated);
    }

    const QList<ThemeAssetSlot> discovered = slotList.mid(10);
    const QStringList expectedIds = {
        QStringLiteral("icons/other"),  QStringLiteral("icons/search"),    QStringLiteral("icons/mana/U"),
        QStringLiteral("icons/mana/W"), QStringLiteral("counters/+1/+1"),  QStringLiteral("phases/main1"),
        QStringLiteral("countries/us"), QStringLiteral("usericons/foo_1"),
    };
    const QStringList expectedGroups = {
        QStringLiteral("icons"),    QStringLiteral("icons"),  QStringLiteral("mana"),      QStringLiteral("mana"),
        QStringLiteral("counters"), QStringLiteral("phases"), QStringLiteral("countries"), QStringLiteral("usericons"),
    };
    const QStringList expectedLabels = {
        QStringLiteral("other"), QStringLiteral("search"), QStringLiteral("U"),  QStringLiteral("W"),
        QStringLiteral("+1/+1"), QStringLiteral("main1"),  QStringLiteral("us"), QStringLiteral("foo_1"),
    };

    EXPECT_EQ(idsOf(discovered), expectedIds);
    ASSERT_EQ(discovered.size(), expectedIds.size());
    QSet<QString> uniqueIds;
    for (int i = 0; i < discovered.size(); ++i) {
        EXPECT_EQ(discovered.at(i).groupId, expectedGroups.at(i));
        EXPECT_EQ(discovered.at(i).label, expectedLabels.at(i));
        EXPECT_FALSE(discovered.at(i).curated);
        EXPECT_FALSE(discovered.at(i).schemeSplit);
        EXPECT_FALSE(discovered.at(i).recommendedSize.isValid());
        uniqueIds.insert(discovered.at(i).id);
    }
    EXPECT_EQ(uniqueIds.size(), discovered.size());
}

TEST(ThemeAssetCatalogueTest, MissingOrEmptySearchDirsKeepCuratedSlots)
{
    QTemporaryDir emptyDir;
    ASSERT_TRUE(emptyDir.isValid());
    const QString missingDir = QDir(emptyDir.path()).absoluteFilePath(QStringLiteral("missing"));

    const ThemeAssetCatalogue catalogue({missingDir, emptyDir.path()});
    EXPECT_EQ(catalogue.allSlots().size(), 10);
    EXPECT_TRUE(catalogue.allSlots().first().curated);
    EXPECT_TRUE(catalogue.filesFor(QStringLiteral("cardback")).isEmpty());
    EXPECT_TRUE(catalogue.previewPath(QStringLiteral("cardback"), true).isEmpty());
    EXPECT_FALSE(catalogue.has(QStringLiteral("cardback")));

    const ThemeAssetCatalogue emptyCatalogue({});
    EXPECT_EQ(emptyCatalogue.allSlots().size(), 10);
}
