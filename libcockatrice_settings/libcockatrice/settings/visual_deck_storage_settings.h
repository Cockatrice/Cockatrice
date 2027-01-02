#ifndef VISUAL_DECK_STORAGE_SETTINGS_H
#define VISUAL_DECK_STORAGE_SETTINGS_H

#include "settings_manager.h"

#include <QString>
#include <QStringList>
#include <libcockatrice/interfaces/interface_visual_deck_storage_settings_provider.h>
#include <qtmetamacros.h>

class QObject;

class VisualDeckStorageSettings : public SettingsManager, public IVisualDeckStorageSettingsProvider
{
    Q_OBJECT
    friend class SettingsCache;

public:
    /// How a deck is drawn in the visual deck storage. Stored as int; the values
    /// are the serialization contract, so never reorder or renumber.
    enum DeckPreviewStyle
    {
        /// A box with a lid carrying the deck name and mainboard count.
        DeckPreviewStyleBox = 0,
        /// The banner card with the deck name painted over the art.
        DeckPreviewStyleBanner = 1
    };

    [[nodiscard]] int getVisualDeckStorageSortingOrder() const override;
    [[nodiscard]] bool getVisualDeckStorageShowFolders() const override;
    [[nodiscard]] bool getVisualDeckStorageShowTagFilter() const override;
    [[nodiscard]] QStringList getVisualDeckStorageDefaultTagsList() const override;
    [[nodiscard]] bool getVisualDeckStorageSearchFolderNames() const override;
    [[nodiscard]] bool getVisualDeckStorageShowColorIdentity() const override;
    [[nodiscard]] bool getVisualDeckStorageShowBannerCardComboBox() const override;
    [[nodiscard]] bool getVisualDeckStorageShowTagsOnDeckPreviews() const override;
    [[nodiscard]] bool getVisualDeckStorageShowUploadTime() const;
    [[nodiscard]] bool getVisualDeckStorageTagFilterBarCollapsed() const override;
    /// Tag filter bar height in pixels; 0 means automatic height.
    [[nodiscard]] int getVisualDeckStorageTagFilterBarHeight() const override;
    [[nodiscard]] bool getVisualDeckStorageFolderTreeVisible() const override;
    /// Folder tree sidebar width in pixels.
    [[nodiscard]] int getVisualDeckStorageFolderTreeWidth() const override;
    [[nodiscard]] bool getVisualDeckStorageDrawUnusedColorIdentities() const override;
    [[nodiscard]] int getVisualDeckStorageUnusedColorIdentitiesOpacity() const override;
    [[nodiscard]] int getVisualDeckStorageTooltipType() const override;
    [[nodiscard]] bool getVisualDeckStoragePromptForConversion() const override;
    [[nodiscard]] bool getVisualDeckStorageAlwaysConvert() const override;
    [[nodiscard]] bool getVisualDeckStorageInGame() const override;
    [[nodiscard]] bool getVisualDeckStorageSelectionAnimation() const override;
    /// How each deck is drawn (a DeckPreviewStyle value).
    [[nodiscard]] int getVisualDeckStorageDeckPreviewStyle() const;
    [[nodiscard]] bool getVisualDatabaseDisplayFilterToMostRecentSetsEnabled() const override;
    [[nodiscard]] int getVisualDatabaseDisplayFilterToMostRecentSetsAmount() const override;

    void setVisualDeckStorageSortingOrder(int _sortingOrder);
    void setVisualDeckStorageShowFolders(bool value);
    void setVisualDeckStorageShowTagFilter(bool _showTags);
    void setVisualDeckStorageDefaultTagsList(QStringList _defaultTagsList);
    void setVisualDeckStorageSearchFolderNames(bool value);
    void setVisualDeckStorageShowColorIdentity(bool value);
    void setVisualDeckStorageShowBannerCardComboBox(bool _showBannerCardComboBox);
    void setVisualDeckStorageShowTagsOnDeckPreviews(bool _showTags);
    void setVisualDeckStorageShowUploadTime(bool value);
    void setVisualDeckStorageTagFilterBarCollapsed(bool collapsed);
    void setVisualDeckStorageTagFilterBarHeight(int height);
    void setVisualDeckStorageFolderTreeVisible(bool visible);
    void setVisualDeckStorageFolderTreeWidth(int width);
    void setVisualDeckStorageDrawUnusedColorIdentities(bool _draw);
    void setVisualDeckStorageUnusedColorIdentitiesOpacity(int _opacity);
    void setVisualDeckStorageTooltipType(int value);
    void setVisualDeckStoragePromptForConversion(bool _prompt);
    void setVisualDeckStorageAlwaysConvert(bool _always);
    void setVisualDeckStorageInGame(bool enabled);
    void setVisualDeckStorageSelectionAnimation(bool enabled);
    void setVisualDeckStorageDeckPreviewStyle(int style);
    void setVisualDatabaseDisplayFilterToMostRecentSetsEnabled(bool _enabled);
    void setVisualDatabaseDisplayFilterToMostRecentSetsAmount(int _amount);

signals:
    void visualDeckStorageShowTagFilterChanged(bool _visible);
    void visualDeckStorageDefaultTagsListChanged();
    void visualDeckStorageShowColorIdentityChanged(bool _visible);
    void visualDeckStorageShowBannerCardComboBoxChanged(bool _visible);
    void visualDeckStorageShowTagsOnDeckPreviewsChanged(bool _visible);
    void visualDeckStorageShowUploadTimeChanged(bool _visible);
    void visualDeckStorageTagFilterBarCollapsedChanged(bool collapsed);
    void visualDeckStorageTagFilterBarHeightChanged(int height);
    void visualDeckStorageFolderTreeVisibleChanged(bool visible);
    void visualDeckStorageFolderTreeWidthChanged(int width);
    void visualDeckStorageDrawUnusedColorIdentitiesChanged(bool _visible);
    void visualDeckStorageUnusedColorIdentitiesOpacityChanged(bool value);
    void visualDeckStorageInGameChanged(bool enabled);
    void visualDeckStorageSelectionAnimationChanged(bool enabled);
    void visualDeckStorageDeckPreviewStyleChanged(int style);
    void visualDatabaseDisplayFilterToMostRecentSetsEnabledChanged(bool enabled);
    void visualDatabaseDisplayFilterToMostRecentSetsAmountChanged(int amount);

public:
    explicit VisualDeckStorageSettings(const QString &settingPath, QObject *parent = nullptr);

private:
    VisualDeckStorageSettings(const VisualDeckStorageSettings & /*other*/);
};

#endif // VISUAL_DECK_STORAGE_SETTINGS_H
