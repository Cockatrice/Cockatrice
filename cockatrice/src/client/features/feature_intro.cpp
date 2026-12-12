#include "feature_intro.h"

#include <QCoreApplication>

namespace
{
/**
 * @brief The hover zoom and tabbed card panel rework (PR #7700).
 *
 * The panel is summoned by right-click and the hover zoom ships off; both
 * triggers can be changed independently. The entry belongs to the game surface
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

    intro.title = QCoreApplication::translate("FeatureIntro", "A tabbed card panel on right-click");
    intro.body = QCoreApplication::translate(
        "FeatureIntro",
        "Right-click a card in a game to open a tabbed panel with its details, text and actions. Hover zoom "
        "ships off; both triggers can be customized in Settings under User Interface, where a wide variety of "
        "options is available. Try them out and tell us on Discord which way feels most intuitive.");
    intro.acceptLabel = QCoreApplication::translate("FeatureIntro", "Got it");
    intro.declineLabel = QCoreApplication::translate("FeatureIntro", "Use classic");
    intro.declinedOutcome = QCoreApplication::translate("FeatureIntro", "Hover zoom and the card panel are off.");
    intro.badgeTooltip =
        QCoreApplication::translate("FeatureIntro", "New: right-click a card in a game to open the card panel.");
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

    intro.title = QCoreApplication::translate("FeatureIntro", "Deck boxes in the Visual Deck Storage");
    intro.body = QCoreApplication::translate(
        "FeatureIntro",
        "Each deck now sits in a painted box: the deck name and card count on the lid, the banner card in a "
        "window, and the colour identity as one band under the name. The grid keeps the same size, and the "
        "box takes keyboard focus like any card. Prefer the old look? Switch Deck preview style to Banner "
        "under Settings, User Interface.");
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
} // namespace

const QList<FeatureIntro> &FeatureIntro::catalog()
{
    static const QList<FeatureIntro> entries = {hoverCardPanelIntro(), deckBoxStyleIntro()};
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
