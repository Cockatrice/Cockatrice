#include "feature_intro.h"

#include <QCoreApplication>

namespace
{
/**
 * @brief The hover zoom and tabbed card panel rework (PR #7700).
 *
 * Both triggers default to `Hover`. The entry belongs to the game surface and
 * lands in the 3.2.0 line.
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
        "Hover a card in a game to zoom it in place. Pause a moment longer and a tabbed panel opens with its "
        "details, text and actions. Both triggers can be customized in Settings under User Interface, where "
        "a wide variety of options is available. Try them out and tell us on Discord which way feels most "
        "intuitive.");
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
} // namespace

const QList<FeatureIntro> &FeatureIntro::catalog()
{
    static const QList<FeatureIntro> entries = {hoverCardPanelIntro()};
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
