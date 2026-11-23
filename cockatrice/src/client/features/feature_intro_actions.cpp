#include "feature_intro_actions.h"

#include "feature_intro.h"

#include <libcockatrice/settings/cards_display_settings.h>

namespace
{
bool cardsConfigured(const CardsDisplaySettings &cards)
{
    // Compare the values, not whether the keys exist: a key can be written with the
    // shipped default (an older build, or a settings write that changed nothing), so
    // its presence does not prove the user picked anything. Only a value that
    // differs from the default means the user already chose.
    return cards.getHoverZoomTrigger() != CardsDisplaySettings::HoverPanelTriggerHover ||
           cards.getHoverPanelTrigger() != CardsDisplaySettings::HoverPanelTriggerHover;
}

bool classicHoverActive(const CardsDisplaySettings &cards)
{
    return cards.getHoverZoomTrigger() == CardsDisplaySettings::HoverPanelTriggerOff &&
           cards.getHoverPanelTrigger() == CardsDisplaySettings::HoverPanelTriggerOff;
}

FeatureIntroHandlers hoverCardPanelHandlers(CardsDisplaySettings &cards)
{
    FeatureIntroHandlers handlers;
    handlers.isConfigured = [&cards] { return cardsConfigured(cards); };
    handlers.isAlternativeActive = [&cards] { return classicHoverActive(cards); };
    // The rework is already the shipped default, so keeping it normally needs no
    // write. After a decline it does: the triggers are Off, and the index's undo is
    // exactly this call, so it has to put both back. A no-op write would record
    // "you are using it" over settings that say otherwise.
    handlers.applyAccept = [&cards]() -> FeatureIntroAction {
        const int zoom = cards.getHoverZoomTrigger();
        const int panel = cards.getHoverPanelTrigger();
        if (zoom == CardsDisplaySettings::HoverPanelTriggerHover &&
            panel == CardsDisplaySettings::HoverPanelTriggerHover) {
            return FeatureIntroAction();
        }

        cards.setHoverZoomTrigger(CardsDisplaySettings::HoverPanelTriggerHover);
        cards.setHoverPanelTrigger(CardsDisplaySettings::HoverPanelTriggerHover);
        return [&cards, zoom, panel] {
            cards.setHoverZoomTrigger(zoom);
            cards.setHoverPanelTrigger(panel);
        };
    };
    handlers.applyDecline = [&cards] {
        const int zoom = cards.getHoverZoomTrigger();
        const int panel = cards.getHoverPanelTrigger();
        cards.setHoverZoomTrigger(CardsDisplaySettings::HoverPanelTriggerOff);
        cards.setHoverPanelTrigger(CardsDisplaySettings::HoverPanelTriggerOff);
        return [&cards, zoom, panel] {
            cards.setHoverZoomTrigger(zoom);
            cards.setHoverPanelTrigger(panel);
        };
    };
    return handlers;
}
} // namespace

FeatureIntroHandlers FeatureIntroHandlers::forId(const QString &id, CardsDisplaySettings &cards)
{
    if (id == QLatin1String(FeatureIntroIds::HoverCardPanel)) {
        return hoverCardPanelHandlers(cards);
    }
    return {};
}
