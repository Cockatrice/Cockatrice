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

TEST_F(ShortcutsSettingsTest, ModernGameShortcutDefaultsMatchTheMap)
{
    ShortcutsSettings settings(settingsPath);
    const QList<QPair<QString, QString>> expected = {
        // Card counters
        {QStringLiteral("Player/aCCMagenta"), QStringLiteral("Alt+F")},
        {QStringLiteral("Player/aRCMagenta"), QStringLiteral("Alt+Shift+F")},
        {QStringLiteral("Player/aCCPurple"), QStringLiteral("Alt+E")},
        {QStringLiteral("Player/aRCPurple"), QStringLiteral("Alt+Shift+E")},
        {QStringLiteral("Player/aCCCyan"), QStringLiteral("Alt+D")},
        {QStringLiteral("Player/aRCCyan"), QStringLiteral("Alt+Shift+D")},
        {QStringLiteral("Player/aCCGreen"), QStringLiteral("Alt+C")},
        {QStringLiteral("Player/aRCGreen"), QStringLiteral("Alt+Shift+C")},
        {QStringLiteral("Player/aSCGreen"), QStringLiteral("")},
        {QStringLiteral("Player/aCCYellow"), QStringLiteral("Alt+B")},
        {QStringLiteral("Player/aRCYellow"), QStringLiteral("Alt+Shift+B")},
        {QStringLiteral("Player/aSCYellow"), QStringLiteral("")},
        {QStringLiteral("Player/aCCRed"), QStringLiteral("Alt+A")},
        {QStringLiteral("Player/aRCRed"), QStringLiteral("Alt+Shift+A")},
        {QStringLiteral("Player/aSCRed"), QStringLiteral("")},
        // Player counters
        {QStringLiteral("Player/aIncCounter_w"), QStringLiteral("Ctrl+W")},
        {QStringLiteral("Player/aDecCounter_w"), QStringLiteral("Ctrl+Shift+W")},
        {QStringLiteral("Player/aIncCounter_u"), QStringLiteral("Ctrl+U")},
        {QStringLiteral("Player/aDecCounter_u"), QStringLiteral("Ctrl+Shift+U")},
        {QStringLiteral("Player/aIncCounter_b"), QStringLiteral("Ctrl+B")},
        {QStringLiteral("Player/aDecCounter_b"), QStringLiteral("Ctrl+Shift+B")},
        {QStringLiteral("Player/aIncCounter_r"), QStringLiteral("Ctrl+R")},
        {QStringLiteral("Player/aDecCounter_r"), QStringLiteral("Ctrl+Shift+R")},
        {QStringLiteral("Player/aIncCounter_g"), QStringLiteral("Ctrl+G")},
        {QStringLiteral("Player/aDecCounter_g"), QStringLiteral("Ctrl+Shift+G")},
        {QStringLiteral("Player/aIncCounter_x"), QStringLiteral("Ctrl+C")},
        {QStringLiteral("Player/aDecCounter_x"), QStringLiteral("Ctrl+Shift+C")},
        {QStringLiteral("Player/aIncCounter_storm"), QStringLiteral("Ctrl+O")},
        {QStringLiteral("Player/aDecCounter_storm"), QStringLiteral("Ctrl+Shift+O")},
        {QStringLiteral("Player/aSetCounter_storm"), QStringLiteral("")},
        {QStringLiteral("Player/aIncrementAllCardCounters"), QStringLiteral("")},
        // Power/toughness
        {QStringLiteral("Player/aIncPT"), QStringLiteral("+;=")},
        {QStringLiteral("Player/aDecPT"), QStringLiteral("-")},
        {QStringLiteral("Player/aResetPT"), QStringLiteral("0")},
        // Game phases and turn structure
        {QStringLiteral("Player/aNextPhase"), QStringLiteral("Space;Tab")},
        {QStringLiteral("Player/aNextPhaseAction"), QStringLiteral("Shift+Space;Shift+Tab")},
        {QStringLiteral("Player/aNextTurn"), QStringLiteral("Ctrl+Space")},
        // Playing area
        {QStringLiteral("Player/aTap"), QStringLiteral("T")},
        {QStringLiteral("Player/aFlip"), QStringLiteral("F")},
        {QStringLiteral("Player/aPeek"), QStringLiteral("Shift+F")},
        {QStringLiteral("Player/aPlay"), QStringLiteral("P")},
        {QStringLiteral("Player/aPlayFacedown"), QStringLiteral("Shift+P")},
        {QStringLiteral("Player/aAttach"), QStringLiteral("A")},
        {QStringLiteral("Player/aUnattach"), QStringLiteral("Shift+A")},
        {QStringLiteral("Player/aClone"), QStringLiteral("C")},
        {QStringLiteral("Player/aCreateRelatedTokens"), QStringLiteral("Shift+C")},
        {QStringLiteral("Player/aCreateAnotherToken"), QStringLiteral("Shift+T")},
        {QStringLiteral("Player/aSetAnnotation"), QStringLiteral("N")},
        {QStringLiteral("Player/aSelectRow"), QStringLiteral("X")},
        {QStringLiteral("Player/aSelectColumn"), QStringLiteral("Shift+X")},
        {QStringLiteral("Player/aRevealToAll"), QStringLiteral("R")},
        {QStringLiteral("Player/aShowHoverPanel"), QStringLiteral("I")},
        {QStringLiteral("Player/aUntapAll"), QStringLiteral("U")},
        {QStringLiteral("Player/aDoesntUntap"), QStringLiteral("Shift+U")},
        {QStringLiteral("Player/aHide"), QStringLiteral("Shift+H")},
        {QStringLiteral("Player/aRevealHandToAll"), QStringLiteral("Shift+R")},
        // Move selected and view
        {QStringLiteral("Player/aMoveToHand"), QStringLiteral("H")},
        {QStringLiteral("Player/aMoveToGraveyard"), QStringLiteral("G")},
        {QStringLiteral("Player/aMoveToExile"), QStringLiteral("E")},
        {QStringLiteral("Player/aMoveToTopLibrary"), QStringLiteral("L")},
        {QStringLiteral("Player/aMoveToBottomLibrary"), QStringLiteral("Shift+L")},
        {QStringLiteral("Player/aMoveToTable"), QStringLiteral("B")},
        {QStringLiteral("Player/aViewHand"), QStringLiteral("F1")},
        {QStringLiteral("Player/aViewRfg"), QStringLiteral("Shift+F2")},
        {QStringLiteral("Player/aViewSideboard"), QStringLiteral("Shift+F3")},
        {QStringLiteral("Player/aViewTopCards"), QStringLiteral("W")},
        {QStringLiteral("Player/aViewBottomCards"), QStringLiteral("Shift+W")},
        // Move top and gameplay
        {QStringLiteral("Player/aMoveTopToPlay"), QStringLiteral("Y")},
        {QStringLiteral("Player/aMoveTopToPlayFaceDown"), QStringLiteral("Shift+Y")},
        {QStringLiteral("Player/aMoveTopCardsToGraveyard"), QStringLiteral("Alt+Shift+Y")},
        {QStringLiteral("Player/aDrawArrow"), QStringLiteral("O")},
        {QStringLiteral("Player/aRemoveLocalArrows"), QStringLiteral("Shift+O")},
        {QStringLiteral("Player/aShuffle"), QStringLiteral("S")},
        // Drawing and hand
        {QStringLiteral("Player/aMulligan"), QStringLiteral("M")},
        {QStringLiteral("Player/aMulliganSame"), QStringLiteral("Shift+M")},
        {QStringLiteral("Player/aMulliganMinusOne"), QStringLiteral("Ctrl+M")},
        {QStringLiteral("Player/aDrawCard"), QStringLiteral("D")},
        {QStringLiteral("Player/aDrawCards"), QStringLiteral("Ctrl+D")},
        {QStringLiteral("Player/aUndoDraw"), QStringLiteral("Shift+D")},
        {QStringLiteral("Player/aSortHandByType"), QStringLiteral("")},
        // Unchanged anchors
        {QStringLiteral("Player/aCreateToken"), QStringLiteral("Ctrl+T")},
        {QStringLiteral("Player/aReduceLifeByPower"), QStringLiteral("Ctrl+Shift+L")},
        {QStringLiteral("Player/aSet"), QStringLiteral("Ctrl+L")},
        {QStringLiteral("Player/aConcede"), QStringLiteral("F2")},
        {QStringLiteral("Player/aLeaveGame"), QStringLiteral("Ctrl+Q")},
        {QStringLiteral("Player/aRollDie"), QStringLiteral("Ctrl+I")},
        {QStringLiteral("Player/aFlipCoin"), QStringLiteral("Ctrl+Shift+I")},
    };

    for (const auto &[key, sequence] : expected) {
        EXPECT_EQ(settings.getDefaultShortcutString(key), sequence) << key.toStdString();
        EXPECT_EQ(settings.getShortcutString(key), sequence) << key.toStdString();
    }
}

TEST_F(ShortcutsSettingsTest, ClassicProfileRestoresPreviousDefaultsAndKeepsCustomShortcuts)
{
    ShortcutsSettings settings(settingsPath);
    EXPECT_EQ(settings.getGameShortcutProfile(), ShortcutsSettings::GameShortcutProfile::Modern);
    settings.setShortcuts(QStringLiteral("Player/aDrawCard"), QStringLiteral("Q"));
    settings.setShortcuts(QStringLiteral("Player/aMoveToHand"), QStringLiteral("Shift+Q"));

    settings.setGameShortcutProfile(ShortcutsSettings::GameShortcutProfile::Classic);
    EXPECT_EQ(settings.getGameShortcutProfile(), ShortcutsSettings::GameShortcutProfile::Classic);
    EXPECT_EQ(settings.getDefaultShortcutString(QStringLiteral("Player/aDrawCard")), QStringLiteral("Ctrl+D"));
    EXPECT_EQ(settings.getDefaultShortcutString(QStringLiteral("Player/aTap")), QStringLiteral(""));
    EXPECT_EQ(settings.getDefaultShortcutString(QStringLiteral("Player/aUndoDraw")), QStringLiteral("Ctrl+Shift+D"));
    EXPECT_EQ(settings.getDefaultShortcutString(QStringLiteral("Player/aIncCounter_w")), QStringLiteral(""));
    // Custom entries survive the profile switch.
    EXPECT_EQ(settings.getShortcutString(QStringLiteral("Player/aDrawCard")), QStringLiteral("Q"));
    EXPECT_EQ(settings.getShortcutString(QStringLiteral("Player/aMoveToHand")), QStringLiteral("Shift+Q"));

    ShortcutsSettings reloaded(settingsPath);
    EXPECT_EQ(reloaded.getGameShortcutProfile(), ShortcutsSettings::GameShortcutProfile::Classic);
    EXPECT_EQ(reloaded.getShortcutString(QStringLiteral("Player/aUndoDraw")), QStringLiteral("Ctrl+Shift+D"));
    EXPECT_EQ(reloaded.getShortcutString(QStringLiteral("Player/aDrawCard")), QStringLiteral("Q"));

    settings.setGameShortcutProfile(ShortcutsSettings::GameShortcutProfile::Modern);
    EXPECT_EQ(settings.getDefaultShortcutString(QStringLiteral("Player/aUndoDraw")), QStringLiteral("Shift+D"));
    EXPECT_EQ(settings.getShortcutString(QStringLiteral("Player/aUndoDraw")), QStringLiteral("Shift+D"));
    EXPECT_EQ(settings.getShortcutString(QStringLiteral("Player/aDrawCard")), QStringLiteral("Q"));
}

TEST_F(ShortcutsSettingsTest, ResetShortcutClearsTheCustomOverrideAndFollowsTheProfile)
{
    ShortcutsSettings settings(settingsPath);
    settings.setShortcuts(QStringLiteral("Player/aDrawCard"), QStringLiteral("Q"));

    settings.resetShortcut(QStringLiteral("Player/aDrawCard"));
    EXPECT_EQ(settings.getShortcutString(QStringLiteral("Player/aDrawCard")), QStringLiteral("D"));

    settings.setGameShortcutProfile(ShortcutsSettings::GameShortcutProfile::Classic);
    EXPECT_EQ(settings.getShortcutString(QStringLiteral("Player/aDrawCard")), QStringLiteral("Ctrl+D"));

    ShortcutsSettings reloaded(settingsPath);
    EXPECT_EQ(reloaded.getShortcutString(QStringLiteral("Player/aDrawCard")), QStringLiteral("Ctrl+D"));

    reloaded.setGameShortcutProfile(ShortcutsSettings::GameShortcutProfile::Modern);
    EXPECT_EQ(reloaded.getShortcutString(QStringLiteral("Player/aDrawCard")), QStringLiteral("D"));
}

TEST_F(ShortcutsSettingsTest, ResetAllShortcutsKeepsTheSelectedProfile)
{
    ShortcutsSettings settings(settingsPath);
    settings.setGameShortcutProfile(ShortcutsSettings::GameShortcutProfile::Classic);
    settings.setShortcuts(QStringLiteral("Player/aViewHand"), QStringLiteral("Shift+F1"));

    settings.resetAllShortcuts();

    EXPECT_EQ(settings.getGameShortcutProfile(), ShortcutsSettings::GameShortcutProfile::Classic);
    EXPECT_EQ(settings.getShortcutString(QStringLiteral("Player/aViewHand")), QStringLiteral(""));
    EXPECT_EQ(settings.getShortcutString(QStringLiteral("Player/aDrawCard")), QStringLiteral("Ctrl+D"));
}
