#ifndef CARDS_DISPLAY_SETTINGS_H
#define CARDS_DISPLAY_SETTINGS_H

#include "settings_manager.h"

#include <QSize>
#include <QString>
#include <libcockatrice/interfaces/interface_cards_display_settings_provider.h>
#include <qtmetamacros.h>

class QObject;

class CardsDisplaySettings : public SettingsManager, public ICardsDisplaySettingsProvider
{
    Q_OBJECT
    friend class SettingsCache;

public:
    /// What can summon the hover zoom or panel. Stored as int; values are the
    /// serialization contract, so never reorder or renumber.
    enum HoverPanelTrigger
    {
        HoverPanelTriggerHover = 0,
        HoverPanelTriggerRightClick = 1,
        HoverPanelTriggerWheel = 2,
        HoverPanelTriggerShortcut = 3,
        /// Never fires when selected; lets the user turn the hover zoom and panel off.
        HoverPanelTriggerOff = 4
    };

    /// Bounds of the compact fly-out panel width beside the card, in pixels.
    static constexpr int HoverPanelFlyoutWidthMin = 340;
    static constexpr int HoverPanelFlyoutWidthMax = 560;
    /// Bounds of the compact fly-out panel height beside the card, in pixels.
    static constexpr int HoverPanelFlyoutHeightMin = 300;
    static constexpr int HoverPanelFlyoutHeightMax = 900;
    /// Bounds of the width the panel and card blow up to, in pixels.
    static constexpr int HoverZoomCardWidthMin = 160;
    static constexpr int HoverZoomCardWidthMax = 420;
    /// Bounds of the full panel background height, in pixels.
    static constexpr int HoverZoomPanelHeightMin = 300;
    static constexpr int HoverZoomPanelHeightMax = 900;
    /// Bounds of the hover panel background opacity, in percent.
    static constexpr int HoverPanelOpacityMin = 20;
    static constexpr int HoverPanelOpacityMax = 100;
    /// Bounds of the extra opacity added to the panel for the buttons, in percentage points.
    /// The effective maximum also shrinks with the panel opacity so the sum cannot exceed 100.
    static constexpr int HoverPanelButtonOpacityBoostMin = 0;
    static constexpr int HoverPanelButtonOpacityBoostMax = 80;

    [[nodiscard]] bool getDisplayCardNames() const override;
    [[nodiscard]] bool getRoundCardCorners() const override;
    [[nodiscard]] bool getOverrideAllCardArtWithPersonalPreference() const override;
    [[nodiscard]] bool getBumpSetsWithCardsInDeckToTop() const override;
    [[nodiscard]] int getPrintingSelectorSortOrder() const override;
    [[nodiscard]] int getPrintingSelectorCardSize() const override;
    [[nodiscard]] bool getPrintingSelectorNavigationButtonsVisible() const override;
    [[nodiscard]] bool getTapAnimation() const override;
    [[nodiscard]] bool getArrowDrawAnimation() const override;
    [[nodiscard]] bool getAutoRotateSidewaysLayoutCards() const override;
    [[nodiscard]] bool getScaleCards() const override;
    /// What advances the hover panel/card zoom to its first stage (a HoverPanelTrigger value).
    [[nodiscard]] int getHoverFirstTrigger() const override;
    /// What opens the full panel (a HoverPanelTrigger value).
    [[nodiscard]] int getHoverSecondTrigger() const override;
    /// When true, the first trigger opens the compact fly-out; when false it only zooms the card.
    [[nodiscard]] bool getHoverFirstOpensFlyout() const override;
    /// Remembered size of the compact fly-out beside the card, in pixels.
    [[nodiscard]] QSize getHoverPanelFlyoutSize() const override;
    /// Remembered size of the expanded panel: picture width and panel background height, in pixels.
    [[nodiscard]] QSize getHoverZoomPanelSize() const override;
    /// Background opacity of the hover panel, in percent. Content stays fully opaque.
    [[nodiscard]] int getHoverPanelOpacity() const override;
    /// Extra opacity added to the panel opacity for the hover panel buttons, in percentage points.
    [[nodiscard]] int getHoverPanelButtonOpacityBoost() const override;
    /// Hover dwell before the zoom kicks in (ms). Only used with the hover trigger.
    [[nodiscard]] int getHoverZoomDelayMs() const override;
    /// Wait after the zoom before the tab panel shows (ms). Hover trigger, one-step only.
    [[nodiscard]] int getHoverPanelDelayMs() const override;
    [[nodiscard]] int getStackCardOverlapPercent() const override;
    [[nodiscard]] int getCardInfoViewMode() const override;
    [[nodiscard]] int getVisualDeckStorageCardSize() const override;
    [[nodiscard]] int getVisualDatabaseDisplayCardSize() const override;
    [[nodiscard]] int getVisualDeckEditorCardSize() const override;
    [[nodiscard]] bool getVisualDeckEditorShowCardCounts() const override;
    [[nodiscard]] int getEDHRecCardSize() const override;
    [[nodiscard]] int getArchidektPreviewSize() const override;
    [[nodiscard]] int getSampleHandSize() const override;
    [[nodiscard]] QString getCardLang() const override;
    [[nodiscard]] int getCardSearchLanguage() const override;

    void setDisplayCardNames(bool _displayCardNames);
    void setRoundCardCorners(bool _roundCardCorners);
    void setOverrideAllCardArtWithPersonalPreference(bool _overrideAllCardArt);
    void setBumpSetsWithCardsInDeckToTop(bool _bumpSetsWithCardsInDeckToTop);
    void setPrintingSelectorSortOrder(int _printingSelectorSortOrder);
    void setPrintingSelectorCardSize(int _printingSelectorCardSize);
    void setPrintingSelectorNavigationButtonsVisible(bool _navigationButtonsVisible);
    void setTapAnimation(bool _tapAnimation);
    void setArrowDrawAnimation(bool _arrowDrawAnimation);
    void setAutoRotateSidewaysLayoutCards(bool _autoRotateSidewaysLayoutCards);
    void setCardScaling(bool _scaleCards);
    void setHoverFirstTrigger(int _trigger);
    void setHoverSecondTrigger(int _trigger);
    void setHoverFirstOpensFlyout(bool _flyout);
    void setHoverPanelFlyoutSize(const QSize &_size);
    void setHoverZoomPanelSize(const QSize &_size);
    void setHoverPanelOpacity(int _opacity);
    void setHoverPanelButtonOpacityBoost(int _boost);
    void setHoverZoomDelayMs(int _ms);
    void setHoverPanelDelayMs(int _ms);
    void setStackCardOverlapPercent(int _verticalCardOverlapPercent);
    void setCardInfoViewMode(int _viewMode);
    void setVisualDeckStorageCardSize(int _cardSize);
    void setVisualDatabaseDisplayCardSize(int _cardSize);
    void setVisualDeckEditorCardSize(int _cardSize);
    void setVisualDeckEditorShowCardCounts(bool _showCardCounts);
    void setEDHRecCardSize(int _edhrecCardSize);
    void setArchidektPreviewCardSize(int _archidektPreviewCardSize);
    void setSampleHandSize(int _sampleHandSize);
    void setCardLang(const QString &_cardLang);
    void setCardSearchLanguage(int _cardSearchLanguage);

signals:
    void displayCardNamesChanged();
    void roundCardCornersChanged(bool roundCardCorners);
    void overrideAllCardArtWithPersonalPreferenceChanged(bool _overrideAllCardArtWithPersonalPreference);
    void bumpSetsWithCardsInDeckToTopChanged();
    void printingSelectorSortOrderChanged();
    void printingSelectorCardSizeChanged();
    void printingSelectorNavigationButtonsVisibleChanged();
    void visualDeckStorageCardSizeChanged();
    void visualDatabaseDisplayCardSizeChanged();
    void visualDeckEditorCardSizeChanged();
    void visualDeckEditorShowCardCountsChanged(bool showCardCounts);
    void edhRecCardSizeChanged();
    void archidektPreviewSizeChanged();
    void sampleHandSizeChanged(int amount);
    void cardLangChanged(const QString &lang);
    void cardSearchLanguageChanged(int cardSearchLanguage);
    void hoverFirstTriggerChanged(int trigger);
    void hoverSecondTriggerChanged(int trigger);
    void hoverFirstOpensFlyoutChanged(bool flyout);
    void hoverPanelFlyoutSizeChanged(const QSize &size);
    void hoverZoomPanelSizeChanged(const QSize &size);
    void hoverPanelOpacityChanged(int opacity);
    void hoverPanelButtonOpacityBoostChanged(int boost);
    void hoverZoomDelayMsChanged(int ms);
    void hoverPanelDelayMsChanged(int ms);

public:
    explicit CardsDisplaySettings(const QString &settingPath, QObject *parent = nullptr);

private:
    CardsDisplaySettings(const CardsDisplaySettings & /*other*/);
};

#endif // CARDS_DISPLAY_SETTINGS_H
