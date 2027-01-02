#include "interface/theme_overlay.h"

#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QIODevice>
#include <QString>
#include <QStringList>
#include <QTemporaryDir>
#include <gtest/gtest.h>

namespace
{
void writeBytes(const QString &path, const QByteArray &bytes)
{
    ASSERT_TRUE(QDir().mkpath(QFileInfo(path).absolutePath()));
    QFile file(path);
    ASSERT_TRUE(file.open(QIODevice::WriteOnly));
    ASSERT_EQ(file.write(bytes), bytes.size());
    file.close();
}

QByteArray readBytes(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    return file.readAll();
}

QString pathIn(const QString &root, const QString &relativePath)
{
    return QDir(root).absoluteFilePath(relativePath);
}

QStringList sourceFiles(const QString &root, const QStringList &relativePaths)
{
    QStringList paths;
    for (const QString &relativePath : relativePaths) {
        paths.append(pathIn(root, relativePath));
    }
    return paths;
}
} // namespace

TEST(ThemeOverlayTest, PortIntoEmptyOverlayCopiesAllVariants)
{
    QTemporaryDir tempDir;
    ASSERT_TRUE(tempDir.isValid());
    const QString overlayDir = pathIn(tempDir.path(), QStringLiteral("overlay"));
    const QString sourceDir = pathIn(tempDir.path(), QStringLiteral("source"));
    writeBytes(pathIn(sourceDir, QStringLiteral("zones/handzone.png")), QByteArrayLiteral("plain"));
    writeBytes(pathIn(sourceDir, QStringLiteral("zones/handzone-dark.png")), QByteArrayLiteral("dark"));
    writeBytes(pathIn(sourceDir, QStringLiteral("zones/handzone-light.jpg")), QByteArrayLiteral("light"));
    writeBytes(pathIn(sourceDir, QStringLiteral("zones/other.png")), QByteArrayLiteral("other"));

    ThemeOverlay overlay(overlayDir, {sourceDir});
    EXPECT_FALSE(QFileInfo::exists(overlayDir));

    const QStringList sources =
        sourceFiles(sourceDir, {QStringLiteral("zones/handzone.png"), QStringLiteral("zones/handzone-dark.png"),
                                QStringLiteral("zones/handzone-light.jpg")});
    ASSERT_TRUE(overlay.portSlot(QStringLiteral("zones/handzone"), sources, false));
    EXPECT_TRUE(QFileInfo(overlayDir).isDir());

    const QString plainPath = pathIn(overlayDir, QStringLiteral("zones/handzone.png"));
    const QString darkPath = pathIn(overlayDir, QStringLiteral("zones/handzone-dark.png"));
    const QString lightPath = pathIn(overlayDir, QStringLiteral("zones/handzone-light.jpg"));
    EXPECT_EQ(readBytes(plainPath), QByteArrayLiteral("plain"));
    EXPECT_EQ(readBytes(darkPath), QByteArrayLiteral("dark"));
    EXPECT_EQ(readBytes(lightPath), QByteArrayLiteral("light"));
    EXPECT_FALSE(QFileInfo::exists(pathIn(overlayDir, QStringLiteral("zones/other.png"))));
    EXPECT_FALSE(QFileInfo::exists(plainPath + QStringLiteral(".bak")));

    const QStringList expectedList = {plainPath, darkPath, lightPath};
    EXPECT_EQ(overlay.overlayFiles(QStringLiteral("zones/handzone")), expectedList);
    EXPECT_EQ(overlay.conflictsForPort(QStringLiteral("zones/handzone")), expectedList);
}

TEST(ThemeOverlayTest, PortClearsStaleDarkVariantWhenSourceOnlyHasPlain)
{
    QTemporaryDir tempDir;
    ASSERT_TRUE(tempDir.isValid());
    const QString overlayDir = tempDir.path();
    const QString sourceDir = pathIn(tempDir.path(), QStringLiteral("source"));
    const QString darkPath = pathIn(overlayDir, QStringLiteral("zones/handzone-dark.png"));
    const QString plainPath = pathIn(overlayDir, QStringLiteral("zones/handzone.png"));
    writeBytes(darkPath, QByteArrayLiteral("old-dark"));
    writeBytes(pathIn(sourceDir, QStringLiteral("zones/handzone.png")), QByteArrayLiteral("new-plain"));

    ThemeOverlay overlay(overlayDir, {sourceDir});
    ASSERT_TRUE(overlay.portSlot(QStringLiteral("zones/handzone"),
                                 sourceFiles(sourceDir, {QStringLiteral("zones/handzone.png")}), true));

    EXPECT_FALSE(QFileInfo::exists(darkPath));
    EXPECT_EQ(readBytes(darkPath + QStringLiteral(".bak")), QByteArrayLiteral("old-dark"));
    EXPECT_EQ(readBytes(plainPath), QByteArrayLiteral("new-plain"));
    EXPECT_EQ(overlay.overlayFiles(QStringLiteral("zones/handzone")), QStringList{plainPath});
}

TEST(ThemeOverlayTest, UnconfirmedConflictWritesNothingAndConfirmedCreatesBackup)
{
    QTemporaryDir tempDir;
    ASSERT_TRUE(tempDir.isValid());
    const QString overlayDir = tempDir.path();
    const QString sourceDir = pathIn(tempDir.path(), QStringLiteral("source"));
    const QString destination = pathIn(overlayDir, QStringLiteral("zones/handzone.png"));
    writeBytes(destination, QByteArrayLiteral("old"));
    writeBytes(pathIn(sourceDir, QStringLiteral("zones/handzone.png")), QByteArrayLiteral("new"));

    ThemeOverlay overlay(overlayDir, {sourceDir});
    const QStringList sources = sourceFiles(sourceDir, {QStringLiteral("zones/handzone.png")});

    EXPECT_FALSE(overlay.portSlot(QStringLiteral("zones/handzone"), sources, false));
    EXPECT_EQ(readBytes(destination), QByteArrayLiteral("old"));
    EXPECT_FALSE(QFileInfo::exists(destination + QStringLiteral(".bak")));

    EXPECT_TRUE(overlay.portSlot(QStringLiteral("zones/handzone"), sources, true));
    EXPECT_EQ(readBytes(destination), QByteArrayLiteral("new"));
    EXPECT_EQ(readBytes(destination + QStringLiteral(".bak")), QByteArrayLiteral("old"));
}

TEST(ThemeOverlayTest, ResetSlotDeletesOnlySlotFiles)
{
    QTemporaryDir tempDir;
    ASSERT_TRUE(tempDir.isValid());
    const QString overlayDir = tempDir.path();
    const QString plainPath = pathIn(overlayDir, QStringLiteral("zones/handzone.png"));
    const QString darkPath = pathIn(overlayDir, QStringLiteral("zones/handzone-dark.jpg"));
    const QString iconPath = pathIn(overlayDir, QStringLiteral("icons/search.png"));
    const QString notesPath = pathIn(overlayDir, QStringLiteral("notes.txt"));
    writeBytes(plainPath, QByteArrayLiteral("plain"));
    writeBytes(darkPath, QByteArrayLiteral("dark"));
    writeBytes(iconPath, QByteArrayLiteral("icon"));
    writeBytes(notesPath, QByteArrayLiteral("notes"));

    ThemeOverlay overlay(overlayDir, {overlayDir});
    ASSERT_TRUE(overlay.resetSlot(QStringLiteral("zones/handzone")));

    EXPECT_FALSE(QFileInfo::exists(plainPath));
    EXPECT_FALSE(QFileInfo::exists(darkPath));
    EXPECT_TRUE(QFileInfo::exists(iconPath));
    EXPECT_TRUE(QFileInfo::exists(notesPath));
    EXPECT_TRUE(overlay.resetSlot(QStringLiteral("zones/handzone")));
}

TEST(ThemeOverlayTest, ResetAllDeletesOnlyCatalogueOwnedSlotFiles)
{
    QTemporaryDir tempDir;
    ASSERT_TRUE(tempDir.isValid());
    const QString overlayDir = tempDir.path();
    const QString handPath = pathIn(overlayDir, QStringLiteral("zones/handzone.png"));
    const QString iconPath = pathIn(overlayDir, QStringLiteral("icons/search.png"));
    const QString customPath = pathIn(overlayDir, QStringLiteral("backgrounds/custom.png"));
    const QString palettePath = pathIn(overlayDir, QStringLiteral("palette-dark.toml"));
    const QString notesPath = pathIn(overlayDir, QStringLiteral("notes.txt"));
    writeBytes(handPath, QByteArrayLiteral("hand"));
    writeBytes(iconPath, QByteArrayLiteral("icon"));
    writeBytes(customPath, QByteArrayLiteral("custom"));
    writeBytes(palettePath, QByteArrayLiteral("palette"));
    writeBytes(notesPath, QByteArrayLiteral("notes"));

    ThemeOverlay overlay(overlayDir, {overlayDir});
    ASSERT_TRUE(overlay.resetAll());

    EXPECT_FALSE(QFileInfo::exists(handPath));
    EXPECT_FALSE(QFileInfo::exists(iconPath));
    EXPECT_TRUE(QFileInfo::exists(customPath));
    EXPECT_TRUE(QFileInfo::exists(palettePath));
    EXPECT_TRUE(QFileInfo::exists(notesPath));
}

TEST(ThemeOverlayTest, RestoreSessionReturnsExactPreSessionState)
{
    QTemporaryDir tempDir;
    ASSERT_TRUE(tempDir.isValid());
    const QString overlayDir = tempDir.path();
    const QString sourceDir = pathIn(tempDir.path(), QStringLiteral("source"));
    const QString darkPath = pathIn(overlayDir, QStringLiteral("zones/handzone-dark.png"));
    const QString plainPath = pathIn(overlayDir, QStringLiteral("zones/handzone.png"));
    const QString iconPath = pathIn(overlayDir, QStringLiteral("icons/search.png"));
    const QString notesPath = pathIn(overlayDir, QStringLiteral("notes.txt"));
    const QString homeDir = pathIn(overlayDir, QStringLiteral("backgrounds"));
    const QString homePath = pathIn(overlayDir, QStringLiteral("backgrounds/home.png"));
    writeBytes(darkPath, QByteArrayLiteral("existing-dark"));
    writeBytes(iconPath, QByteArrayLiteral("existing-icon"));
    writeBytes(notesPath, QByteArrayLiteral("keep"));
    writeBytes(pathIn(sourceDir, QStringLiteral("zones/handzone.png")), QByteArrayLiteral("new-plain"));
    writeBytes(pathIn(sourceDir, QStringLiteral("backgrounds/home.png")), QByteArrayLiteral("new-home"));

    ThemeOverlay overlay(overlayDir, {sourceDir});
    ASSERT_TRUE(overlay.beginSession());
    EXPECT_TRUE(overlay.beginSession());

    ASSERT_TRUE(overlay.portSlot(QStringLiteral("zones/handzone"),
                                 sourceFiles(sourceDir, {QStringLiteral("zones/handzone.png")}), true));
    ASSERT_TRUE(overlay.portSlot(QStringLiteral("backgrounds/home"),
                                 sourceFiles(sourceDir, {QStringLiteral("backgrounds/home.png")}), false));
    ASSERT_TRUE(overlay.resetSlot(QStringLiteral("icons/search")));

    EXPECT_FALSE(QFileInfo::exists(darkPath));
    EXPECT_TRUE(QFileInfo::exists(darkPath + QStringLiteral(".bak")));
    EXPECT_TRUE(QFileInfo::exists(plainPath));
    EXPECT_TRUE(QFileInfo::exists(homePath));
    EXPECT_FALSE(QFileInfo::exists(iconPath));

    ASSERT_TRUE(overlay.restoreSession());
    EXPECT_EQ(readBytes(darkPath), QByteArrayLiteral("existing-dark"));
    EXPECT_FALSE(QFileInfo::exists(darkPath + QStringLiteral(".bak")));
    EXPECT_FALSE(QFileInfo::exists(plainPath));
    EXPECT_FALSE(QFileInfo::exists(homePath));
    EXPECT_FALSE(QFileInfo::exists(homeDir));
    EXPECT_EQ(readBytes(iconPath), QByteArrayLiteral("existing-icon"));
    EXPECT_EQ(readBytes(notesPath), QByteArrayLiteral("keep"));
    EXPECT_FALSE(overlay.restoreSession());
}

TEST(ThemeOverlayTest, EndSessionKeepsChangesAndBackups)
{
    QTemporaryDir tempDir;
    ASSERT_TRUE(tempDir.isValid());
    const QString overlayDir = tempDir.path();
    const QString sourceDir = pathIn(tempDir.path(), QStringLiteral("source"));
    const QString destination = pathIn(overlayDir, QStringLiteral("zones/handzone.png"));
    writeBytes(destination, QByteArrayLiteral("old"));
    writeBytes(pathIn(sourceDir, QStringLiteral("zones/handzone.png")), QByteArrayLiteral("new"));

    ThemeOverlay overlay(overlayDir, {sourceDir});
    ASSERT_TRUE(overlay.beginSession());
    ASSERT_TRUE(overlay.portSlot(QStringLiteral("zones/handzone"),
                                 sourceFiles(sourceDir, {QStringLiteral("zones/handzone.png")}), true));
    overlay.endSession();

    EXPECT_EQ(readBytes(destination), QByteArrayLiteral("new"));
    EXPECT_EQ(readBytes(destination + QStringLiteral(".bak")), QByteArrayLiteral("old"));
    EXPECT_FALSE(overlay.restoreSession());
    EXPECT_EQ(readBytes(destination), QByteArrayLiteral("new"));
}

TEST(ThemeOverlayTest, BackupIsMadeOncePerSessionAndNotForSessionCreatedFiles)
{
    QTemporaryDir tempDir;
    ASSERT_TRUE(tempDir.isValid());
    const QString overlayDir = tempDir.path();
    const QString sourceDir = pathIn(tempDir.path(), QStringLiteral("source"));
    const QString handPath = pathIn(overlayDir, QStringLiteral("zones/handzone.png"));
    const QString homePath = pathIn(overlayDir, QStringLiteral("backgrounds/home.png"));
    writeBytes(handPath, QByteArrayLiteral("original"));
    writeBytes(pathIn(sourceDir, QStringLiteral("zones/handzone.png")), QByteArrayLiteral("first"));
    writeBytes(pathIn(sourceDir, QStringLiteral("backgrounds/home.png")), QByteArrayLiteral("home-first"));

    ThemeOverlay overlay(overlayDir, {sourceDir});
    ASSERT_TRUE(overlay.beginSession());
    ASSERT_TRUE(overlay.portSlot(QStringLiteral("zones/handzone"),
                                 sourceFiles(sourceDir, {QStringLiteral("zones/handzone.png")}), true));
    ASSERT_TRUE(overlay.portSlot(QStringLiteral("backgrounds/home"),
                                 sourceFiles(sourceDir, {QStringLiteral("backgrounds/home.png")}), false));

    writeBytes(pathIn(sourceDir, QStringLiteral("zones/handzone.png")), QByteArrayLiteral("second"));
    writeBytes(pathIn(sourceDir, QStringLiteral("backgrounds/home.png")), QByteArrayLiteral("home-second"));
    ASSERT_TRUE(overlay.portSlot(QStringLiteral("zones/handzone"),
                                 sourceFiles(sourceDir, {QStringLiteral("zones/handzone.png")}), true));
    ASSERT_TRUE(overlay.portSlot(QStringLiteral("backgrounds/home"),
                                 sourceFiles(sourceDir, {QStringLiteral("backgrounds/home.png")}), true));

    EXPECT_EQ(readBytes(handPath), QByteArrayLiteral("second"));
    EXPECT_EQ(readBytes(handPath + QStringLiteral(".bak")), QByteArrayLiteral("original"));
    EXPECT_EQ(readBytes(homePath), QByteArrayLiteral("home-second"));
    EXPECT_FALSE(QFileInfo::exists(homePath + QStringLiteral(".bak")));

    ASSERT_TRUE(overlay.restoreSession());
    EXPECT_EQ(readBytes(handPath), QByteArrayLiteral("original"));
    EXPECT_FALSE(QFileInfo::exists(handPath + QStringLiteral(".bak")));
    EXPECT_FALSE(QFileInfo::exists(homePath));
}

TEST(ThemeOverlayTest, MissingDirsAndEmptySourcesAreSafeNoOps)
{
    QTemporaryDir tempDir;
    ASSERT_TRUE(tempDir.isValid());
    const QString overlayDir = pathIn(tempDir.path(), QStringLiteral("missing-overlay"));
    const QString missingSource = pathIn(tempDir.path(), QStringLiteral("missing-source/zones/handzone.png"));

    ThemeOverlay overlay(overlayDir, {});
    EXPECT_TRUE(overlay.overlayFiles(QStringLiteral("zones/handzone")).isEmpty());
    EXPECT_TRUE(overlay.conflictsForPort(QStringLiteral("zones/handzone")).isEmpty());
    EXPECT_FALSE(overlay.portSlot(QStringLiteral("zones/handzone"), {}, false));
    EXPECT_FALSE(overlay.portSlot(QStringLiteral("zones/handzone"), {missingSource}, false));
    EXPECT_FALSE(overlay.portSlot(QStringLiteral("../escape"), {missingSource}, true));
    EXPECT_FALSE(overlay.resetSlot(QStringLiteral("../escape")));
    EXPECT_FALSE(QFileInfo::exists(overlayDir));
    EXPECT_TRUE(overlay.resetSlot(QStringLiteral("zones/handzone")));
    EXPECT_TRUE(overlay.resetAll());
    EXPECT_FALSE(overlay.restoreSession());

    ASSERT_TRUE(overlay.beginSession());
    EXPECT_TRUE(overlay.restoreSession());
    EXPECT_FALSE(QFileInfo::exists(overlayDir));
}

TEST(ThemeOverlayTest, EmptySourceListLeavesExistingOverlayUntouched)
{
    QTemporaryDir tempDir;
    ASSERT_TRUE(tempDir.isValid());
    const QString overlayDir = tempDir.path();
    const QString destination = pathIn(overlayDir, QStringLiteral("zones/handzone.png"));
    writeBytes(destination, QByteArrayLiteral("old"));

    ThemeOverlay overlay(overlayDir, {overlayDir});
    EXPECT_FALSE(overlay.portSlot(QStringLiteral("zones/handzone"), {}, true));
    EXPECT_EQ(readBytes(destination), QByteArrayLiteral("old"));
    EXPECT_FALSE(QFileInfo::exists(destination + QStringLiteral(".bak")));
}

TEST(ThemeOverlayTest, ImportSlotImageWritesPlainFileAndRemovesSchemeVariants)
{
    QTemporaryDir tempDir;
    ASSERT_TRUE(tempDir.isValid());
    const QString overlayDir = pathIn(tempDir.path(), QStringLiteral("overlay"));
    const QString sourceDir = pathIn(tempDir.path(), QStringLiteral("picked"));
    const QString sourceFile = pathIn(sourceDir, QStringLiteral("holiday-dark.PNG"));
    const QString darkPath = pathIn(overlayDir, QStringLiteral("zones/handzone-dark.png"));
    const QString lightPath = pathIn(overlayDir, QStringLiteral("zones/handzone-light.jpg"));
    const QString plainPath = pathIn(overlayDir, QStringLiteral("zones/handzone.png"));
    writeBytes(sourceFile, QByteArrayLiteral("custom"));
    writeBytes(darkPath, QByteArrayLiteral("old-dark"));
    writeBytes(lightPath, QByteArrayLiteral("old-light"));
    writeBytes(plainPath, QByteArrayLiteral("old-plain"));

    ThemeOverlay overlay(overlayDir, {});
    ASSERT_TRUE(overlay.importSlotImage(QStringLiteral("zones/handzone"), sourceFile, true));

    const QString destination = pathIn(overlayDir, QStringLiteral("zones/handzone.png"));
    EXPECT_EQ(readBytes(destination), QByteArrayLiteral("custom"));
    EXPECT_FALSE(QFileInfo::exists(darkPath));
    EXPECT_FALSE(QFileInfo::exists(lightPath));
    EXPECT_EQ(readBytes(destination + QStringLiteral(".bak")), QByteArrayLiteral("old-plain"));
    EXPECT_EQ(readBytes(darkPath + QStringLiteral(".bak")), QByteArrayLiteral("old-dark"));
    EXPECT_EQ(readBytes(lightPath + QStringLiteral(".bak")), QByteArrayLiteral("old-light"));
    EXPECT_EQ(overlay.overlayFiles(QStringLiteral("zones/handzone")), QStringList{destination});
    EXPECT_EQ(readBytes(sourceFile), QByteArrayLiteral("custom"));
}

TEST(ThemeOverlayTest, ImportSlotImageRefusesUnconfirmedConflictAndRestoresOnCancel)
{
    QTemporaryDir tempDir;
    ASSERT_TRUE(tempDir.isValid());
    const QString overlayDir = pathIn(tempDir.path(), QStringLiteral("overlay"));
    const QString sourceDir = pathIn(tempDir.path(), QStringLiteral("picked"));
    const QString sourceFile = pathIn(sourceDir, QStringLiteral("holiday-dark.JPEG"));
    const QString darkPath = pathIn(overlayDir, QStringLiteral("zones/handzone-dark.png"));
    const QString lightPath = pathIn(overlayDir, QStringLiteral("zones/handzone-light.svg"));
    writeBytes(sourceFile, QByteArrayLiteral("custom"));
    writeBytes(darkPath, QByteArrayLiteral("old-dark"));
    writeBytes(lightPath, QByteArrayLiteral("old-light"));

    ThemeOverlay overlay(overlayDir, {});
    ASSERT_TRUE(overlay.beginSession());
    EXPECT_FALSE(overlay.hasSessionChanges());

    EXPECT_FALSE(overlay.importSlotImage(QStringLiteral("zones/handzone"), sourceFile, false));
    EXPECT_EQ(readBytes(darkPath), QByteArrayLiteral("old-dark"));
    EXPECT_EQ(readBytes(lightPath), QByteArrayLiteral("old-light"));
    EXPECT_FALSE(QFileInfo::exists(pathIn(overlayDir, QStringLiteral("zones/handzone.jpeg"))));
    EXPECT_FALSE(overlay.hasSessionChanges());

    ASSERT_TRUE(overlay.importSlotImage(QStringLiteral("zones/handzone"), sourceFile, true));
    const QString plainPath = pathIn(overlayDir, QStringLiteral("zones/handzone.jpeg"));
    EXPECT_EQ(readBytes(plainPath), QByteArrayLiteral("custom"));
    EXPECT_FALSE(QFileInfo::exists(darkPath));
    EXPECT_FALSE(QFileInfo::exists(lightPath));
    EXPECT_TRUE(overlay.hasSessionChanges());

    ASSERT_TRUE(overlay.restoreSession());
    EXPECT_FALSE(overlay.hasSessionChanges());
    EXPECT_FALSE(QFileInfo::exists(plainPath));
    EXPECT_FALSE(QFileInfo::exists(plainPath + QStringLiteral(".bak")));
    EXPECT_FALSE(QFileInfo::exists(darkPath + QStringLiteral(".bak")));
    EXPECT_EQ(readBytes(darkPath), QByteArrayLiteral("old-dark"));
    EXPECT_EQ(readBytes(lightPath), QByteArrayLiteral("old-light"));
}

TEST(ThemeOverlayTest, ImportSlotImageRefusesUnsupportedOrUnreadableSourceWithoutWriting)
{
    QTemporaryDir tempDir;
    ASSERT_TRUE(tempDir.isValid());
    const QString overlayDir = pathIn(tempDir.path(), QStringLiteral("overlay"));
    const QString sourceDir = pathIn(tempDir.path(), QStringLiteral("picked"));
    const QString existingPath = pathIn(overlayDir, QStringLiteral("zones/handzone.png"));
    const QString notesPath = pathIn(sourceDir, QStringLiteral("notes.txt"));
    const QString pngPath = pathIn(sourceDir, QStringLiteral("holiday.png"));
    writeBytes(existingPath, QByteArrayLiteral("old"));
    writeBytes(notesPath, QByteArrayLiteral("not-an-image"));
    writeBytes(pngPath, QByteArrayLiteral("image"));

    ThemeOverlay overlay(overlayDir, {});
    ASSERT_TRUE(overlay.beginSession());

    EXPECT_FALSE(overlay.importSlotImage(QStringLiteral("zones/handzone"), notesPath, true));
    EXPECT_FALSE(overlay.importSlotImage(QStringLiteral("zones/handzone"),
                                         pathIn(sourceDir, QStringLiteral("missing.png")), true));
    EXPECT_FALSE(overlay.importSlotImage(QStringLiteral("../escape"), pngPath, true));
    EXPECT_EQ(readBytes(existingPath), QByteArrayLiteral("old"));
    EXPECT_FALSE(QFileInfo::exists(existingPath + QStringLiteral(".bak")));
    EXPECT_FALSE(overlay.hasSessionChanges());
}

TEST(ThemeOverlayTest, HasSessionChangesTracksMutationsAndSessionLifecycle)
{
    QTemporaryDir tempDir;
    ASSERT_TRUE(tempDir.isValid());
    const QString overlayDir = tempDir.path();
    const QString existingPath = pathIn(overlayDir, QStringLiteral("zones/handzone.png"));
    const QString sourceDir = pathIn(tempDir.path(), QStringLiteral("source"));
    const QString sourcePath = pathIn(sourceDir, QStringLiteral("zones/handzone.png"));
    writeBytes(existingPath, QByteArrayLiteral("old"));
    writeBytes(sourcePath, QByteArrayLiteral("new"));

    ThemeOverlay overlay(overlayDir, {sourceDir});
    EXPECT_FALSE(overlay.hasSessionChanges());

    ASSERT_TRUE(overlay.beginSession());
    EXPECT_FALSE(overlay.hasSessionChanges());
    ASSERT_TRUE(overlay.resetSlot(QStringLiteral("zones/handzone")));
    EXPECT_TRUE(overlay.hasSessionChanges());
    ASSERT_TRUE(overlay.restoreSession());
    EXPECT_FALSE(overlay.hasSessionChanges());

    ASSERT_TRUE(overlay.beginSession());
    ASSERT_TRUE(overlay.portSlot(QStringLiteral("zones/handzone"), {sourcePath}, true));
    EXPECT_TRUE(overlay.hasSessionChanges());
    overlay.endSession();
    EXPECT_FALSE(overlay.hasSessionChanges());
}

TEST(ThemeOverlayTest, MaterializeThemeMergesLowerPrecedenceFirstAndSkipsBak)
{
    QTemporaryDir tempDir;
    ASSERT_TRUE(tempDir.isValid());
    const QString userDir = pathIn(tempDir.path(), QStringLiteral("themes/My Theme"));
    const QString bundledDir = pathIn(tempDir.path(), QStringLiteral("bundled/My Theme"));
    const QString destination = pathIn(tempDir.path(), QStringLiteral("themes/New Theme"));
    writeBytes(pathIn(bundledDir, QStringLiteral("theme.cfg")), QByteArrayLiteral("bundled-cfg"));
    writeBytes(pathIn(bundledDir, QStringLiteral("zones/handzone.png")), QByteArrayLiteral("bundled-hand"));
    writeBytes(pathIn(bundledDir, QStringLiteral("bundled-only.txt")), QByteArrayLiteral("bundled-only"));
    writeBytes(pathIn(userDir, QStringLiteral("zones/handzone.png")), QByteArrayLiteral("user-hand"));
    writeBytes(pathIn(userDir, QStringLiteral("custom.png")), QByteArrayLiteral("user-custom"));
    writeBytes(pathIn(userDir, QStringLiteral("zones/handzone.png.bak")), QByteArrayLiteral("backup"));
    writeBytes(pathIn(userDir, QStringLiteral("theme.cfg.BAK")), QByteArrayLiteral("backup-cfg"));

    ASSERT_TRUE(ThemeOverlay::materializeTheme({userDir, bundledDir}, destination));

    EXPECT_EQ(readBytes(pathIn(destination, QStringLiteral("theme.cfg"))), QByteArrayLiteral("bundled-cfg"));
    EXPECT_EQ(readBytes(pathIn(destination, QStringLiteral("zones/handzone.png"))), QByteArrayLiteral("user-hand"));
    EXPECT_EQ(readBytes(pathIn(destination, QStringLiteral("bundled-only.txt"))), QByteArrayLiteral("bundled-only"));
    EXPECT_EQ(readBytes(pathIn(destination, QStringLiteral("custom.png"))), QByteArrayLiteral("user-custom"));
    EXPECT_FALSE(QFileInfo::exists(pathIn(destination, QStringLiteral("zones/handzone.png.bak"))));
    EXPECT_FALSE(QFileInfo::exists(pathIn(destination, QStringLiteral("theme.cfg.BAK"))));
    EXPECT_EQ(readBytes(pathIn(userDir, QStringLiteral("zones/handzone.png"))), QByteArrayLiteral("user-hand"));
}

TEST(ThemeOverlayTest, MaterializeThemeSkipsBundledVariantsShadowedByCustomPlain)
{
    QTemporaryDir tempDir;
    ASSERT_TRUE(tempDir.isValid());
    const QString userDir = pathIn(tempDir.path(), QStringLiteral("themes/My Theme"));
    const QString bundledDir = pathIn(tempDir.path(), QStringLiteral("bundled/My Theme"));
    const QString destination = pathIn(tempDir.path(), QStringLiteral("themes/New Theme"));
    writeBytes(pathIn(userDir, QStringLiteral("zones/handzone.png")), QByteArrayLiteral("custom-hand"));
    writeBytes(pathIn(bundledDir, QStringLiteral("zones/handzone.png")), QByteArrayLiteral("bundled-hand"));
    writeBytes(pathIn(bundledDir, QStringLiteral("zones/handzone-light.png")), QByteArrayLiteral("bundled-light"));
    writeBytes(pathIn(bundledDir, QStringLiteral("zones/tablezone.png")), QByteArrayLiteral("bundled-table"));
    writeBytes(pathIn(bundledDir, QStringLiteral("zones/tablezone-dark.png")), QByteArrayLiteral("bundled-table-dark"));

    ASSERT_TRUE(ThemeOverlay::materializeTheme({userDir, bundledDir}, destination));

    EXPECT_EQ(readBytes(pathIn(destination, QStringLiteral("zones/handzone.png"))), QByteArrayLiteral("custom-hand"));
    EXPECT_FALSE(QFileInfo::exists(pathIn(destination, QStringLiteral("zones/handzone-light.png"))));
    EXPECT_EQ(readBytes(pathIn(destination, QStringLiteral("zones/tablezone.png"))),
              QByteArrayLiteral("bundled-table"));
    EXPECT_EQ(readBytes(pathIn(destination, QStringLiteral("zones/tablezone-dark.png"))),
              QByteArrayLiteral("bundled-table-dark"));
}

TEST(ThemeOverlayTest, MaterializeThemeSkipsLowerPrecedencePlainOfAnotherExtension)
{
    QTemporaryDir tempDir;
    ASSERT_TRUE(tempDir.isValid());
    const QString userDir = pathIn(tempDir.path(), QStringLiteral("themes/My Theme"));
    const QString bundledDir = pathIn(tempDir.path(), QStringLiteral("bundled/My Theme"));
    const QString destination = pathIn(tempDir.path(), QStringLiteral("themes/New Theme"));
    writeBytes(pathIn(userDir, QStringLiteral("backgrounds/home.jpg")), QByteArrayLiteral("custom-home"));
    writeBytes(pathIn(bundledDir, QStringLiteral("backgrounds/home.png")), QByteArrayLiteral("bundled-home"));
    writeBytes(pathIn(bundledDir, QStringLiteral("backgrounds/home-light.png")), QByteArrayLiteral("bundled-light"));

    ASSERT_TRUE(ThemeOverlay::materializeTheme({userDir, bundledDir}, destination));

    EXPECT_EQ(readBytes(pathIn(destination, QStringLiteral("backgrounds/home.jpg"))), QByteArrayLiteral("custom-home"));
    EXPECT_FALSE(QFileInfo::exists(pathIn(destination, QStringLiteral("backgrounds/home.png"))));
    EXPECT_FALSE(QFileInfo::exists(pathIn(destination, QStringLiteral("backgrounds/home-light.png"))));
}

TEST(ThemeOverlayTest, MaterializeThemeRefusesExistingDestination)
{
    QTemporaryDir tempDir;
    ASSERT_TRUE(tempDir.isValid());
    const QString sourceDir = pathIn(tempDir.path(), QStringLiteral("source"));
    const QString destination = pathIn(tempDir.path(), QStringLiteral("themes/Existing"));
    writeBytes(pathIn(sourceDir, QStringLiteral("custom.png")), QByteArrayLiteral("new"));
    writeBytes(pathIn(destination, QStringLiteral("keep.txt")), QByteArrayLiteral("keep"));

    EXPECT_FALSE(ThemeOverlay::materializeTheme({sourceDir}, destination));
    EXPECT_EQ(readBytes(pathIn(destination, QStringLiteral("keep.txt"))), QByteArrayLiteral("keep"));
    EXPECT_FALSE(QFileInfo::exists(pathIn(destination, QStringLiteral("custom.png"))));
}

TEST(ThemeOverlayTest, MaterializeThemeLeavesPartialCopyForCallerCleanupOnFailure)
{
    QTemporaryDir tempDir;
    ASSERT_TRUE(tempDir.isValid());
    const QString bundledDir = pathIn(tempDir.path(), QStringLiteral("bundled"));
    const QString missingSource = pathIn(tempDir.path(), QStringLiteral("missing"));
    const QString destination = pathIn(tempDir.path(), QStringLiteral("themes/Partial"));
    writeBytes(pathIn(bundledDir, QStringLiteral("zone.png")), QByteArrayLiteral("bundled"));

    EXPECT_FALSE(ThemeOverlay::materializeTheme({missingSource, bundledDir}, destination));
    EXPECT_EQ(readBytes(pathIn(destination, QStringLiteral("zone.png"))), QByteArrayLiteral("bundled"));
    ASSERT_TRUE(QDir(destination).removeRecursively());
    EXPECT_FALSE(QFileInfo::exists(destination));
}

TEST(ThemeOverlayTest, RestoreSessionRemovesUserDirCreatedByFirstWrite)
{
    QTemporaryDir tempDir;
    ASSERT_TRUE(tempDir.isValid());
    const QString overlayDir = pathIn(tempDir.path(), QStringLiteral("themes/Fabric"));
    const QString sourceDir = pathIn(tempDir.path(), QStringLiteral("bundled/Fabric"));
    const QString sourcePath = pathIn(sourceDir, QStringLiteral("zones/handzone.png"));
    writeBytes(sourcePath, QByteArrayLiteral("new-hand"));

    ThemeOverlay overlay(overlayDir, {sourceDir});
    ASSERT_TRUE(overlay.beginSession());
    // ThemeManager::writableThemeDir creates the overlay root before the first write.
    ASSERT_TRUE(QDir().mkpath(overlayDir));
    ASSERT_TRUE(overlay.portSlot(QStringLiteral("zones/handzone"), {sourcePath}, false));
    ASSERT_TRUE(QFileInfo::exists(pathIn(overlayDir, QStringLiteral("zones/handzone.png"))));

    ASSERT_TRUE(overlay.restoreSession());
    EXPECT_FALSE(QFileInfo::exists(overlayDir));
}

TEST(ThemeOverlayTest, ResetSlotRemovesEmptySessionCreatedDirs)
{
    QTemporaryDir tempDir;
    ASSERT_TRUE(tempDir.isValid());
    const QString overlayDir = pathIn(tempDir.path(), QStringLiteral("themes/Fabric"));
    const QString sourceDir = pathIn(tempDir.path(), QStringLiteral("bundled/Fabric"));
    const QString sourcePath = pathIn(sourceDir, QStringLiteral("zones/handzone.png"));
    writeBytes(sourcePath, QByteArrayLiteral("new-hand"));

    ThemeOverlay overlay(overlayDir, {sourceDir});
    ASSERT_TRUE(overlay.beginSession());
    ASSERT_TRUE(QDir().mkpath(overlayDir));
    ASSERT_TRUE(overlay.portSlot(QStringLiteral("zones/handzone"), {sourcePath}, false));
    ASSERT_TRUE(QFileInfo::exists(pathIn(overlayDir, QStringLiteral("zones/handzone.png"))));

    ASSERT_TRUE(overlay.resetSlot(QStringLiteral("zones/handzone")));
    EXPECT_FALSE(QFileInfo::exists(overlayDir));
    EXPECT_TRUE(overlay.hasSessionChanges());
    ASSERT_TRUE(overlay.restoreSession());
    EXPECT_FALSE(overlay.hasSessionChanges());
}

TEST(ThemeOverlayTest, RestoreSessionKeepsPreExistingEmptyUserDir)
{
    QTemporaryDir tempDir;
    ASSERT_TRUE(tempDir.isValid());
    const QString overlayDir = pathIn(tempDir.path(), QStringLiteral("themes/Fabric"));
    const QString sourceDir = pathIn(tempDir.path(), QStringLiteral("bundled/Fabric"));
    const QString sourcePath = pathIn(sourceDir, QStringLiteral("zones/handzone.png"));
    writeBytes(sourcePath, QByteArrayLiteral("new-hand"));
    ASSERT_TRUE(QDir().mkpath(overlayDir));

    ThemeOverlay overlay(overlayDir, {sourceDir});
    ASSERT_TRUE(overlay.beginSession());
    ASSERT_TRUE(overlay.portSlot(QStringLiteral("zones/handzone"), {sourcePath}, false));

    ASSERT_TRUE(overlay.restoreSession());
    EXPECT_TRUE(QFileInfo(overlayDir).isDir());
    EXPECT_FALSE(QFileInfo::exists(pathIn(overlayDir, QStringLiteral("zones"))));
}

TEST(ThemeOverlayTest, RestoreSessionKeepsNonEmptySessionCreatedUserDir)
{
    QTemporaryDir tempDir;
    ASSERT_TRUE(tempDir.isValid());
    const QString overlayDir = pathIn(tempDir.path(), QStringLiteral("themes/Fabric"));
    const QString sourceDir = pathIn(tempDir.path(), QStringLiteral("bundled/Fabric"));
    const QString sourcePath = pathIn(sourceDir, QStringLiteral("zones/handzone.png"));
    const QString notesPath = pathIn(overlayDir, QStringLiteral("notes.txt"));
    writeBytes(sourcePath, QByteArrayLiteral("new-hand"));

    ThemeOverlay overlay(overlayDir, {sourceDir});
    ASSERT_TRUE(overlay.beginSession());
    ASSERT_TRUE(QDir().mkpath(overlayDir));
    writeBytes(notesPath, QByteArrayLiteral("keep"));
    ASSERT_TRUE(overlay.portSlot(QStringLiteral("zones/handzone"), {sourcePath}, false));

    ASSERT_TRUE(overlay.restoreSession());
    EXPECT_EQ(readBytes(notesPath), QByteArrayLiteral("keep"));
    EXPECT_FALSE(QFileInfo::exists(pathIn(overlayDir, QStringLiteral("zones/handzone.png"))));
    EXPECT_FALSE(QFileInfo::exists(pathIn(overlayDir, QStringLiteral("zones"))));
}
