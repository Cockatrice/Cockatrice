#include "feature_intro_actions.h"

#include "feature_intro.h"

#include <libcockatrice/settings/cards_display_settings.h>
#include <libcockatrice/settings/visual_deck_storage_settings.h>

namespace
{
bool cardsConfigured(const CardsDisplaySettings &cards)
{
    // Compare the values, not whether the keys exist: a key can be written with the
    // shipped default (an older build, or a settings write that changed nothing), so
    // its presence does not prove the user picked anything. Only a value that
    // differs from the shipped default means the user already chose.
    return cards.getHoverZoomTrigger() != static_cast<int>(CardsDisplaySettings::DEFAULT_HOVER_ZOOM_TRIGGER) ||
           cards.getHoverPanelTrigger() != static_cast<int>(CardsDisplaySettings::DEFAULT_HOVER_PANEL_TRIGGER);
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
    // exactly this call, so it has to put the shipped defaults back. A no-op write
    // would record "you are using it" over settings that say otherwise.
    handlers.applyAccept = [&cards]() -> FeatureIntroAction {
        const int zoom = cards.getHoverZoomTrigger();
        const int panel = cards.getHoverPanelTrigger();
        const int defaultZoom = static_cast<int>(CardsDisplaySettings::DEFAULT_HOVER_ZOOM_TRIGGER);
        const int defaultPanel = static_cast<int>(CardsDisplaySettings::DEFAULT_HOVER_PANEL_TRIGGER);
        if (zoom == defaultZoom && panel == defaultPanel) {
            return FeatureIntroAction();
        }

        cards.setHoverZoomTrigger(defaultZoom);
        cards.setHoverPanelTrigger(defaultPanel);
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

bool deckBoxConfigured(const VisualDeckStorageSettings &visualDeckStorage)
{
    // Compare the value, not whether the key exists: a stored default does not
    // prove the user picked the style. Only Banner differs from the shipped look.
    return visualDeckStorage.getVisualDeckStorageDeckPreviewStyle() != VisualDeckStorageSettings::DeckPreviewStyleBox;
}

bool bannerStyleActive(const VisualDeckStorageSettings &visualDeckStorage)
{
    return visualDeckStorage.getVisualDeckStorageDeckPreviewStyle() ==
           VisualDeckStorageSettings::DeckPreviewStyleBanner;
}

FeatureIntroHandlers deckBoxStyleHandlers(VisualDeckStorageSettings &visualDeckStorage)
{
    FeatureIntroHandlers handlers;
    handlers.isConfigured = [&visualDeckStorage] { return deckBoxConfigured(visualDeckStorage); };
    handlers.isAlternativeActive = [&visualDeckStorage] { return bannerStyleActive(visualDeckStorage); };
    // The box is the shipped default, so keeping it normally needs no write. After a
    // decline it does: the style is Banner, and the index's undo is exactly this
    // call, so it has to put the box back. A no-op write would record "you are
    // using it" over settings that say otherwise.
    handlers.applyAccept = [&visualDeckStorage]() -> FeatureIntroAction {
        const int style = visualDeckStorage.getVisualDeckStorageDeckPreviewStyle();
        if (style == VisualDeckStorageSettings::DeckPreviewStyleBox) {
            return FeatureIntroAction();
        }

        visualDeckStorage.setVisualDeckStorageDeckPreviewStyle(VisualDeckStorageSettings::DeckPreviewStyleBox);
        return [&visualDeckStorage, style] { visualDeckStorage.setVisualDeckStorageDeckPreviewStyle(style); };
    };
    handlers.applyDecline = [&visualDeckStorage] {
        const int style = visualDeckStorage.getVisualDeckStorageDeckPreviewStyle();
        visualDeckStorage.setVisualDeckStorageDeckPreviewStyle(VisualDeckStorageSettings::DeckPreviewStyleBanner);
        return [&visualDeckStorage, style] { visualDeckStorage.setVisualDeckStorageDeckPreviewStyle(style); };
    };
    return handlers;
}
} // namespace

FeatureIntroHandlers FeatureIntroHandlers::forId(const QString &id,
                                                 CardsDisplaySettings &cards,
                                                 VisualDeckStorageSettings &visualDeckStorage)
{
    if (id == QLatin1String(FeatureIntroIds::HoverCardPanel)) {
        return hoverCardPanelHandlers(cards);
    }
    if (id == QLatin1String(FeatureIntroIds::DeckBoxStyle)) {
        return deckBoxStyleHandlers(visualDeckStorage);
    }
    return {};
}
