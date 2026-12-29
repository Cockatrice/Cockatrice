#ifndef COCKATRICE_INTERFACE_CARDS_DISPLAY_SETTINGS_PROVIDER_H
#define COCKATRICE_INTERFACE_CARDS_DISPLAY_SETTINGS_PROVIDER_H

#include <QSize>
#include <QString>

class ICardsDisplaySettingsProvider
{
public:
    virtual ~ICardsDisplaySettingsProvider() = default;

    [[nodiscard]] virtual bool getDisplayCardNames() const = 0;
    [[nodiscard]] virtual bool getRoundCardCorners() const = 0;
    [[nodiscard]] virtual bool getOverrideAllCardArtWithPersonalPreference() const = 0;
    [[nodiscard]] virtual bool getBumpSetsWithCardsInDeckToTop() const = 0;
    [[nodiscard]] virtual int getPrintingSelectorSortOrder() const = 0;
    [[nodiscard]] virtual int getPrintingSelectorCardSize() const = 0;
    [[nodiscard]] virtual bool getPrintingSelectorNavigationButtonsVisible() const = 0;
    [[nodiscard]] virtual bool getTapAnimation() const = 0;
    [[nodiscard]] virtual bool getArrowDrawAnimation() const = 0;
    [[nodiscard]] virtual bool getAutoRotateSidewaysLayoutCards() const = 0;
    [[nodiscard]] virtual bool getScaleCards() const = 0;
    /// What advances the hover panel/card zoom to its first stage (a HoverPanelTrigger value).
    [[nodiscard]] virtual int getHoverFirstTrigger() const = 0;
    /// What opens the full panel (a HoverPanelTrigger value).
    [[nodiscard]] virtual int getHoverSecondTrigger() const = 0;
    /// When true, the first trigger opens the compact fly-out; when false it only zooms the card.
    [[nodiscard]] virtual bool getHoverFirstOpensFlyout() const = 0;
    /// Remembered size of the compact fly-out beside the card, in pixels.
    [[nodiscard]] virtual QSize getHoverPanelFlyoutSize() const = 0;
    /// Remembered size of the expanded panel: picture width and panel background height, in pixels.
    [[nodiscard]] virtual QSize getHoverZoomPanelSize() const = 0;
    /// Background opacity of the hover panel, in percent. Content stays fully opaque.
    [[nodiscard]] virtual int getHoverPanelOpacity() const = 0;
    [[nodiscard]] virtual int getHoverPanelButtonOpacityBoost() const = 0;
    [[nodiscard]] virtual int getHoverZoomDelayMs() const = 0;
    [[nodiscard]] virtual int getHoverPanelDelayMs() const = 0;
    [[nodiscard]] virtual int getStackCardOverlapPercent() const = 0;
    [[nodiscard]] virtual int getCardInfoViewMode() const = 0;
    [[nodiscard]] virtual int getVisualDeckStorageCardSize() const = 0;
    [[nodiscard]] virtual int getVisualDatabaseDisplayCardSize() const = 0;
    [[nodiscard]] virtual int getVisualDeckEditorCardSize() const = 0;
    [[nodiscard]] virtual bool getVisualDeckEditorShowCardCounts() const = 0;
    [[nodiscard]] virtual int getEDHRecCardSize() const = 0;
    [[nodiscard]] virtual int getArchidektPreviewSize() const = 0;
    [[nodiscard]] virtual int getSampleHandSize() const = 0;
    [[nodiscard]] virtual QString getCardLang() const = 0;
    [[nodiscard]] virtual int getCardSearchLanguage() const = 0;
};

#endif // COCKATRICE_INTERFACE_CARDS_DISPLAY_SETTINGS_PROVIDER_H
