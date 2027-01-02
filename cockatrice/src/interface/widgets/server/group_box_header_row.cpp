#include "group_box_header_row.h"

#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QMargins>
#include <QResizeEvent>
#include <QSizePolicy>

namespace
{
constexpr int HeaderSpacing = 8;
constexpr int HeaderBottomMargin = 4;
constexpr int HeaderContentHeight = 28;
} // namespace

GroupBoxHeaderRow::GroupBoxHeaderRow(QWidget *parent) : QWidget(parent)
{
    titleLabel = new QLabel(this);
    titleLabel->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    titleLabel->setMinimumWidth(0);

    headerLayout = new QHBoxLayout(this);
    headerLayout->setContentsMargins(0, 0, 0, HeaderBottomMargin);
    headerLayout->setSpacing(HeaderSpacing);
    headerLayout->addWidget(titleLabel, 0, Qt::AlignVCenter);
    headerLayout->addStretch(1);

    setFixedHeight(HeaderContentHeight + HeaderBottomMargin);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
}

void GroupBoxHeaderRow::setTitleText(const QString &text)
{
    titleLabel->setText(text);
    updateElision();
}

void GroupBoxHeaderRow::setTrailingWidget(QWidget *widget)
{
    if (trailingWidget == widget) {
        return;
    }
    if (trailingWidget) {
        trailingWidget->removeEventFilter(this);
        headerLayout->removeWidget(trailingWidget);
        trailingWidget->setParent(nullptr);
    }
    trailingWidget = widget;
    compactableTrailing = dynamic_cast<CompactableHeaderWidget *>(widget);
    if (widget) {
        // setParent() hides the widget; restore the visibility the caller had chosen.
        const bool wasHidden = widget->isHidden();
        widget->setParent(this);
        widget->installEventFilter(this);
        headerLayout->addWidget(widget, 0, Qt::AlignVCenter);
        if (!wasHidden) {
            widget->show();
        }
    }
    updateElision();
    updateGeometry();
}

void GroupBoxHeaderRow::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    updateElision();
}

bool GroupBoxHeaderRow::event(QEvent *event)
{
    if (event->type() == QEvent::LayoutRequest) {
        updateElision();
    }
    return QWidget::event(event);
}

bool GroupBoxHeaderRow::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == trailingWidget && (event->type() == QEvent::Show || event->type() == QEvent::Hide ||
                                      event->type() == QEvent::LayoutDirectionChange)) {
        updateElision();
    }
    return QWidget::eventFilter(watched, event);
}

void GroupBoxHeaderRow::updateElision()
{
    if (updatingElision) {
        return;
    }
    updatingElision = true;

    const QMargins margins = headerLayout->contentsMargins();
    const int available = qMax(0, width() - margins.left() - margins.right());
    const int spacing = headerLayout->spacing();
    const int titleWidth = titleLabel->sizeHint().width();

    bool showTitle = true;
    bool compactTrailing = false;
    if (trailingWidget && !trailingWidget->isHidden()) {
        if (compactableTrailing) {
            const int fullWidth = compactableTrailing->fullWidthHint();
            // With the title visible the layout has three items (title, stretch,
            // trailing), so two spacings; without it, one spacing before the
            // trailing widget.
            showTitle = available >= titleWidth + 2 * spacing + fullWidth;
            compactTrailing = available < spacing + fullWidth;
        } else {
            const int trailingWidth = trailingWidget->sizeHint().width();
            showTitle = available >= titleWidth + 2 * spacing + trailingWidth;
        }
    } else {
        showTitle = available >= titleWidth;
    }

    if (titleShown != showTitle) {
        titleShown = showTitle;
        titleLabel->setVisible(showTitle);
    }
    if (compactableTrailing && compactableTrailing->isCompact() != compactTrailing) {
        compactableTrailing->setCompact(compactTrailing);
    }

    updatingElision = false;
}
