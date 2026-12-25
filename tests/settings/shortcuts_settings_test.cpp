#include "client/settings/shortcuts_settings.h"
#include "game_graphics/player/action/card_action_catalog.h"
#include "game_graphics/player/action/card_action_ref.h"

#include <QCoreApplication>
#include <QKeySequence>
#include <QList>
#include <QPair>
#include <QString>
#include <QTemporaryDir>
#include <gtest/gtest.h>

namespace
{
/**
 * QSettings and the shortcuts table need a QCoreApplication for translations and
 * path handling. The test binary keeps one alive for the whole process.
 */
QCoreApplication &testApplication()
{
    static int argc = 1;
    static char name[] = "shortcuts_settings_test";
    static char *argv[] = {name, nullptr};
    static QCoreApplication application(argc, argv);
    return application;
}

class ShortcutsSettingsTest : public ::testing::Test
{
protected:
    QTemporaryDir tempDir;
    QString settingsPath;

    void SetUp() override
    {
        testApplication();
        ASSERT_TRUE(tempDir.isValid());
        settingsPath = tempDir.path() + QLatin1Char('/');
    }
};
} // namespace

TEST_F(ShortcutsSettingsTest, HoverPanelPageShortcutsHaveDefaultsAndGroup)
{
    ShortcutsSettings settings(settingsPath);
    const QList<QString> names = {QStringLiteral("Player/aHoverPanelInfo"), QStringLiteral("Player/aHoverPanelMain"),
                                  QStringLiteral("Player/aHoverPanelMove"),
                                  QStringLiteral("Player/aHoverPanelCounters"),
                                  QStringLiteral("Player/aHoverPanelTokens")};
    const QList<QString> defaultSequences = {QStringLiteral("1"), QStringLiteral("2"), QStringLiteral("3"),
                                             QStringLiteral("4"), QStringLiteral("5")};
    const QList<QString> knownKeys = settings.getAllShortcutKeys();
    const QString hoverPanelGroup = ShortcutGroup::getGroupName(ShortcutGroup::Hover_Panel);

    for (int i = 0; i < names.size(); ++i) {
        const QString &name = names.at(i);
        ASSERT_TRUE(knownKeys.contains(name)) << name.toStdString();
        EXPECT_FALSE(settings.getDefaultShortcut(name).getName().isEmpty()) << name.toStdString();
        EXPECT_EQ(settings.getDefaultShortcutString(name), defaultSequences.at(i)) << name.toStdString();
        EXPECT_EQ(settings.getSingleShortcut(name).toString(QKeySequence::PortableText), defaultSequences.at(i))
            << name.toStdString();
        EXPECT_EQ(settings.getDefaultShortcut(name).getGroupName(), hoverPanelGroup) << name.toStdString();
    }
}

TEST_F(ShortcutsSettingsTest, CatalogActionShortcutKeysResolveToKnownShortcuts)
{
    ShortcutsSettings settings(settingsPath);
    const QList<QString> knownKeys = settings.getAllShortcutKeys();

    int resolved = 0;
    for (CardActionId id : CardActions::allIds()) {
        QList<CardActionRef> refs;
        if (id == CardActionId::AddCounter || id == CardActionId::RemoveCounter || id == CardActionId::SetCounter) {
            for (int variant = 0; variant < CARD_ACTION_COUNTER_COUNT; ++variant) {
                refs.append({.id = id, .variant = variant});
            }
        } else {
            refs.append({.id = id});
        }
        for (const CardActionRef &ref : refs) {
            const QString key = ref.shortcutKey();
            if (key.isEmpty()) {
                continue;
            }
            ++resolved;
            EXPECT_TRUE(knownKeys.contains(key)) << key.toStdString();
        }
    }
    // Guard against a vacuous pass if the catalog loses its shortcut metadata.
    EXPECT_GT(resolved, 0);
}
