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
    // differs from the default means the user already chose.
    return cards.getHoverFirstTrigger() != CardsDisplaySettings::HoverPanelTriggerRightClick ||
           cards.getHoverSecondTrigger() != CardsDisplaySettings::HoverPanelTriggerRightClick ||
           !cards.getHoverFirstOpensFlyout();
}

bool classicHoverActive(const CardsDisplaySettings &cards)
{
    return cards.getHoverFirstTrigger() == CardsDisplaySettings::HoverPanelTriggerOff &&
           cards.getHoverSecondTrigger() == CardsDisplaySettings::HoverPanelTriggerOff;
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
        const int first = cards.getHoverFirstTrigger();
        const int second = cards.getHoverSecondTrigger();
        const bool flyout = cards.getHoverFirstOpensFlyout();
        if (first == CardsDisplaySettings::HoverPanelTriggerRightClick &&
            second == CardsDisplaySettings::HoverPanelTriggerRightClick && flyout) {
            return FeatureIntroAction();
        }

        cards.setHoverFirstTrigger(CardsDisplaySettings::HoverPanelTriggerRightClick);
        cards.setHoverSecondTrigger(CardsDisplaySettings::HoverPanelTriggerRightClick);
        cards.setHoverFirstOpensFlyout(true);
        return [&cards, first, second, flyout] {
            cards.setHoverFirstTrigger(first);
            cards.setHoverSecondTrigger(second);
            cards.setHoverFirstOpensFlyout(flyout);
        };
    };
    handlers.applyDecline = [&cards] {
        const int first = cards.getHoverFirstTrigger();
        const int second = cards.getHoverSecondTrigger();
        cards.setHoverFirstTrigger(CardsDisplaySettings::HoverPanelTriggerOff);
        cards.setHoverSecondTrigger(CardsDisplaySettings::HoverPanelTriggerOff);
        return [&cards, first, second] {
            cards.setHoverFirstTrigger(first);
            cards.setHoverSecondTrigger(second);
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
