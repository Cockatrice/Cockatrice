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
    void retranslateUi();

signals:
    void folderActivated(QWidget *header);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void activateItem(QTreeWidgetItem *item);
    void updateStatus();
    void restoreExpansion(QTreeWidgetItem *item) const;

    QTreeWidget *treeWidget = nullptr;
    QLabel *statusLabel = nullptr;
    QStackedLayout *stackLayout = nullptr;
    QHash<QString, QPointer<QWidget>> headerByPath;
    QSet<QString> collapsedPaths; ///< Session-only; never persisted.
    bool loading = true;
    bool entriesEmpty = true;
    bool firstPopulation = true;
};

#endif // VISUAL_DECK_STORAGE_FOLDER_TREE_WIDGET_H
