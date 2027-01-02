#include "feature_intro.h"

#include <QCoreApplication>

namespace
{
/**
 * @brief The hover zoom and tabbed card panel rework (PR #7700).
 *
 * Both triggers default to right-click. The entry belongs to the game surface
 * and lands in the 3.2.0 line.
 */
FeatureIntro hoverCardPanelIntro()
{
    FeatureIntro intro;
    intro.id = QLatin1String(FeatureIntroIds::HoverCardPanel);
    intro.revision = 1;
    intro.shape = FeatureIntroShape::Rework;
    intro.introducedIn = QStringLiteral("3.2.0");
    intro.surface = QStringLiteral("game");

    intro.title = QCoreApplication::translate("FeatureIntro", "Hover zoom and a tabbed card panel");
    intro.body = QCoreApplication::translate(
        "FeatureIntro",
        "Right-click a card in a game for a compact fly-out of its details and actions beside it, leaving the card "
        "as it is on the board. Right-click again to blow it up to the full panel. The triggers can be customized "
        "in Settings under User Interface, and the panel's corner can be dragged to resize it. Try them out and "
        "tell us on Discord which way feels most intuitive.");
    intro.acceptLabel = QCoreApplication::translate("FeatureIntro", "Got it");
    intro.declineLabel = QCoreApplication::translate("FeatureIntro", "Use classic");
    intro.declinedOutcome = QCoreApplication::translate("FeatureIntro", "Hover zoom and the card panel are off.");
    intro.badgeTooltip =
        QCoreApplication::translate("FeatureIntro", "New: hover a card in a game to zoom it and open the card panel.");
    intro.settingsPage = QStringLiteral("user-interface");
    // Translated in the context that owns the group title, so the search text and the
    // group title can never disagree in a language where they would differ.
    intro.settingsQuery = QCoreApplication::translate("UserInterfaceSettingsPage", "Hover panel settings");
    intro.settingsGroup = QStringLiteral("hover-panel");
    return intro;
}

/**
 * @brief The Visual Deck Storage deck box style (PR #7914, #8009).
 *
 * Box is the shipped default. The entry belongs to the visual deck storage
 * surface and lands in the 3.2.0 line.
 */
FeatureIntro deckBoxStyleIntro()
{
    FeatureIntro intro;
    intro.id = QLatin1String(FeatureIntroIds::DeckBoxStyle);
    intro.revision = 1;
    intro.shape = FeatureIntroShape::Rework;
    intro.introducedIn = QStringLiteral("3.2.0");
    intro.surface = QStringLiteral("deck-storage");

    intro.title = QCoreApplication::translate("FeatureIntro", "Deck boxes in Visual Deck Storage");
    intro.body = QCoreApplication::translate(
        "FeatureIntro", "Each deck entry is drawn as a deck box. The banner card is nested inside the box, "
                        "while the deck name, card count, and colour identity strip is on the lid of the box. "
                        "You can switch Deck preview style back to Banner in the Visual Deck Storage quick settings.");
    intro.acceptLabel = QCoreApplication::translate("FeatureIntro", "Got it");
    intro.declineLabel = QCoreApplication::translate("FeatureIntro", "Use banner");
    intro.declinedOutcome =
        QCoreApplication::translate("FeatureIntro", "Decks are drawn as banner cards, with the name over the art.");
    intro.badgeTooltip = QCoreApplication::translate(
        "FeatureIntro", "New: decks are drawn as boxes. Pick the style under Deck preview style.");
    intro.settingsPage = QStringLiteral("user-interface");
    // Translated in the context that owns the group title, so the search text and the
    // group title can never disagree in a language where they would differ.
    intro.settingsQuery = QCoreApplication::translate("UserInterfaceSettingsPage", "Deck preview style");
    intro.settingsGroup = QStringLiteral("deck-editor");
    return intro;
}

/**
 * @brief The anonymous feedback entry in the Help menu (PR #8038).
 *
 * An announcement with no screen of its own: the Help menu action is reachable
 * from every surface, and lands in the 3.2.0 line.
 */
FeatureIntro sendFeedbackIntro()
{
    FeatureIntro intro;
    intro.id = QLatin1String(FeatureIntroIds::SendFeedback);
    intro.revision = 1;
    intro.shape = FeatureIntroShape::Announcement;
    intro.introducedIn = QStringLiteral("3.2.0");

    intro.title = QCoreApplication::translate("FeatureIntro", "Send feedback from the Help menu");
    intro.body =
        QCoreApplication::translate("FeatureIntro", "You can send anonymous feedback through the Help menu now.");
    intro.acceptLabel = QCoreApplication::translate("FeatureIntro", "Got it");
    return intro;
}

/**
 * @brief The modifier-light default game shortcut map.
 *
 * The modern map ships as the default. The entry belongs to the game surface and
 * lands in the 3.2.0 line. Declining switches the game shortcuts to the previous
 * defaults without touching the user's custom shortcuts.
 */
FeatureIntro gameShortcutsIntro()
{
    FeatureIntro intro;
    intro.id = QLatin1String(FeatureIntroIds::GameShortcuts);
    intro.revision = 1;
    intro.shape = FeatureIntroShape::Rework;
    intro.introducedIn = QStringLiteral("3.2.0");
    intro.surface = QStringLiteral("game");

    intro.title = QCoreApplication::translate("FeatureIntro", "Simpler default game shortcuts");
    intro.body = QCoreApplication::translate(
        "FeatureIntro",
        "The game's default shortcuts now use fewer modifiers: single keys for the core board actions, Shift for "
        "their variants, Ctrl for meta actions, and Alt for card counters. Your own custom shortcuts are kept. Open "
        "the shortcut settings to compare the profiles, or keep the previous defaults.");
    intro.acceptLabel = QCoreApplication::translate("FeatureIntro", "Got it");
    intro.declineLabel = QCoreApplication::translate("FeatureIntro", "Use classic shortcuts");
    intro.declinedOutcome =
        QCoreApplication::translate("FeatureIntro", "The previous game shortcut defaults are active. Your custom "
                                                    "shortcuts were kept.");
    intro.badgeTooltip = QCoreApplication::translate("FeatureIntro", "New: lighter default shortcuts for the game.");
    intro.settingsPage = QStringLiteral("shortcuts");
    // Translated in the context that owns the label, so the query and the page label agree.
    intro.settingsQuery = QCoreApplication::translate("ShortcutSettingsPage", "Game shortcut profile:");
    intro.settingsGroup = QStringLiteral("shortcut-editor");
    return intro;
}
} // namespace

const QList<FeatureIntro> &FeatureIntro::catalog()
{
    static const QList<FeatureIntro> entries = {hoverCardPanelIntro(), deckBoxStyleIntro(), sendFeedbackIntro(),
                                                gameShortcutsIntro()};
    return entries;
}

const FeatureIntro *FeatureIntro::find(const QString &id)
{
    for (const FeatureIntro &intro : catalog()) {
        if (intro.id == id) {
            return &intro;
        }
    }
    return nullptr;
}
