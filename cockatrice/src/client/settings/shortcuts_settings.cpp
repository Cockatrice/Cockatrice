#include "shortcuts_settings.h"

#include <QDebug>
#include <QFile>
#include <QMap>
#include <QMessageBox>
#include <QMessageLogger>
#include <QSettings>
#include <QSharedPointer>
#include <QStringList>
#include <QVariant>

namespace
{
const QString profileGroup = QStringLiteral("Profile");
const QString profileKey = QStringLiteral("Game");

/**
 * @brief Previous game defaults, kept so existing installs can restore them.
 *
 * Only actions whose shipped default changed in the game shortcut rework are
 * listed. Everything else shares its default with the modern profile. The user's
 * own [Custom] entries are never rewritten, so switching profiles preserves them.
 */
const QHash<QString, QString> &classicGameShortCutStrings()
{
    static const QHash<QString, QString> sequences = {
        {QStringLiteral("Player/aCCMagenta"), QStringLiteral("")},
        {QStringLiteral("Player/aRCMagenta"), QStringLiteral("")},
        {QStringLiteral("Player/aCCPurple"), QStringLiteral("")},
        {QStringLiteral("Player/aRCPurple"), QStringLiteral("")},
        {QStringLiteral("Player/aCCCyan"), QStringLiteral("")},
        {QStringLiteral("Player/aRCCyan"), QStringLiteral("")},
        {QStringLiteral("Player/aCCGreen"), QStringLiteral("Ctrl+>")},
        {QStringLiteral("Player/aRCGreen"), QStringLiteral("Ctrl+<")},
        {QStringLiteral("Player/aSCGreen"), QStringLiteral("Ctrl+?")},
        {QStringLiteral("Player/aCCYellow"), QStringLiteral("Ctrl+.")},
        {QStringLiteral("Player/aRCYellow"), QStringLiteral("Ctrl+,")},
        {QStringLiteral("Player/aSCYellow"), QStringLiteral("Ctrl+/")},
        {QStringLiteral("Player/aCCRed"), QStringLiteral("Alt+.")},
        {QStringLiteral("Player/aRCRed"), QStringLiteral("Alt+,")},
        {QStringLiteral("Player/aSCRed"), QStringLiteral("Alt+/")},
        {QStringLiteral("Player/aIncCounter_w"), QStringLiteral("")},
        {QStringLiteral("Player/aDecCounter_w"), QStringLiteral("")},
        {QStringLiteral("Player/aIncCounter_u"), QStringLiteral("")},
        {QStringLiteral("Player/aDecCounter_u"), QStringLiteral("")},
        {QStringLiteral("Player/aIncCounter_b"), QStringLiteral("")},
        {QStringLiteral("Player/aDecCounter_b"), QStringLiteral("")},
        {QStringLiteral("Player/aIncCounter_r"), QStringLiteral("")},
        {QStringLiteral("Player/aDecCounter_r"), QStringLiteral("")},
        {QStringLiteral("Player/aIncCounter_g"), QStringLiteral("")},
        {QStringLiteral("Player/aDecCounter_g"), QStringLiteral("")},
        {QStringLiteral("Player/aIncCounter_x"), QStringLiteral("")},
        {QStringLiteral("Player/aDecCounter_x"), QStringLiteral("")},
        {QStringLiteral("Player/aIncCounter_storm"), QStringLiteral("Ctrl+]")},
        {QStringLiteral("Player/aDecCounter_storm"), QStringLiteral("Ctrl+[")},
        {QStringLiteral("Player/aSetCounter_storm"), QStringLiteral("Ctrl+\\")},
        {QStringLiteral("Player/aIncrementAllCardCounters"), QStringLiteral("Ctrl+Shift+A")},
        {QStringLiteral("Player/aIncPT"), QStringLiteral("Ctrl+Alt++;Ctrl+Alt+=")},
        {QStringLiteral("Player/aDecPT"), QStringLiteral("Ctrl+Alt+-")},
        {QStringLiteral("Player/aResetPT"), QStringLiteral("Ctrl+Alt+0")},
        {QStringLiteral("Player/aNextPhase"), QStringLiteral("Ctrl+Space;Tab")},
        {QStringLiteral("Player/aNextPhaseAction"), QStringLiteral("Shift+Tab")},
        {QStringLiteral("Player/aNextTurn"), QStringLiteral("Ctrl+Return;Ctrl+Enter")},
        {QStringLiteral("Player/aHide"), QStringLiteral("Alt+H")},
        {QStringLiteral("Player/aTap"), QStringLiteral("")},
        {QStringLiteral("Player/aUntapAll"), QStringLiteral("Ctrl+U")},
        {QStringLiteral("Player/aDoesntUntap"), QStringLiteral("Alt+U")},
        {QStringLiteral("Player/aFlip"), QStringLiteral("Alt+F")},
        {QStringLiteral("Player/aPeek"), QStringLiteral("Alt+L")},
        {QStringLiteral("Player/aPlay"), QStringLiteral("")},
        {QStringLiteral("Player/aPlayFacedown"), QStringLiteral("")},
        {QStringLiteral("Player/aAttach"), QStringLiteral("Ctrl+Alt+A")},
        {QStringLiteral("Player/aUnattach"), QStringLiteral("Ctrl+Alt+U")},
        {QStringLiteral("Player/aClone"), QStringLiteral("Ctrl+J")},
        {QStringLiteral("Player/aCreateRelatedTokens"), QStringLiteral("Ctrl+Shift+T")},
        {QStringLiteral("Player/aCreateAnotherToken"), QStringLiteral("Ctrl+G")},
        {QStringLiteral("Player/aSetAnnotation"), QStringLiteral("Alt+N")},
        {QStringLiteral("Player/aSelectRow"), QStringLiteral("Ctrl+Shift+X")},
        {QStringLiteral("Player/aSelectColumn"), QStringLiteral("Ctrl+Shift+C")},
        {QStringLiteral("Player/aRevealToAll"), QStringLiteral("")},
        {QStringLiteral("Player/aShowHoverPanel"), QStringLiteral("")},
        {QStringLiteral("Player/aMoveToBottomLibrary"), QStringLiteral("Ctrl+B")},
        {QStringLiteral("Player/aMoveToExile"), QStringLiteral("")},
        {QStringLiteral("Player/aMoveToGraveyard"), QStringLiteral("Ctrl+Del")},
        {QStringLiteral("Player/aMoveToHand"), QStringLiteral("")},
        {QStringLiteral("Player/aMoveToTopLibrary"), QStringLiteral("")},
        {QStringLiteral("Player/aMoveToTable"), QStringLiteral("")},
        {QStringLiteral("Player/aViewHand"), QStringLiteral("")},
        {QStringLiteral("Player/aViewRfg"), QStringLiteral("")},
        {QStringLiteral("Player/aViewSideboard"), QStringLiteral("Ctrl+F3")},
        {QStringLiteral("Player/aViewTopCards"), QStringLiteral("Ctrl+W")},
        {QStringLiteral("Player/aViewBottomCards"), QStringLiteral("Ctrl+Shift+W")},
        {QStringLiteral("Player/aMoveTopToPlay"), QStringLiteral("Ctrl+Y")},
        {QStringLiteral("Player/aMoveTopToPlayFaceDown"), QStringLiteral("Ctrl+Shift+E")},
        {QStringLiteral("Player/aMoveTopCardsToGraveyard"), QStringLiteral("Alt+M")},
        {QStringLiteral("Player/aDrawArrow"), QStringLiteral("Alt+A")},
        {QStringLiteral("Player/aRemoveLocalArrows"), QStringLiteral("Ctrl+R")},
        {QStringLiteral("Player/aShuffle"), QStringLiteral("Ctrl+S")},
        {QStringLiteral("Player/aMulligan"), QStringLiteral("Ctrl+M")},
        {QStringLiteral("Player/aMulliganSame"), QStringLiteral("Ctrl+Shift+M")},
        {QStringLiteral("Player/aMulliganMinusOne"), QStringLiteral("Ctrl+Shift+Alt+M")},
        {QStringLiteral("Player/aDrawCard"), QStringLiteral("Ctrl+D")},
        {QStringLiteral("Player/aDrawCards"), QStringLiteral("Ctrl+E")},
        {QStringLiteral("Player/aUndoDraw"), QStringLiteral("Ctrl+Shift+D")},
        {QStringLiteral("Player/aSortHandByType"), QStringLiteral("Ctrl+Shift+H")},
        {QStringLiteral("Player/aRevealHandToAll"), QStringLiteral("")},
    };
    return sequences;
}
} // namespace

ShortcutKey::ShortcutKey(const QString &_name, QList<QKeySequence> _sequence, ShortcutGroup::Groups _group)
    : QList<QKeySequence>(_sequence), name(_name), group(_group)
{
}

ShortcutsSettings::ShortcutsSettings(const QString &settingsPath, QObject *parent) : QObject(parent)
{
    settingsFilePath = settingsPath;
    settingsFilePath.append("shortcuts.ini");

    QSettings shortCutsFile(settingsFilePath, QSettings::IniFormat);
    shortCutsFile.beginGroup(profileGroup);
    const QString storedProfile = shortCutsFile.value(profileKey, QStringLiteral("modern")).toString();
    shortCutsFile.endGroup();
    gameShortcutProfile =
        storedProfile == QStringLiteral("classic") ? GameShortcutProfile::Classic : GameShortcutProfile::Modern;

    resetShortCutsToDefaults();
    if (QFile(settingsFilePath).exists()) {
        applyStoredCustomShortCuts(true);
    }
}

void ShortcutsSettings::resetShortCutsToDefaults()
{
    shortCuts = defaultShortCuts;
    if (gameShortcutProfile != GameShortcutProfile::Classic) {
        return;
    }

    const auto &classic = classicGameShortCutStrings();
    for (auto it = classic.cbegin(); it != classic.cend(); ++it) {
        auto shortcut = shortCuts.value(it.key());
        shortcut.setSequence(parseSequenceString(it.value()));
        shortCuts.insert(it.key(), shortcut);
    }
}

void ShortcutsSettings::applyStoredCustomShortCuts(bool showWarnings)
{
    if (!QFile(settingsFilePath).exists()) {
        return;
    }

    QSettings shortCutsFile(settingsFilePath, QSettings::IniFormat);
    shortCutsFile.beginGroup(custom);
    const QStringList customKeys = shortCutsFile.allKeys();

    QMap<QString, QString> invalidItems;
    for (const QString &customKey : customKeys) {
        const QString stringSequence = shortCutsFile.value(customKey).toString();

        // check whether shortcut name exists
        if (!shortCuts.contains(customKey)) {
            qCWarning(ShortcutsSettingsLog) << "Unknown shortcut name:" << customKey;
            continue;
        }

        // check whether shortcut is forbidden
        if (isKeyAllowed(customKey, stringSequence)) {
            auto shortcut = shortCuts.value(customKey);
            shortcut.setSequence(parseSequenceString(stringSequence));
            shortCuts.insert(customKey, shortcut);
        } else {
            invalidItems.insert(customKey, stringSequence);
        }
    }

    shortCutsFile.endGroup();

    if (showWarnings && !invalidItems.isEmpty()) {
        // warning message in case of invalid items
        QMessageBox msgBox;
        msgBox.setIcon(QMessageBox::Warning);
        msgBox.setText(tr("Your configuration file contained invalid shortcuts.\n"
                          "Please check your shortcut settings!"));
        QString detailedMessage = tr("The following shortcuts have been set to default:\n");
        for (QMap<QString, QString>::const_iterator item = invalidItems.constBegin(); item != invalidItems.constEnd();
             ++item) {
            detailedMessage += item.key() + " - \"" + item.value() + "\"\n";
        }
        msgBox.setDetailedText(detailedMessage);
        msgBox.exec();
    }
}

void ShortcutsSettings::setGameShortcutProfile(GameShortcutProfile profile)
{
    if (gameShortcutProfile == profile) {
        return;
    }

    gameShortcutProfile = profile;
    QSettings shortCutsFile(settingsFilePath, QSettings::IniFormat);
    shortCutsFile.beginGroup(profileGroup);
    shortCutsFile.setValue(profileKey, profile == GameShortcutProfile::Classic ? QStringLiteral("classic")
                                                                               : QStringLiteral("modern"));
    shortCutsFile.endGroup();
    shortCutsFile.sync();

    resetShortCutsToDefaults();
    applyStoredCustomShortCuts(false);
    emit shortCutChanged();
}

/**
 * @brief Migrates legacy shortcut key names to current naming scheme.
 *
 * PR 5079 changed Textbox/unfocusTextBox to Player/unfocusTextBox and
 * tab_game/aFocusChat to Player/aFocusChat. This migration allows players
 * to keep their already configured shortcuts.
 */
void ShortcutsSettings::migrateShortcuts()
{
    if (QFile(settingsFilePath).exists()) {
        QSettings shortCutsFile(settingsFilePath, QSettings::IniFormat);

        shortCutsFile.beginGroup(custom);

        if (shortCutsFile.contains("Textbox/unfocusTextBox")) {
            qCInfo(ShortcutsSettingsLog)
                << "[ShortcutsSettings] Textbox/unfocusTextBox shortcut found. Migrating to Player/unfocusTextBox.";
            QString unfocusTextBox = shortCutsFile.value("Textbox/unfocusTextBox", "").toString();
            this->setShortcuts("Player/unfocusTextBox", unfocusTextBox);
            shortCutsFile.remove("Textbox/unfocusTextBox");
        }

        if (shortCutsFile.contains("tab_game/aFocusChat")) {
            qCInfo(ShortcutsSettingsLog)
                << "[ShortcutsSettings] tab_game/aFocusChat shortcut found. Migrating to Player/aFocusChat.";
            QString aFocusChat = shortCutsFile.value("tab_game/aFocusChat", "").toString();
            this->setShortcuts("Player/aFocusChat", aFocusChat);
            shortCutsFile.remove("tab_game/aFocusChat");
        }

        // PR #5564 changes "MainWindow/aDeckEditor" to "Tabs/aTabDeckEditor"
        if (shortCutsFile.contains("MainWindow/aDeckEditor")) {
            qCInfo(ShortcutsSettingsLog) << "MainWindow/aDeckEditor shortcut found. Migrating to Tabs/aTabDeckEditor.";
            QString keySequence = shortCutsFile.value("MainWindow/aDeckEditor", "").toString();
            this->setShortcuts("Tabs/aTabDeckEditor", keySequence);
            shortCutsFile.remove("MainWindow/aDeckEditor");
        }

        shortCutsFile.endGroup();
    }
}

ShortcutKey ShortcutsSettings::getDefaultShortcut(const QString &name) const
{
    if (gameShortcutProfile == GameShortcutProfile::Classic) {
        const auto &classic = classicGameShortCutStrings();
        const auto classicIt = classic.constFind(name);
        if (classicIt != classic.cend()) {
            ShortcutKey shortcut = defaultShortCuts.value(name, ShortcutKey());
            shortcut.setSequence(parseSequenceString(classicIt.value()));
            return shortcut;
        }
    }
    return defaultShortCuts.value(name, ShortcutKey());
}

ShortcutKey ShortcutsSettings::getShortcut(const QString &name) const
{
    if (shortCuts.contains(name)) {
        return shortCuts.value(name);
    }

    return getDefaultShortcut(name);
}

/**
 * Gets the first shortcut for the given action.
 *
 * NOTE: In most cases you should be using ShortcutsSettings::getShortcut instead,
 * as that will return all shortcuts if there are multiple shortcuts.
 * The only reason to use this method is if an object does not accept multiple shortcuts, such as with QButtons.
 */
QKeySequence ShortcutsSettings::getSingleShortcut(const QString &name) const
{
    return getShortcut(name).at(0);
}

QString ShortcutsSettings::getDefaultShortcutString(const QString &name) const
{
    return stringifySequence(getDefaultShortcut(name));
}

QString ShortcutsSettings::getShortcutString(const QString &name) const
{
    return stringifySequence(getShortcut(name));
}

QString ShortcutsSettings::getShortcutFriendlyName(const QString &shortcutName) const
{
    for (auto it = defaultShortCuts.cbegin(); it != defaultShortCuts.cend(); ++it) {
        if (shortcutName == it.key()) {
            return it.value().getName();
        }
    }

    return {};
}

QString ShortcutsSettings::stringifySequence(const QList<QKeySequence> &Sequence) const
{
    QStringList stringSequence;
    for (const auto &i : Sequence) {
        stringSequence.append(i.toString(QKeySequence::PortableText));
    }

    return stringSequence.join(sep);
}

QList<QKeySequence> ShortcutsSettings::parseSequenceString(const QString &stringSequence) const
{
    QList<QKeySequence> SequenceList;
    for (const QString &shortcut : stringSequence.split(sep)) {
        SequenceList.append(QKeySequence(shortcut, QKeySequence::PortableText));
    }

    return SequenceList;
}

void ShortcutsSettings::setShortcuts(const QString &name, const QList<QKeySequence> &Sequence)
{
    shortCuts[name].setSequence(Sequence);

    QSettings shortCutsFile(settingsFilePath, QSettings::IniFormat);
    shortCutsFile.beginGroup(custom);
    shortCutsFile.setValue(name, stringifySequence(Sequence));
    shortCutsFile.endGroup();
    emit shortCutChanged();
}

void ShortcutsSettings::setShortcuts(const QString &name, const QKeySequence &Sequence)
{
    setShortcuts(name, QList<QKeySequence>{Sequence});
}

void ShortcutsSettings::setShortcuts(const QString &name, const QString &sequences)
{
    setShortcuts(name, parseSequenceString(sequences));
}

void ShortcutsSettings::resetShortcut(const QString &name)
{
    if (name.isEmpty()) {
        return;
    }

    shortCuts.remove(name);
    QSettings shortCutsFile(settingsFilePath, QSettings::IniFormat);
    shortCutsFile.beginGroup(custom);
    shortCutsFile.remove(name);
    shortCutsFile.endGroup();
    emit shortCutChanged();
}

void ShortcutsSettings::resetAllShortcuts()
{
    resetShortCutsToDefaults();
    QSettings shortCutsFile(settingsFilePath, QSettings::IniFormat);
    shortCutsFile.beginGroup(custom);
    shortCutsFile.remove("");
    shortCutsFile.endGroup();
    emit shortCutChanged();
}

void ShortcutsSettings::clearAllShortcuts()
{
    QSettings shortCutsFile(settingsFilePath, QSettings::IniFormat);
    shortCutsFile.beginGroup(custom);
    for (auto it = shortCuts.begin(); it != shortCuts.end(); ++it) {
        it.value().setSequence(parseSequenceString(""));
        shortCutsFile.setValue(it.key(), "");
    }
    shortCutsFile.endGroup();
    emit shortCutChanged();
}

bool ShortcutsSettings::isKeyAllowed(const QString &name, const QString &sequences) const
{
    // if the shortcut is not to be used in deck-editor then it doesn't matter
    if (name.startsWith("Player") || name.startsWith("Replays")) {
        return true;
    }
    QString checkSequence = sequences.split(sep).last();
    QStringList forbiddenKeys{"Del",        "Backspace", "Down",  "Up",         "Left",       "Right",
                              "Return",     "Enter",     "Menu",  "Ctrl+Alt+-", "Ctrl+Alt+=", "Ctrl+Alt+[",
                              "Ctrl+Alt+]", "Tab",       "Space", "Shift+S",    "Shift+Left", "Shift+Right"};
    return !forbiddenKeys.contains(checkSequence);
}

/**
 *  Checks that the shortcut doesn't overlap with an existing shortcut
 *
 * @param name The name of the shortcut
 * @param sequences The shortcut key sequence
 * @return Whether the shortcut is valid.
 */
bool ShortcutsSettings::isValid(const QString &name, const QString &sequences) const
{
    return findOverlaps(name, sequences).isEmpty();
}

/** @brief Checks if the shortcut is a shortcut that is active in all windows. */
static bool isAlwaysActiveShortcut(const QString &shortcutName)
{
    return shortcutName.startsWith("MainWindow") || shortcutName.startsWith("Tabs");
}

QStringList ShortcutsSettings::findOverlaps(const QString &name, const QString &sequences) const
{
    QString checkSequence = sequences.split(sep).last();
    QString checkKey = name.left(name.indexOf("/"));

    QStringList overlaps;
    for (const auto &key : shortCuts.keys()) {
        if (key.startsWith(checkKey) || isAlwaysActiveShortcut(key) || isAlwaysActiveShortcut(checkKey)) {
            QString storedSequence = stringifySequence(shortCuts.value(key));
            if (storedSequence.split(sep).contains(checkSequence)) {
                overlaps.append(getShortcutFriendlyName(key));
            }
        }
    }

    return overlaps;
}