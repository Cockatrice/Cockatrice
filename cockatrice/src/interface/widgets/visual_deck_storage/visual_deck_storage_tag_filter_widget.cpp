#include "visual_deck_storage_tag_filter_widget.h"

#include "../../../client/settings/cache_settings.h"
#include "../../theme_icon.h"
#include "../general/layout_containers/flow_widget.h"
#include "deck_preview/deck_preview_tag_display_widget.h"

#include <QEvent>
#include <QFocusEvent>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLayout>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QPalette>
#include <QResizeEvent>
#include <QScrollArea>
#include <QSet>
#include <QSharedPointer>
#include <QShowEvent>
#include <QSizePolicy>
#include <QString>
#include <QToolButton>
#include <QVBoxLayout>
#include <algorithm>
#include <compare>
#include <functional>
#include <libcockatrice/settings/visual_deck_storage_settings.h>
#include <qnamespace.h>

namespace
{
constexpr int kHeaderHeight = 28;
constexpr int kHandleHeight = 6;
constexpr int kMinRowHeight = 32;
constexpr int kMaxRows = 5;
constexpr int kResizeStep = 16;
constexpr int kIconSize = 16;
} // namespace

class VisualDeckStorageTagFilterResizeHandle final : public QWidget
{
public:
    explicit VisualDeckStorageTagFilterResizeHandle(QWidget *parent = nullptr) : QWidget(parent)
    {
        setFixedHeight(kHandleHeight);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        setFocusPolicy(Qt::StrongFocus);
        setCursor(Qt::SplitVCursor);
    }

    std::function<void()> dragStarted;
    std::function<void(int)> dragDelta;
    std::function<void()> dragFinished;
    std::function<void()> resetRequested;
    std::function<void(int)> stepRequested;
    std::function<void(bool)> jumpRequested;

protected:
    void paintEvent(QPaintEvent *event) override
    {
        QWidget::paintEvent(event);
        const int gripWidth = qMin(24, qMax(0, width() - 8));
        if (gripWidth <= 0) {
            return;
        }

        QPainter painter(this);
        painter.setPen(palette().color(hasFocus() ? QPalette::Highlight : QPalette::Mid));
        const int left = (width() - gripWidth) / 2;
        const int right = left + gripWidth;
        const int middle = height() / 2;
        painter.drawLine(left, middle - 1, right, middle - 1);
        painter.drawLine(left, middle + 1, right, middle + 1);
    }

    void mousePressEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton) {
            pressing = true;
            pressGlobalY = qRound(event->globalPosition().y());
            if (dragStarted) {
                dragStarted();
            }
            event->accept();
            return;
        }
        QWidget::mousePressEvent(event);
    }

    void mouseMoveEvent(QMouseEvent *event) override
    {
        if (pressing) {
            if (dragDelta) {
                dragDelta(qRound(event->globalPosition().y()) - pressGlobalY);
            }
            event->accept();
            return;
        }
        QWidget::mouseMoveEvent(event);
    }

    void mouseReleaseEvent(QMouseEvent *event) override
    {
        if (pressing && event->button() == Qt::LeftButton) {
            pressing = false;
            if (dragFinished) {
                dragFinished();
            }
            event->accept();
            return;
        }
        QWidget::mouseReleaseEvent(event);
    }

    void mouseDoubleClickEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton) {
            pressing = false;
            if (resetRequested) {
                resetRequested();
            }
            event->accept();
            return;
        }
        QWidget::mouseDoubleClickEvent(event);
    }

    void keyPressEvent(QKeyEvent *event) override
    {
        switch (event->key()) {
            case Qt::Key_Up:
                if (stepRequested) {
                    stepRequested(kResizeStep);
                }
                event->accept();
                return;
            case Qt::Key_Down:
                if (stepRequested) {
                    stepRequested(-kResizeStep);
                }
                event->accept();
                return;
            case Qt::Key_Home:
                if (jumpRequested) {
                    jumpRequested(false);
                }
                event->accept();
                return;
            case Qt::Key_End:
                if (jumpRequested) {
                    jumpRequested(true);
                }
                event->accept();
                return;
            case Qt::Key_Return:
            case Qt::Key_Enter:
            case Qt::Key_Space:
                if (resetRequested) {
                    resetRequested();
                }
                event->accept();
                return;
            default:
                QWidget::keyPressEvent(event);
                return;
        }
    }

    void focusInEvent(QFocusEvent *event) override
    {
        QWidget::focusInEvent(event);
        update();
    }

    void focusOutEvent(QFocusEvent *event) override
    {
        QWidget::focusOutEvent(event);
        update();
    }

    void changeEvent(QEvent *event) override
    {
        QWidget::changeEvent(event);
        if (event->type() == QEvent::PaletteChange || event->type() == QEvent::StyleChange) {
            update();
        }
    }

private:
    bool pressing = false;
    int pressGlobalY = 0;
};

VisualDeckStorageTagFilterWidget::VisualDeckStorageTagFilterWidget(QWidget *parent) : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Minimum);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    auto *headerWidget = new QWidget(this);
    headerWidget->setFixedHeight(kHeaderHeight);
    headerWidget->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    auto *headerLayout = new QHBoxLayout(headerWidget);
    headerLayout->setContentsMargins(5, 0, 5, 0);
    headerLayout->setSpacing(4);

    collapseButton = new QToolButton(headerWidget);
    collapseButton->setAutoRaise(true);
    collapseButton->setFixedSize(24, 24);
    collapseButton->setIconSize(QSize(kIconSize, kIconSize));
    collapseButton->setFocusPolicy(Qt::StrongFocus);
    connect(collapseButton, &QToolButton::clicked, this, [this] {
        SettingsCache::instance().visualDeckStorage().setVisualDeckStorageTagFilterBarCollapsed(!collapsed);
    });

    filterIconLabel = new QLabel(headerWidget);
    filterIconLabel->setFixedSize(kIconSize, kIconSize);
    filterIconLabel->setAlignment(Qt::AlignCenter);

    tagsLabel = new QLabel(headerWidget);

    filterSummaryLabel = new QLabel(headerWidget);
    filterSummaryLabel->setForegroundRole(QPalette::PlaceholderText);
    filterSummaryLabel->setVisible(false);

    headerLayout->addWidget(collapseButton);
    headerLayout->addWidget(filterIconLabel);
    headerLayout->addWidget(tagsLabel);
    headerLayout->addWidget(filterSummaryLabel);
    headerLayout->addStretch(1);
    layout->addWidget(headerWidget);

    bodyContainer = new QWidget(this);
    bodyContainer->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    auto *bodyLayout = new QVBoxLayout(bodyContainer);
    bodyLayout->setContentsMargins(5, 0, 5, 0);
    bodyLayout->setSpacing(0);

    flowWidget = new FlowWidget(bodyContainer, Qt::Horizontal, Qt::ScrollBarAlwaysOff, Qt::ScrollBarAsNeeded);
    bodyLayout->addWidget(flowWidget);

    resizeHandle = new VisualDeckStorageTagFilterResizeHandle(bodyContainer);
    bodyLayout->addWidget(resizeHandle);
    layout->addWidget(bodyContainer);

    resizeHandle->dragStarted = [this] {
        dragStartHeight = effectiveChipHeight();
        dragMoved = false;
    };
    resizeHandle->dragDelta = [this](const int delta) {
        if (delta == 0) {
            return;
        }
        dragMoved = true;
        liveDragHeight = qBound(rowHeight(), dragStartHeight + delta, maxBarHeight());
        updateBarLayout();
    };
    resizeHandle->dragFinished = [this] {
        const bool moved = dragMoved;
        dragMoved = false;
        if (moved && liveDragHeight >= 0) {
            const int newHeight = liveDragHeight;
            liveDragHeight = -1;
            SettingsCache::instance().visualDeckStorage().setVisualDeckStorageTagFilterBarHeight(newHeight);
        } else {
            liveDragHeight = -1;
            updateBarLayout();
        }
    };
    resizeHandle->resetRequested = [this] { resetBarHeight(); };
    resizeHandle->stepRequested = [this](const int delta) { handleResizeStep(delta); };
    resizeHandle->jumpRequested = [this](const bool toMax) {
        SettingsCache::instance().visualDeckStorage().setVisualDeckStorageTagFilterBarHeight(toMax ? maxBarHeight()
                                                                                                   : rowHeight());
    };

    connect(this, &VisualDeckStorageTagFilterWidget::filterChanged, this,
            &VisualDeckStorageTagFilterWidget::updateFilterSummary);

    auto &settings = SettingsCache::instance().visualDeckStorage();
    collapsed = settings.getVisualDeckStorageTagFilterBarCollapsed();
    customBarHeight = settings.getVisualDeckStorageTagFilterBarHeight();
    connect(&settings, &VisualDeckStorageSettings::visualDeckStorageTagFilterBarCollapsedChanged, this,
            &VisualDeckStorageTagFilterWidget::setCollapsed);
    connect(&settings, &VisualDeckStorageSettings::visualDeckStorageTagFilterBarHeightChanged, this,
            &VisualDeckStorageTagFilterWidget::setTagFilterBarHeight);

    updateObservedParent();
    retranslateUi();
    updateBarLayout();
}

void VisualDeckStorageTagFilterWidget::setAllTagsProvider(const std::function<QSet<QString>()> &provider)
{
    allTagsProvider = provider;
}

void VisualDeckStorageTagFilterWidget::retranslateUi()
{
    tagsLabel->setText(tr("Tags"));
    updateIcons();
    resizeHandle->setAccessibleName(tr("Resize tag filter bar"));
    resizeHandle->setToolTip(tr("Drag to resize the tag filter bar. Double-click to reset to automatic height."));
    updateFilterSummary();
}

bool VisualDeckStorageTagFilterWidget::isCollapsed() const
{
    return collapsed;
}

void VisualDeckStorageTagFilterWidget::setCollapsed(const bool value)
{
    collapsed = value;
    updateCollapseButton();
    updateBarLayout();
}

int VisualDeckStorageTagFilterWidget::tagFilterBarHeight() const
{
    return customBarHeight;
}

void VisualDeckStorageTagFilterWidget::setTagFilterBarHeight(const int height)
{
    customBarHeight = qMax(0, height);
    liveDragHeight = -1;
    updateBarLayout();
}

void VisualDeckStorageTagFilterWidget::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    refreshTags();
    updateBarLayout();
}

void VisualDeckStorageTagFilterWidget::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    updateBarLayout();
}

void VisualDeckStorageTagFilterWidget::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange) {
        updateIcons();
    }
}

bool VisualDeckStorageTagFilterWidget::event(QEvent *event)
{
    const bool result = QWidget::event(event);
    if (event->type() == QEvent::ParentChange) {
        updateObservedParent();
        updateBarLayout();
    }
    return result;
}

bool VisualDeckStorageTagFilterWidget::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == observedParent && event->type() == QEvent::Resize) {
        updateBarLayout();
    }
    return QWidget::eventFilter(watched, event);
}

void VisualDeckStorageTagFilterWidget::updateObservedParent()
{
    QWidget *newParent = parentWidget();
    if (newParent == observedParent) {
        return;
    }
    if (observedParent != nullptr) {
        observedParent->removeEventFilter(this);
    }
    observedParent = newParent;
    if (observedParent != nullptr) {
        observedParent->installEventFilter(this);
    }
}

void VisualDeckStorageTagFilterWidget::updateIcons()
{
    filterIconLabel->setPixmap(
        loadThemedIcon(QStringLiteral("icons/filter"), IconTint::quiet()).pixmap(QSize(kIconSize, kIconSize)));
    updateCollapseButton();
}

void VisualDeckStorageTagFilterWidget::updateCollapseButton()
{
    collapseButton->setIcon(loadThemedIcon(collapsed ? QStringLiteral("icons/dropdown_collapsed")
                                                     : QStringLiteral("icons/dropdown_expanded")));
    const QString actionText = collapsed ? tr("Expand tag filter bar") : tr("Collapse tag filter bar");
    collapseButton->setToolTip(actionText);
    collapseButton->setAccessibleName(actionText);
}

void VisualDeckStorageTagFilterWidget::updateFilterSummary()
{
    const int activeCount = selectedTags().size() + excludedTags().size();
    filterSummaryLabel->setVisible(activeCount > 0);
    filterSummaryLabel->setText(activeCount > 0 ? tr("%n active filter(s)", "", activeCount) : QString());
}

void VisualDeckStorageTagFilterWidget::updateBarLayout()
{
    if (updatingBarLayout) {
        return;
    }
    updatingBarLayout = true;
    bodyContainer->setVisible(!collapsed);
    if (!collapsed) {
        const int chipHeight = effectiveChipHeight();
        flowWidget->setFixedHeight(chipHeight);
        bodyContainer->setFixedHeight(chipHeight + kHandleHeight);
        setFixedHeight(kHeaderHeight + chipHeight + kHandleHeight);
    } else {
        setFixedHeight(kHeaderHeight);
    }
    updatingBarLayout = false;
}

int VisualDeckStorageTagFilterWidget::rowHeight() const
{
    int height = kMinRowHeight;
    const auto chips = findChildren<DeckPreviewTagDisplayWidget *>();
    for (DeckPreviewTagDisplayWidget *chip : chips) {
        height = qMax(height, chip->sizeHint().height());
    }
    return height;
}

int VisualDeckStorageTagFilterWidget::maxBarHeight() const
{
    const int row = rowHeight();
    const int fiveRows = row * kMaxRows;
    const QWidget *container = parentWidget();
    const int available = container != nullptr ? container->height() : 0;
    const int fortyPercent = available > 0 ? available * 2 / 5 : row;
    return qMax(row, qMin(fiveRows, fortyPercent));
}

int VisualDeckStorageTagFilterWidget::autoChipHeight() const
{
    QWidget *flowHost = flowWidget->scrollArea != nullptr ? flowWidget->scrollArea->widget() : flowWidget;
    if (flowHost == nullptr || flowHost->layout() == nullptr) {
        return rowHeight();
    }
    const int availableWidth =
        flowWidget->scrollArea != nullptr ? flowWidget->scrollArea->viewport()->width() : flowWidget->width();
    QLayout *flowLayout = flowHost->layout();
    int height;
    if (availableWidth > 0 && flowLayout->hasHeightForWidth()) {
        height = flowLayout->totalHeightForWidth(availableWidth);
    } else {
        height = flowLayout->sizeHint().height();
    }
    return qMax(rowHeight(), height);
}

int VisualDeckStorageTagFilterWidget::effectiveChipHeight() const
{
    const int minimum = rowHeight();
    const int maximum = maxBarHeight();
    int height;
    if (liveDragHeight >= 0) {
        height = liveDragHeight;
    } else if (customBarHeight > 0) {
        height = customBarHeight;
    } else {
        height = autoChipHeight();
    }
    return qBound(minimum, height, maximum);
}

void VisualDeckStorageTagFilterWidget::handleResizeStep(const int delta)
{
    const int target = qBound(rowHeight(), effectiveChipHeight() + delta, maxBarHeight());
    SettingsCache::instance().visualDeckStorage().setVisualDeckStorageTagFilterBarHeight(target);
}

void VisualDeckStorageTagFilterWidget::resetBarHeight()
{
    liveDragHeight = -1;
    SettingsCache::instance().visualDeckStorage().setVisualDeckStorageTagFilterBarHeight(0);
}

void VisualDeckStorageTagFilterWidget::refreshTags()
{
    const QSet<QString> allTags = allTagsProvider ? allTagsProvider() : QSet<QString>();

    // Existing chips survive if their tag is still part of the deck set, or if the chip
    // is currently selected/excluded. Everything else is dropped. Dropped chips must NOT
    // be re-added to the layout afterwards: they are reparented to nullptr and scheduled
    // for a deferred delete (QWidget::setParent(nullptr) also hides them), and the flow
    // layout would keep a dangling reference to them once the deletion runs on the next
    // event-loop cycle.
    QList<DeckPreviewTagDisplayWidget *> chips;
    for (DeckPreviewTagDisplayWidget *tagWidget : findChildren<DeckPreviewTagDisplayWidget *>()) {
        if (tagWidget->getState() != TagState::NotSelected || allTags.contains(tagWidget->getTagName())) {
            chips.append(tagWidget);
        } else {
            flowWidget->removeWidget(tagWidget);
            tagWidget->setParent(nullptr);
            tagWidget->deleteLater();
        }
    }

    // Add chips for tags that are not shown yet.
    QSet<QString> existingTags;
    for (DeckPreviewTagDisplayWidget *tagWidget : chips) {
        existingTags.insert(tagWidget->getTagName());
    }
    for (const QString &tag : allTags) {
        if (!existingTags.contains(tag)) {
            auto *newTagWidget = new DeckPreviewTagDisplayWidget(this, tag);
            connect(newTagWidget, &DeckPreviewTagDisplayWidget::tagClicked, this,
                    &VisualDeckStorageTagFilterWidget::filterChanged);
            flowWidget->addWidget(newTagWidget);
            chips.append(newTagWidget);
        }
    }

    // Sort, but skip the full remove/re-add when the order already matches the layout.
    // FlowWidget inherits QLayout::removeWidget's linear scan, so rebuilding an unchanged
    // order would be quadratic plus a full relayout on every chip click and load batch.
    std::sort(chips.begin(), chips.end(), [](DeckPreviewTagDisplayWidget *a, DeckPreviewTagDisplayWidget *b) {
        const QString aName = a->getTagName();
        const QString bName = b->getTagName();
        const int compared = aName.compare(bName, Qt::CaseInsensitive);
        return compared != 0 ? compared < 0 : aName < bName;
    });
    updateFilterSummary();
    if (chips == currentChipOrder) {
        updateBarLayout();
        return;
    }
    for (DeckPreviewTagDisplayWidget *tagWidget : chips) {
        flowWidget->removeWidget(tagWidget);
    }
    for (DeckPreviewTagDisplayWidget *tagWidget : chips) {
        flowWidget->addWidget(tagWidget);
    }
    currentChipOrder = chips;
    updateBarLayout();
}

QStringList VisualDeckStorageTagFilterWidget::selectedTags() const
{
    QStringList selected;
    for (DeckPreviewTagDisplayWidget *tagWidget : findChildren<DeckPreviewTagDisplayWidget *>()) {
        if (tagWidget->getState() == TagState::Selected) {
            selected.append(tagWidget->getTagName());
        }
    }
    return selected;
}

QStringList VisualDeckStorageTagFilterWidget::excludedTags() const
{
    QStringList excluded;
    for (DeckPreviewTagDisplayWidget *tagWidget : findChildren<DeckPreviewTagDisplayWidget *>()) {
        if (tagWidget->getState() == TagState::Excluded) {
            excluded.append(tagWidget->getTagName());
        }
    }
    return excluded;
}

QStringList VisualDeckStorageTagFilterWidget::getAllKnownTags() const
{
    QStringList allTags;

    for (DeckPreviewTagDisplayWidget *tagWidget : findChildren<DeckPreviewTagDisplayWidget *>()) {
        allTags.append(tagWidget->getTagName());
    }

    // Remove duplicates by calling 'removeDuplicates'
    allTags.removeDuplicates();

    return allTags;
}
