#include "visual_deck_storage_folder_tree_widget.h"

#include "../general/display/banner_widget.h"

#include <QAbstractItemView>
#include <QEvent>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPalette>
#include <QSignalBlocker>
#include <QStackedLayout>
#include <QToolButton>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QVBoxLayout>
#include <QVariant>
#include <algorithm>
#include <libcockatrice/utility/qt_utils.h>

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
    setObjectName(QStringLiteral("folderTreeWidget"));
    auto *rootLayout = QtUtils::makeLayout<QVBoxLayout>(this, 0);
    setLayout(rootLayout);

    filterHeaderWidget = new QWidget(this);
    filterHeaderWidget->setObjectName(QStringLiteral("filterHeaderWidget"));
    auto *filterHeaderLayout = QtUtils::makeLayout<QHBoxLayout>(filterHeaderWidget, 4);
    filterHeaderLayout->setContentsMargins(4, 2, 4, 2);
    filterSummaryLabel = new QLabel(filterHeaderWidget);
    filterSummaryLabel->setObjectName(QStringLiteral("filterSummaryLabel"));
    filterSummaryLabel->setForegroundRole(QPalette::PlaceholderText);
    filterHeaderLayout->addWidget(filterSummaryLabel);
    filterHeaderLayout->addStretch(1);
    clearFiltersButton = new QToolButton(filterHeaderWidget);
    clearFiltersButton->setObjectName(QStringLiteral("clearFiltersButton"));
    clearFiltersButton->setAutoRaise(true);
    clearFiltersButton->setFocusPolicy(Qt::StrongFocus);
    filterHeaderLayout->addWidget(clearFiltersButton);
    filterHeaderWidget->setLayout(filterHeaderLayout);
    filterHeaderWidget->setVisible(false);
    rootLayout->addWidget(filterHeaderWidget);

    auto *stackContainer = new QWidget(this);
    stackContainer->setObjectName(QStringLiteral("folderTreeStack"));
    stackLayout = QtUtils::makeLayout<QStackedLayout>(stackContainer);
    stackContainer->setLayout(stackLayout);

    treeWidget = new QTreeWidget(stackContainer);
    treeWidget->setObjectName(QStringLiteral("folderTree"));
    treeWidget->setHeaderHidden(true);
    treeWidget->setSelectionMode(QAbstractItemView::SingleSelection);
    treeWidget->setFocusPolicy(Qt::StrongFocus);
    treeWidget->installEventFilter(this);

    statusLabel = new QLabel(stackContainer);
    statusLabel->setObjectName(QStringLiteral("folderTreeStatusLabel"));
    statusLabel->setAlignment(Qt::AlignCenter);
    statusLabel->setWordWrap(true);

    stackLayout->addWidget(treeWidget);
    stackLayout->addWidget(statusLabel);
    rootLayout->addWidget(stackContainer, 1);

    connect(treeWidget, &QTreeWidget::itemClicked, this,
            [this](QTreeWidgetItem *item, int /*column*/) { activateItem(item); });
    connect(treeWidget, &QTreeWidget::itemCollapsed, this,
            [this](QTreeWidgetItem *item) { collapsedPaths.insert(item->data(0, Qt::UserRole).toString()); });
    connect(treeWidget, &QTreeWidget::itemExpanded, this,
            [this](QTreeWidgetItem *item) { collapsedPaths.remove(item->data(0, Qt::UserRole).toString()); });
    connect(clearFiltersButton, &QToolButton::clicked, this, &VisualDeckStorageFolderTreeWidget::clearFiltersRequested);

    updateFilterHeader();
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

void VisualDeckStorageFolderTreeWidget::setFilterActive(const bool active)
{
    if (filterActive == active) {
        return;
    }
    filterActive = active;
    updateStatus();
}

void VisualDeckStorageFolderTreeWidget::setActiveTagFilterSummary(const int count, const bool summaryVisible)
{
    if (activeTagFilterCount == count && tagFilterSummaryVisible == summaryVisible) {
        return;
    }
    activeTagFilterCount = count;
    tagFilterSummaryVisible = summaryVisible;
    updateFilterHeader();
}

void VisualDeckStorageFolderTreeWidget::retranslateUi()
{
    for (int i = 0; i < treeWidget->topLevelItemCount(); ++i) {
        QTreeWidgetItem *item = treeWidget->topLevelItem(i);
        if (item != nullptr && item->data(0, Qt::UserRole).toString().isEmpty()) {
            item->setText(0, tr("Deck Storage"));
        }
    }
    updateFilterHeader();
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
        statusLabel->setText(filterActive ? tr("No folders match the active filters") : tr("No folders to show"));
        stackLayout->setCurrentWidget(statusLabel);
    } else {
        stackLayout->setCurrentWidget(treeWidget);
    }
}

void VisualDeckStorageFolderTreeWidget::updateFilterHeader()
{
    filterHeaderWidget->setVisible(tagFilterSummaryVisible && activeTagFilterCount > 0);
    filterSummaryLabel->setText(activeTagFilterCount > 0 ? tr("%n active filter(s)", "", activeTagFilterCount)
                                                         : QString());
    clearFiltersButton->setText(tr("Clear"));
    clearFiltersButton->setToolTip(tr("Clear active tag filters"));
    clearFiltersButton->setAccessibleName(tr("Clear active tag filters"));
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
