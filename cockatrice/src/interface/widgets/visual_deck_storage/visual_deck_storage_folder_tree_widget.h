/**
 * @file visual_deck_storage_folder_tree_widget.h
 * @ingroup VisualDeckStorageWidgets
 * @brief Folder-only navigation tree for the Visual Deck Storage sidebar.
 *
 * The tree mirrors the rendered folder display tree, never the filesystem or the
 * deck files. Activating a folder node emits the matching section header so the
 * storage view can scroll to it.
 */

#ifndef VISUAL_DECK_STORAGE_FOLDER_TREE_WIDGET_H
#define VISUAL_DECK_STORAGE_FOLDER_TREE_WIDGET_H

#include "visual_deck_storage_folder_display_widget.h"

#include <QHash>
#include <QList>
#include <QPointer>
#include <QSet>
#include <QString>
#include <QWidget>
#include <qtmetamacros.h>

class QLabel;
class QStackedLayout;
class QToolButton;
class QTreeWidget;
class QTreeWidgetItem;

class VisualDeckStorageFolderTreeWidget final : public QWidget
{
    Q_OBJECT
public:
    explicit VisualDeckStorageFolderTreeWidget(QWidget *parent = nullptr);

    /**
     * @brief Rebuilds the tree from the visible folder sections.
     *
     * @p entries is the flat list of visible folders in display order; the root
     * folder has an empty path.
     */
    void setEntries(const QList<VisualDeckStorageFolderEntry> &entries);
    /**
     * @brief Sets whether any search, tag or color filter is active.
     *
     * Only when a filter is active does an empty tree report that filters hid the
     * folders; otherwise it reports that there are no folders to show.
     */
    void setFilterActive(bool active);
    /**
     * @brief Sets the active tag filter count and whether the pane header summary is shown.
     *
     * The summary is only shown while the tag filter bar itself is hidden; when
     * the bar is visible its chips already carry the active filter state.
     */
    void setActiveTagFilterSummary(int count, bool summaryVisible);
    void retranslateUi();

signals:
    void folderActivated(QWidget *header);
    void clearFiltersRequested();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void activateItem(QTreeWidgetItem *item);
    void updateStatus();
    void updateFilterHeader();
    void restoreExpansion(QTreeWidgetItem *item) const;

    QTreeWidget *treeWidget = nullptr;
    QLabel *statusLabel = nullptr;
    QWidget *filterHeaderWidget = nullptr;
    QLabel *filterSummaryLabel = nullptr;
    QToolButton *clearFiltersButton = nullptr;
    QStackedLayout *stackLayout = nullptr;
    QHash<QString, QPointer<QWidget>> headerByPath;
    QSet<QString> collapsedPaths; ///< Session-only; never persisted.
    int activeTagFilterCount = 0;
    bool tagFilterSummaryVisible = false;
    bool filterActive = false;
    bool loading = true;
    bool entriesEmpty = true;
    bool firstPopulation = true;
};

#endif // VISUAL_DECK_STORAGE_FOLDER_TREE_WIDGET_H
