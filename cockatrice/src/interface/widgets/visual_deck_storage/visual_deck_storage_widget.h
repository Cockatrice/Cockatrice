/**
 * @file visual_deck_storage_widget.h
 * @ingroup VisualDeckStorageWidgets
 */

#ifndef VISUAL_DECK_STORAGE_WIDGET_H
#define VISUAL_DECK_STORAGE_WIDGET_H

#include <QPointer>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QWidget>
#include <libcockatrice/utility/debouncer.h>
#include <qtmetamacros.h>

class QAction;
class QEvent;
class QHideEvent;
class QLabel;
class QTimer;
class DeckPreviewColorIdentityFilterWidget;
class VisualDeckStorageFolderDisplayWidget;
class VisualDeckStorageFolderTreeWidget;
class VisualDeckStorageQuickSettingsWidget;
class VisualDeckStorageSearchWidget;
class VisualDeckStorageSortWidget;
class VisualDeckStorageTagFilterWidget;
class QHBoxLayout;
class QScrollArea;
class QSplitter;
class QToolButton;
class QVBoxLayout;
class VisualDeckStorageModel;
class VisualDeckStorageSettings;
class VisualDeckStorageSortFilterProxyModel;
struct LoadedDeck;

class VisualDeckStorageWidget final : public QWidget
{
    Q_OBJECT
public:
    VisualDeckStorageWidget(QWidget *parent, VisualDeckStorageSettings &settings);
    ~VisualDeckStorageWidget() override;
    void refreshIfPossible();
    void retranslateUi();
    void setShareSelectable(bool selectable);
    [[nodiscard]] bool isShareSelectable() const;
    [[nodiscard]] QStringList selectedFilePaths() const;
    void setShareSelectedFiles(const QStringList &paths);
    void clearShareSelection();
    void setShareAvailable(bool available);

    VisualDeckStorageTagFilterWidget *tagFilterWidget;
    bool deckPreviewSelectionAnimationEnabled;
    /// The deck preview style (a VisualDeckStorageSettings::DeckPreviewStyle value)
    /// the previews are built with; pushed down on change.
    int deckPreviewStyle;

    [[nodiscard]] const VisualDeckStorageQuickSettingsWidget *settings() const;
    [[nodiscard]] VisualDeckStorageModel *model() const
    {
        return storageModel;
    }
    [[nodiscard]] VisualDeckStorageSortFilterProxyModel *proxyModel() const
    {
        return storageProxyModel;
    }

public slots:
    /**
     * @brief Starts scanning the deck folder and rebuilds the folder tree and previews.
     */
    void createRootFolderWidget();
    void updateShowFolders(bool enabled);
    void updateTagsVisibility(bool visible);
    void updateSelectionAnimationEnabled(bool enabled);
    void updateDeckPreviewStyle(int style);
    void updateSortOrder();
    void updateTagFilter();
    void updateColorFilter();
    void updateSearchFilter(const QString &text);

signals:
    void deckLoadRequested(const QString &filePath);
    void openDeckEditor(const LoadedDeck &deck);
    void shareDeckRequested(const QString &filePath);
    void shareSelectionChanged();
    void shareRequested();

protected:
    void changeEvent(QEvent *event) override;
    void hideEvent(QHideEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;

private:
    void reapplySortAndFilters();
    [[nodiscard]] QSet<QString> gatherVisibleTags() const;
    [[nodiscard]] bool hasActiveFilters() const;
    void updateFolderTreeFilterState();
    void updateBodyVisibility();
    void updateFolderTreeButton();
    void updateTagFilterButton();
    void refreshFolderTreeShortcuts();
    void scheduleFolderTreeRebuild();
    void rebuildFolderTree();
    void applyFolderTreeWidth(int requestedWidth);
    void restoreFolderTreeWidth();
    void flushPendingFolderTreeWidth();
    [[nodiscard]] int clampedFolderTreeWidth(int requestedWidth) const;

private:
    VisualDeckStorageSettings &visualDeckStorageSettings;
    QtUtils::Debouncer folderTreeUpdateDebouncer;
    QtUtils::Debouncer folderTreeWidthSaveDebouncer;
    QVBoxLayout *layout;
    QWidget *searchAndSortContainer;
    QHBoxLayout *searchAndSortLayout;
    QPointer<QLabel> databaseLoadIndicator;
    VisualDeckStorageSortWidget *sortWidget;
    VisualDeckStorageSearchWidget *searchWidget;
    DeckPreviewColorIdentityFilterWidget *deckPreviewColorIdentityFilterWidget;
    QToolButton *folderTreeButton;
    QToolButton *tagFilterButton;
    QAction *folderTreeToggleAction;
    QToolButton *refreshButton;
    QToolButton *shareButton;
    VisualDeckStorageQuickSettingsWidget *quickSettingsWidget;
    QSplitter *bodySplitter;
    QWidget *rightColumn;
    VisualDeckStorageFolderTreeWidget *folderTreeWidget;
    QScrollArea *scrollArea;
    VisualDeckStorageFolderDisplayWidget *folderWidget = nullptr;
    VisualDeckStorageModel *storageModel = nullptr;
    VisualDeckStorageSortFilterProxyModel *storageProxyModel = nullptr;
    QTimer *refreshTimer = nullptr; ///< Coalesces the re-apply/refresh burst following a batch of deck loads.
    QString searchText;
    bool folderTreePaneVisible = false;
    bool folderTreeResizeGuard = false;
    bool shareSelectable = false;
};

#endif // VISUAL_DECK_STORAGE_WIDGET_H
