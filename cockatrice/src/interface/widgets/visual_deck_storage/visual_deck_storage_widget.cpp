#include "visual_deck_storage_widget.h"

#include "../../../client/settings/cache_settings.h"
#include "../../../client/settings/shortcuts_settings.h"
#include "../../theme_icon.h"
#include "deck_preview/deck_preview_color_identity_filter_widget.h"
#include "deck_preview/deck_preview_widget.h"
#include "libcockatrice/card/database/card_database.h"
#include "libcockatrice/card/database/card_database_loader.h"
#include "visual_deck_storage_folder_display_widget.h"
#include "visual_deck_storage_folder_tree_widget.h"
#include "visual_deck_storage_model.h"
#include "visual_deck_storage_quick_settings_widget.h"
#include "visual_deck_storage_search_widget.h"
#include "visual_deck_storage_sort_filter_proxy_model.h"
#include "visual_deck_storage_sort_widget.h"
#include "visual_deck_storage_tag_filter_widget.h"
#include "visual_deck_storage_toggle_button.h"

#include <QAbstractItemModel>
#include <QAction>
#include <QChar>
#include <QDebug>
#include <QEvent>
#include <QHBoxLayout>
#include <QHideEvent>
#include <QLabel>
#include <QList>
#include <QModelIndex>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStringLiteral>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>
#include <QVariant>
#include <functional>
#include <libcockatrice/card/database/card_database_manager.h>
#include <libcockatrice/settings/cards_display_settings.h>
#include <libcockatrice/settings/paths_settings.h>
#include <libcockatrice/settings/visual_deck_storage_settings.h>
#include <libcockatrice/utility/qt_utils.h>
#include <qnamespace.h>

namespace
{
constexpr int kFolderTreeMinWidth = 150;
constexpr int kFolderTreeMaxWidth = 360;
constexpr int kFolderTreeWidthSaveDelayMs = 200;
constexpr int kFolderTreeUpdateDelayMs = 150;
constexpr int kFolderTreeScrollMargin = 24;
constexpr int kToolBarButtonSize = 32;
} // namespace

VisualDeckStorageWidget::VisualDeckStorageWidget(QWidget *parent, VisualDeckStorageSettings &settings)
    : QWidget(parent), visualDeckStorageSettings(settings), folderTreeUpdateDebouncer(kFolderTreeUpdateDelayMs),
      folderTreeWidthSaveDebouncer(kFolderTreeWidthSaveDelayMs)
{
    setObjectName(QStringLiteral("visualDeckStorageWidget"));
    // The model and proxy own all deck data, sorting and filtering. The view widgets below
    // only display the proxy's rows and their FilterMatchRole, so nothing touches the
    // filesystem outside the model.
    storageModel = new VisualDeckStorageModel(this);
    storageProxyModel = new VisualDeckStorageSortFilterProxyModel(this);
    storageProxyModel->setSourceModel(storageModel);

    layout = new QVBoxLayout(this);
    layout->setSpacing(0);
    layout->setContentsMargins(9, 0, 9, 5);
    setLayout(layout);

    // search bar row
    searchAndSortContainer = new QWidget(this);
    searchAndSortContainer->setObjectName(QStringLiteral("searchAndSortContainer"));
    searchAndSortLayout = new QHBoxLayout(searchAndSortContainer);
    searchAndSortLayout->setSpacing(3);
    searchAndSortLayout->setContentsMargins(9, 0, 9, 0);
    searchAndSortContainer->setLayout(searchAndSortLayout);

    deckPreviewColorIdentityFilterWidget = new DeckPreviewColorIdentityFilterWidget(this);
    sortWidget = new VisualDeckStorageSortWidget(this);
    searchWidget = new VisualDeckStorageSearchWidget(this);

    folderTreeButton = new VisualDeckStorageToggleButton(this);
    folderTreeButton->setObjectName(QStringLiteral("folderTreeButton"));
    folderTreeButton->setIcon(loadThemedIcon(QStringLiteral("icons/folders")));
    folderTreeButton->setCheckable(true);
    folderTreeButton->setFixedSize(kToolBarButtonSize, kToolBarButtonSize);
    folderTreeButton->setFocusPolicy(Qt::StrongFocus);

    tagFilterButton = new VisualDeckStorageToggleButton(this);
    tagFilterButton->setObjectName(QStringLiteral("tagFilterButton"));
    tagFilterButton->setIcon(loadThemedIcon(QStringLiteral("icons/tags")));
    tagFilterButton->setCheckable(true);
    tagFilterButton->setFixedSize(kToolBarButtonSize, kToolBarButtonSize);
    tagFilterButton->setFocusPolicy(Qt::StrongFocus);

    refreshButton = new QToolButton(this);
    refreshButton->setIcon(loadThemedIcon(QStringLiteral("icons/reload")));
    refreshButton->setFixedSize(kToolBarButtonSize, kToolBarButtonSize);
    connect(refreshButton, &QPushButton::clicked, this, &VisualDeckStorageWidget::refreshIfPossible);

    shareButton = new QToolButton(this);
    shareButton->setIcon(loadThemedIcon(QStringLiteral("icons/share"), AppColor::Informational));
    shareButton->setFixedSize(kToolBarButtonSize, kToolBarButtonSize);
    shareButton->setVisible(false);
    connect(shareButton, &QPushButton::clicked, this, &VisualDeckStorageWidget::shareRequested);

    quickSettingsWidget = new VisualDeckStorageQuickSettingsWidget(this);
    connect(quickSettingsWidget, &VisualDeckStorageQuickSettingsWidget::showFoldersChanged, this,
            &VisualDeckStorageWidget::updateShowFolders);
    connect(&visualDeckStorageSettings, &VisualDeckStorageSettings::visualDeckStorageShowTagFilterChanged, this,
            &VisualDeckStorageWidget::updateTagsVisibility);

    connect(folderTreeButton, &QToolButton::clicked, this, [this](const bool checked) {
        if (!quickSettingsWidget->getShowFolders()) {
            return;
        }
        visualDeckStorageSettings.setVisualDeckStorageFolderTreeVisible(checked);
    });
    connect(tagFilterButton, &QToolButton::clicked, this,
            [this](const bool checked) { visualDeckStorageSettings.setVisualDeckStorageShowTagFilter(checked); });

    searchAndSortLayout->addWidget(deckPreviewColorIdentityFilterWidget);
    searchAndSortLayout->addWidget(sortWidget);
    searchAndSortLayout->addWidget(searchWidget);
    searchAndSortLayout->addWidget(folderTreeButton);
    searchAndSortLayout->addWidget(tagFilterButton);
    searchAndSortLayout->addWidget(refreshButton);
    searchAndSortLayout->addWidget(shareButton);
    searchAndSortLayout->addWidget(quickSettingsWidget);

    // tag filter box
    tagFilterWidget = new VisualDeckStorageTagFilterWidget(this, visualDeckStorageSettings);
    tagFilterWidget->setAllTagsProvider([this] { return gatherVisibleTags(); });
    connect(tagFilterWidget, &VisualDeckStorageTagFilterWidget::filterChanged, this,
            &VisualDeckStorageWidget::updateTagFilter);

    deckPreviewSelectionAnimationEnabled =
        SettingsCache::instance().visualDeckStorage().getVisualDeckStorageSelectionAnimation();
    connect(&SettingsCache::instance().visualDeckStorage(),
            &VisualDeckStorageSettings::visualDeckStorageSelectionAnimationChanged, this,
            &VisualDeckStorageWidget::updateSelectionAnimationEnabled);

    deckPreviewStyle = SettingsCache::instance().visualDeckStorage().getVisualDeckStorageDeckPreviewStyle();
    connect(&SettingsCache::instance().visualDeckStorage(),
            &VisualDeckStorageSettings::visualDeckStorageDeckPreviewStyleChanged, this,
            &VisualDeckStorageWidget::updateDeckPreviewStyle);

    // deck area
    scrollArea = QtUtils::makeScrollArea(this);

    folderTreeWidget = new VisualDeckStorageFolderTreeWidget(this);
    connect(folderTreeWidget, &VisualDeckStorageFolderTreeWidget::folderActivated, this, [this](QWidget *header) {
        if (header != nullptr) {
            scrollArea->ensureWidgetVisible(header, kFolderTreeScrollMargin, kFolderTreeScrollMargin);
        }
    });
    connect(folderTreeWidget, &VisualDeckStorageFolderTreeWidget::clearFiltersRequested, tagFilterWidget,
            &VisualDeckStorageTagFilterWidget::clearFilters);
    connect(tagFilterWidget, &VisualDeckStorageTagFilterWidget::filterSummaryChanged, this, [this](const int) {
        folderTreeWidget->setActiveTagFilterSummary(tagFilterWidget->activeFilterCount(),
                                                    !visualDeckStorageSettings.getVisualDeckStorageShowTagFilter());
        updateTagFilterButton();
    });

    rightColumn = new QWidget(this);
    rightColumn->setObjectName(QStringLiteral("rightColumn"));
    auto *rightColumnLayout = QtUtils::makeLayout<QVBoxLayout>(rightColumn, 0);
    rightColumn->setLayout(rightColumnLayout);
    rightColumnLayout->addWidget(tagFilterWidget);
    rightColumnLayout->addWidget(scrollArea, 1);

    bodySplitter = new QSplitter(Qt::Horizontal, this);
    bodySplitter->setObjectName(QStringLiteral("bodySplitter"));
    bodySplitter->setChildrenCollapsible(false);
    bodySplitter->setHandleWidth(4);
    bodySplitter->addWidget(folderTreeWidget);
    bodySplitter->addWidget(rightColumn);
    bodySplitter->setStretchFactor(0, 0);
    bodySplitter->setStretchFactor(1, 1);
    folderTreeWidget->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    rightColumn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    // putting everything together
    layout->addWidget(searchAndSortContainer);
    layout->addWidget(bodySplitter, 1);

    connect(bodySplitter, &QSplitter::splitterMoved, this, [this](int /*pos*/, int /*index*/) {
        if (folderTreeResizeGuard) {
            return;
        }
        const QList<int> sizes = bodySplitter->sizes();
        if (sizes.size() != 2) {
            return;
        }
        const int requested = sizes[0];
        const int clamped = clampedFolderTreeWidth(requested);
        if (clamped != requested) {
            folderTreeResizeGuard = true;
            const int total = bodySplitter->width() - bodySplitter->handleWidth();
            bodySplitter->setSizes({clamped, qMax(0, total - clamped)});
            folderTreeResizeGuard = false;
        }
        folderTreeWidthSaveDebouncer.call(
            [this, clamped] { visualDeckStorageSettings.setVisualDeckStorageFolderTreeWidth(clamped); });
    });

    connect(&visualDeckStorageSettings, &VisualDeckStorageSettings::visualDeckStorageFolderTreeVisibleChanged, this,
            [this](bool) { updateBodyVisibility(); });
    connect(&visualDeckStorageSettings, &VisualDeckStorageSettings::visualDeckStorageFolderTreeWidthChanged, this,
            [this](const int width) {
                if (!folderTreeResizeGuard) {
                    applyFolderTreeWidth(width);
                }
            });

    folderTreeToggleAction = new QAction(this);
    folderTreeToggleAction->setShortcutContext(Qt::WidgetWithChildrenShortcut);
    connect(folderTreeToggleAction, &QAction::triggered, this, [this] {
        if (folderTreeButton->isEnabled()) {
            folderTreeButton->click();
        }
    });
    addAction(folderTreeToggleAction);
    connect(&SettingsCache::instance().shortcuts(), &ShortcutsSettings::shortCutChanged, this,
            &VisualDeckStorageWidget::refreshFolderTreeShortcuts);
    refreshFolderTreeShortcuts();

    // The deck data changed (a load finished, or a mutation happened): re-evaluate the filters,
    // since search/tag/color matches are computed against the data. Debounced so that a burst of
    // load completions triggers a single re-application instead of one O(n) pass per deck.
    refreshTimer = new QTimer(this);
    refreshTimer->setSingleShot(true);
    refreshTimer->setInterval(150);
    connect(refreshTimer, &QTimer::timeout, this, [this] {
        storageProxyModel->reapplyFilters();
        // A batch of decks finished loading: re-gather the tag chips from the visible decks once
        // the burst settles instead of on every individual load.
        tagFilterWidget->refreshTags();
    });
    connect(storageModel, &QAbstractItemModel::dataChanged, this, [this] { refreshTimer->start(); });
    connect(storageModel, &VisualDeckStorageModel::deckLoaded, this, [this] { refreshTimer->start(); });
    // A deck's file path changed: re-apply the sort, since orders like "filename" depend on it.
    connect(storageModel, &VisualDeckStorageModel::deckFilePathChanged, this, [this] { storageProxyModel->resort(); });
    connect(sortWidget, &VisualDeckStorageSortWidget::sortOrderChanged, this,
            &VisualDeckStorageWidget::updateSortOrder);
    // The filter widgets only own their ui state. Pushing it into the proxy model
    // happens here, so the children stay decoupled from the model layer.
    connect(deckPreviewColorIdentityFilterWidget, &DeckPreviewColorIdentityFilterWidget::activeColorsChanged, this,
            &VisualDeckStorageWidget::updateColorFilter);
    connect(deckPreviewColorIdentityFilterWidget, &DeckPreviewColorIdentityFilterWidget::filterModeChanged, this,
            &VisualDeckStorageWidget::updateColorFilter);
    connect(searchWidget, &VisualDeckStorageSearchWidget::searchTextChanged, this,
            &VisualDeckStorageWidget::updateSearchFilter);

    // The deck content search matches card names in the configured card language;
    // re-run it whenever that setting changes so active searches follow immediately.
    CardsDisplaySettings *cardsDisplay = &SettingsCache::instance().cardsDisplay();
    const auto reapplySearchForLanguage = [this] { storageProxyModel->reapplyFilters(); };
    connect(cardsDisplay, &CardsDisplaySettings::cardLangChanged, this, reapplySearchForLanguage);
    connect(cardsDisplay, &CardsDisplaySettings::cardSearchLanguageChanged, this, reapplySearchForLanguage);

    connect(CardDatabaseManager::getInstance(), &CardDatabase::cardDatabaseLoadingFinished, this,
            &VisualDeckStorageWidget::createRootFolderWidget);

    databaseLoadIndicator = new QLabel(this);
    databaseLoadIndicator->setAlignment(Qt::AlignCenter);

    updateBodyVisibility();
    retranslateUi();

    // Don't waste time processing the cards if they're going to get refreshed anyway once the db finishes loading
    if (CardDatabaseManager::getInstance()->getLoadStatus() == LoadStatus::Ok) {
        createRootFolderWidget();
        databaseLoadIndicator->setVisible(false);
    } else {
        scrollArea->setWidget(databaseLoadIndicator);
    }
}

void VisualDeckStorageWidget::refreshIfPossible()
{
    if (scrollArea->widget() != databaseLoadIndicator) {
        createRootFolderWidget();
    }
}

VisualDeckStorageWidget::~VisualDeckStorageWidget()
{
    flushPendingFolderTreeWidth();
}

void VisualDeckStorageWidget::hideEvent(QHideEvent *event)
{
    flushPendingFolderTreeWidth();
    QWidget::hideEvent(event);
}

void VisualDeckStorageWidget::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange && folderTreeButton != nullptr && tagFilterButton != nullptr) {
        folderTreeButton->setIcon(loadThemedIcon(QStringLiteral("icons/folders")));
        folderTreeButton->update();
        tagFilterButton->setIcon(loadThemedIcon(QStringLiteral("icons/tags")));
        tagFilterButton->update();
    }
}

void VisualDeckStorageWidget::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    if (scrollArea->widget() == folderWidget) {
        scrollArea->widget()->setMaximumWidth(scrollArea->viewport()->width());
        scrollArea->widget()->adjustSize();
    }
    if (folderTreePaneVisible) {
        restoreFolderTreeWidth();
        QTimer::singleShot(0, this, [this] {
            if (folderTreePaneVisible) {
                restoreFolderTreeWidth();
            }
        });
    }
}

void VisualDeckStorageWidget::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    if (scrollArea->widget() == folderWidget) {
        scrollArea->widget()->setMaximumWidth(scrollArea->viewport()->width());
        scrollArea->widget()->adjustSize();
    }
    if (folderTreePaneVisible && !folderTreeResizeGuard) {
        const QList<int> sizes = bodySplitter->sizes();
        if (sizes.size() == 2) {
            const int clamped = clampedFolderTreeWidth(sizes[0]);
            if (clamped != sizes[0]) {
                folderTreeResizeGuard = true;
                const int total = bodySplitter->width() - bodySplitter->handleWidth();
                bodySplitter->setSizes({clamped, qMax(0, total - clamped)});
                folderTreeResizeGuard = false;
            }
        }
    }
}

void VisualDeckStorageWidget::retranslateUi()
{
    if (databaseLoadIndicator) {
        databaseLoadIndicator->setText(tr("Loading database ..."));
    }

    updateFolderTreeButton();
    updateTagFilterButton();
    refreshButton->setToolTip(tr("Refresh loaded files"));
    shareButton->setToolTip(tr("Select decks to share"));
    quickSettingsWidget->setToolTip(tr("Visual Deck Storage Settings"));
    folderTreeWidget->retranslateUi();

    sortWidget->retranslateUi();
    tagFilterWidget->retranslateUi();
}

void VisualDeckStorageWidget::setShareSelectable(bool selectable)
{
    if (shareSelectable == selectable) {
        return;
    }
    shareSelectable = selectable;
    if (folderWidget != nullptr) {
        folderWidget->setShareSelectable(selectable);
    }
    emit shareSelectionChanged();
}

bool VisualDeckStorageWidget::isShareSelectable() const
{
    return shareSelectable;
}

QStringList VisualDeckStorageWidget::selectedFilePaths() const
{
    QStringList selectedPaths;
    if (folderWidget != nullptr) {
        const auto previews = folderWidget->findChildren<DeckPreviewWidget *>();
        for (DeckPreviewWidget *preview : previews) {
            // Filtered-out previews stay alive hidden in their sorted place, so only decks the
            // user can actually see are part of the share.
            if (preview->isVisible() && preview->isShareSelected()) {
                selectedPaths.append(preview->filePath);
            }
        }
    }
    return selectedPaths;
}

void VisualDeckStorageWidget::clearShareSelection()
{
    if (folderWidget != nullptr) {
        const auto previews = folderWidget->findChildren<DeckPreviewWidget *>();
        for (DeckPreviewWidget *preview : previews) {
            preview->setShareSelected(false);
        }
    }
}

void VisualDeckStorageWidget::setShareAvailable(bool available)
{
    shareButton->setVisible(available);
    shareButton->setEnabled(available);
}

void VisualDeckStorageWidget::setShareSelectedFiles(const QStringList &paths)
{
    if (folderWidget != nullptr) {
        const auto previews = folderWidget->findChildren<DeckPreviewWidget *>();
        for (DeckPreviewWidget *preview : previews) {
            preview->setShareSelected(paths.contains(preview->filePath));
        }
    }
}

/**
 * Gets a const pointer to the quick settings so that the values can be accessed.
 */
const VisualDeckStorageQuickSettingsWidget *VisualDeckStorageWidget::settings() const
{
    return quickSettingsWidget;
}

/**
 * Reapplies all sort and filter options by updating the proxy model.
 */
void VisualDeckStorageWidget::reapplySortAndFilters()
{
    storageProxyModel->setSortOrder(sortWidget->currentSortOrder());
    storageProxyModel->reapplyFilters();
}

/**
 * @brief Scans the deck folder and rebuilds the folder tree of deck previews.
 */
void VisualDeckStorageWidget::createRootFolderWidget()
{
    storageModel->setDeckPath(SettingsCache::instance().paths().getDeckPath());

    folderWidget =
        new VisualDeckStorageFolderDisplayWidget(this, this, QString(), false, quickSettingsWidget->getShowFolders());

    // QScrollArea::setWidget() deletes the widget it currently holds. If that is still the
    // database load indicator, take it back first so the label stays alive for retranslateUi().
    if (databaseLoadIndicator && scrollArea->widget() == databaseLoadIndicator) {
        scrollArea->takeWidget();
        databaseLoadIndicator->setParent(this);
        databaseLoadIndicator->setVisible(false);
    }

    scrollArea->setWidget(folderWidget); // this automatically destroys the old folderWidget
    scrollArea->widget()->setMaximumWidth(scrollArea->viewport()->width());
    scrollArea->widget()->adjustSize();

    connect(folderWidget, &VisualDeckStorageFolderDisplayWidget::visibleFoldersChanged, this,
            &VisualDeckStorageWidget::scheduleFolderTreeRebuild);
    folderTreeUpdateDebouncer.cancel();
    rebuildFolderTree();

    // Sort and filter runs against the model data, so it is safe to apply immediately.
    reapplySortAndFilters();
}

void VisualDeckStorageWidget::updateShowFolders(bool enabled)
{
    if (folderWidget) {
        folderWidget->updateShowFolders(enabled);
    }
    updateBodyVisibility();
}

void VisualDeckStorageWidget::updateSortOrder()
{
    storageProxyModel->setSortOrder(sortWidget->currentSortOrder());
}

void VisualDeckStorageWidget::updateTagFilter()
{
    const QStringList selected = tagFilterWidget->selectedTags();
    const QStringList excluded = tagFilterWidget->excludedTags();
    storageProxyModel->setTagFilter(QSet<QString>(selected.cbegin(), selected.cend()),
                                    QSet<QString>(excluded.cbegin(), excluded.cend()));
    // The visible deck set changed, so the chips are re-gathered from it.
    tagFilterWidget->refreshTags();
    updateFolderTreeFilterState();
}

/**
 * @brief The tags of all decks currently accepted by the proxy model.
 */
QSet<QString> VisualDeckStorageWidget::gatherVisibleTags() const
{
    QSet<QString> allTags;
    for (int proxyRow = 0; proxyRow < storageProxyModel->rowCount(); ++proxyRow) {
        const QModelIndex index = storageProxyModel->index(proxyRow, 0);
        if (!index.data(VisualDeckStorageRoles::FilterMatchRole).toBool()) {
            continue;
        }
        const QStringList deckTags = index.data(VisualDeckStorageRoles::TagsRole).toStringList();
        for (const QString &tag : deckTags) {
            allTags.insert(tag);
        }
    }
    return allTags;
}

/**
 * Pushes the color identity filter widget's state into the proxy model.
 */
void VisualDeckStorageWidget::updateColorFilter()
{
    storageProxyModel->setColorFilter(deckPreviewColorIdentityFilterWidget->getFilterMode(),
                                      deckPreviewColorIdentityFilterWidget->getActiveColors());
    updateFolderTreeFilterState();
}

/**
 * Pushes the search bar's text into the proxy model.
 */
void VisualDeckStorageWidget::updateSearchFilter(const QString &text)
{
    searchText = text;
    storageProxyModel->setSearchText(text);
    updateFolderTreeFilterState();
}

bool VisualDeckStorageWidget::hasActiveFilters() const
{
    return !searchText.isEmpty() || tagFilterWidget->hasActiveFilters() ||
           !deckPreviewColorIdentityFilterWidget->getActiveColors().isEmpty();
}

void VisualDeckStorageWidget::updateFolderTreeFilterState()
{
    folderTreeWidget->setFilterActive(hasActiveFilters());
}

void VisualDeckStorageWidget::updateTagsVisibility(const bool /*visible*/)
{
    updateBodyVisibility();
}

void VisualDeckStorageWidget::updateBodyVisibility()
{
    const bool showFolders = quickSettingsWidget->getShowFolders();
    const bool treeVisible = visualDeckStorageSettings.getVisualDeckStorageFolderTreeVisible() && showFolders;
    const bool showTagFilter = visualDeckStorageSettings.getVisualDeckStorageShowTagFilter();

    updateFolderTreeButton();
    updateTagFilterButton();

    if (folderTreePaneVisible && !treeVisible) {
        flushPendingFolderTreeWidth();
    }
    const bool wasVisible = folderTreePaneVisible;
    folderTreePaneVisible = treeVisible;
    folderTreeWidget->setVisible(treeVisible);
    if (treeVisible && !wasVisible) {
        restoreFolderTreeWidth();
        QTimer::singleShot(0, this, [this] {
            if (folderTreePaneVisible) {
                restoreFolderTreeWidth();
            }
        });
    }

    tagFilterWidget->setVisible(showTagFilter);
    folderTreeWidget->setActiveTagFilterSummary(tagFilterWidget->activeFilterCount(), !showTagFilter);
}

void VisualDeckStorageWidget::updateTagFilterButton()
{
    const bool visible = visualDeckStorageSettings.getVisualDeckStorageShowTagFilter();
    const int activeCount = tagFilterWidget != nullptr ? tagFilterWidget->activeFilterCount() : 0;
    const QSignalBlocker blocker(tagFilterButton);
    tagFilterButton->setChecked(visible);
    const QString actionText = visible ? tr("Hide tag filters") : tr("Show tag filters");
    tagFilterButton->setAccessibleName(actionText);
    tagFilterButton->setToolTip(activeCount > 0 ? tr("%1 (%n active filter(s))", "", activeCount).arg(actionText)
                                                : actionText);
}

void VisualDeckStorageWidget::updateFolderTreeButton()
{
    const bool showFolders = quickSettingsWidget->getShowFolders();
    const bool effectiveVisible = visualDeckStorageSettings.getVisualDeckStorageFolderTreeVisible() && showFolders;
    const QSignalBlocker blocker(folderTreeButton);
    folderTreeButton->setEnabled(showFolders);
    folderTreeButton->setChecked(effectiveVisible);
    const QString actionText = effectiveVisible ? tr("Hide folder tree") : tr("Show folder tree");
    folderTreeButton->setAccessibleName(actionText);
    folderTreeButton->setToolTip(showFolders ? actionText : tr("Folder tree needs \"Show Folders\" enabled"));
}

void VisualDeckStorageWidget::refreshFolderTreeShortcuts()
{
    if (folderTreeToggleAction == nullptr) {
        return;
    }
    folderTreeToggleAction->setShortcuts(
        SettingsCache::instance().shortcuts().getShortcut(QStringLiteral("VisualDeckStorage/aToggleFolderTree")));
}

void VisualDeckStorageWidget::scheduleFolderTreeRebuild()
{
    folderTreeUpdateDebouncer.call([this] { rebuildFolderTree(); });
}

void VisualDeckStorageWidget::rebuildFolderTree()
{
    folderTreeUpdateDebouncer.cancel();
    if (folderWidget == nullptr) {
        return;
    }
    folderTreeWidget->setEntries(folderWidget->visibleFolderEntries());
    updateFolderTreeFilterState();
}

int VisualDeckStorageWidget::clampedFolderTreeWidth(const int requestedWidth) const
{
    const int vdsWidth = width();
    const int maxWidth = vdsWidth > 0 ? qMin(kFolderTreeMaxWidth, vdsWidth * 2 / 5) : kFolderTreeMaxWidth;
    const int minWidth = qMin(kFolderTreeMinWidth, maxWidth);
    return qBound(minWidth, requestedWidth, maxWidth);
}

void VisualDeckStorageWidget::applyFolderTreeWidth(const int requestedWidth)
{
    if (!folderTreePaneVisible) {
        return;
    }
    const int total = bodySplitter->width() - bodySplitter->handleWidth();
    if (total <= 0) {
        return;
    }
    const int treeWidth = clampedFolderTreeWidth(requestedWidth);
    const QList<int> sizes = bodySplitter->sizes();
    if (sizes.size() == 2 && sizes.value(0) == treeWidth) {
        return;
    }
    folderTreeResizeGuard = true;
    bodySplitter->setSizes({treeWidth, qMax(0, total - treeWidth)});
    folderTreeResizeGuard = false;
}

void VisualDeckStorageWidget::restoreFolderTreeWidth()
{
    applyFolderTreeWidth(visualDeckStorageSettings.getVisualDeckStorageFolderTreeWidth());
}

void VisualDeckStorageWidget::flushPendingFolderTreeWidth()
{
    const bool previousGuard = folderTreeResizeGuard;
    folderTreeResizeGuard = true;
    folderTreeWidthSaveDebouncer.flush();
    folderTreeResizeGuard = previousGuard;
}

void VisualDeckStorageWidget::updateSelectionAnimationEnabled(const bool enabled)
{
    deckPreviewSelectionAnimationEnabled = enabled;

    // Pushed down the tree instead of every preview subscribing to the setting, so a
    // folder of a thousand decks costs one connection. Previews created later read the
    // flag when they are constructed.
    if (folderWidget == nullptr) {
        return;
    }

    const auto previews = folderWidget->findChildren<DeckPreviewWidget *>();
    for (DeckPreviewWidget *preview : previews) {
        preview->setSelectionAnimationEnabled(enabled);
    }
}

void VisualDeckStorageWidget::updateDeckPreviewStyle(const int style)
{
    deckPreviewStyle = style;

    // Same push-down as the animation flag: one connection for the whole tree, and a
    // preview created later reads the value from this widget when it is constructed.
    if (folderWidget == nullptr) {
        return;
    }

    const auto previews = folderWidget->findChildren<DeckPreviewWidget *>();
    for (DeckPreviewWidget *preview : previews) {
        preview->setDeckPreviewStyle(style);
    }
}
