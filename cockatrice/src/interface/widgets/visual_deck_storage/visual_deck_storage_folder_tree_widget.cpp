#include "visual_deck_storage_folder_tree_widget.h"

#include "../general/display/banner_widget.h"

#include <QAbstractItemView>
#include <QEvent>
#include <QKeyEvent>
#include <QLabel>
#include <QSignalBlocker>
#include <QStackedLayout>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QVariant>
#include <algorithm>

namespace
{
void sortChildrenCaseInsensitive(QTreeWidgetItem *item)
{
    QList<QTreeWidgetItem *> children = item->takeChildren();
    std::stable_sort(children.begin(), children.end(), [](QTreeWidgetItem *a, QTreeWidgetItem *b) {
        const int caseInsensitive = QString::compare(a->text(0), b->text(0), Qt::CaseInsensitive);
        if (caseInsensitive != 0) {
            return caseInsensitive < 0;
        }
        return QString::compare(a->text(0), b->text(0), Qt::CaseSensitive) < 0;
    });
    item->addChildren(children);
    for (QTreeWidgetItem *child : children) {
        sortChildrenCaseInsensitive(child);
    }
}
} // namespace

VisualDeckStorageFolderTreeWidget::VisualDeckStorageFolderTreeWidget(QWidget *parent) : QWidget(parent)
{
    treeWidget = new QTreeWidget(this);
    treeWidget->setHeaderHidden(true);
    treeWidget->setSelectionMode(QAbstractItemView::SingleSelection);
    treeWidget->setFocusPolicy(Qt::StrongFocus);
    treeWidget->installEventFilter(this);

    statusLabel = new QLabel(this);
    statusLabel->setAlignment(Qt::AlignCenter);
    statusLabel->setWordWrap(true);

    stackLayout = new QStackedLayout(this);
    stackLayout->setContentsMargins(0, 0, 0, 0);
    stackLayout->addWidget(treeWidget);
    stackLayout->addWidget(statusLabel);
    setLayout(stackLayout);

    connect(treeWidget, &QTreeWidget::itemClicked, this,
            [this](QTreeWidgetItem *item, int /*column*/) { activateItem(item); });
    connect(treeWidget, &QTreeWidget::itemCollapsed, this,
            [this](QTreeWidgetItem *item) { collapsedPaths.insert(item->data(0, Qt::UserRole).toString()); });
    connect(treeWidget, &QTreeWidget::itemExpanded, this,
            [this](QTreeWidgetItem *item) { collapsedPaths.remove(item->data(0, Qt::UserRole).toString()); });

    updateStatus();
}

void VisualDeckStorageFolderTreeWidget::setEntries(const QList<VisualDeckStorageFolderEntry> &entries)
{
    loading = false;
    entriesEmpty = entries.isEmpty();

    QTreeWidgetItem *current = treeWidget->currentItem();
    const bool hadCurrent = current != nullptr;
    const QString currentPath = hadCurrent ? current->data(0, Qt::UserRole).toString() : QString();

    {
        const QSignalBlocker blocker(treeWidget);
        treeWidget->clear();
        headerByPath.clear();

        if (!entries.isEmpty()) {
            QHash<QString, QTreeWidgetItem *> items;
            for (const VisualDeckStorageFolderEntry &entry : entries) {
                const QString &path = entry.folderPath;
                auto *item = new QTreeWidgetItem;
                item->setText(0, path.isEmpty() ? tr("Deck Storage") : path.section('/', -1));
                item->setData(0, Qt::UserRole, path);
                if (entry.header != nullptr) {
                    headerByPath.insert(path, QPointer<QWidget>(entry.header));
                }

                if (path.isEmpty()) {
                    treeWidget->addTopLevelItem(item);
                    items.insert(path, item);
                    continue;
                }

                const int slash = path.lastIndexOf('/');
                const QString parentPath = slash >= 0 ? path.left(slash) : QString();
                QTreeWidgetItem *parentItem = items.value(parentPath, nullptr);
                if (parentItem == nullptr) {
                    // The display tree always keeps a visible folder under a visible parent;
                    // fall back to the root if a malformed entry arrives.
                    parentItem = items.value(QString(), nullptr);
                }
                if (parentItem == nullptr) {
                    delete item;
                    continue;
                }
                parentItem->addChild(item);
                items.insert(path, item);
            }

            for (int i = 0; i < treeWidget->topLevelItemCount(); ++i) {
                sortChildrenCaseInsensitive(treeWidget->topLevelItem(i));
            }

            if (firstPopulation) {
                treeWidget->expandAll();
                firstPopulation = false;
            } else {
                for (int i = 0; i < treeWidget->topLevelItemCount(); ++i) {
                    restoreExpansion(treeWidget->topLevelItem(i));
                }
            }

            if (hadCurrent) {
                if (QTreeWidgetItem *restored = items.value(currentPath, nullptr)) {
                    treeWidget->setCurrentItem(restored);
                    restored->setSelected(true);
                }
            }
        }
    }

    updateStatus();
}

void VisualDeckStorageFolderTreeWidget::retranslateUi()
{
    if (treeWidget->topLevelItemCount() > 0) {
        treeWidget->topLevelItem(0)->setText(0, tr("Deck Storage"));
    }
    updateStatus();
}

void VisualDeckStorageFolderTreeWidget::activateItem(QTreeWidgetItem *item)
{
    if (item == nullptr) {
        return;
    }
    treeWidget->setCurrentItem(item);
    const QPointer<QWidget> header = headerByPath.value(item->data(0, Qt::UserRole).toString());
    if (!header.isNull()) {
        emit folderActivated(header.data());
    }
}

bool VisualDeckStorageFolderTreeWidget::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == treeWidget && event->type() == QEvent::KeyPress) {
        auto *keyEvent = static_cast<QKeyEvent *>(event);
        switch (keyEvent->key()) {
            case Qt::Key_Return:
            case Qt::Key_Enter:
            case Qt::Key_Space:
                activateItem(treeWidget->currentItem());
                return true;
            default:
                break;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void VisualDeckStorageFolderTreeWidget::updateStatus()
{
    if (loading) {
        statusLabel->setText(tr("Loading folders…"));
        stackLayout->setCurrentWidget(statusLabel);
    } else if (entriesEmpty) {
        statusLabel->setText(tr("No folders match the active filters"));
        stackLayout->setCurrentWidget(statusLabel);
    } else {
        stackLayout->setCurrentWidget(treeWidget);
    }
}

void VisualDeckStorageFolderTreeWidget::restoreExpansion(QTreeWidgetItem *item) const
{
    if (item == nullptr) {
        return;
    }
    if (item->childCount() > 0) {
        item->setExpanded(!collapsedPaths.contains(item->data(0, Qt::UserRole).toString()));
    }
    for (int i = 0; i < item->childCount(); ++i) {
        restoreExpansion(item->child(i));
    }
}
