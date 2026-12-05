#include "segmented_choice_widget.h"

#include <QAbstractButton>
#include <QButtonGroup>
#include <QEnterEvent>
#include <QEvent>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QStyle>
#include <QStyleOptionFocusRect>
#include <QToolButton>

namespace
{
constexpr int TRACK_RADIUS = 4;
constexpr int SEGMENT_HEIGHT = 30;
constexpr int SEGMENT_WIDTH = 34;
constexpr int ICON_SIZE = 16;
constexpr qreal HOVER_ALPHA = 0.18;
constexpr qreal PRESSED_ALPHA = 0.30;
} // namespace

/**
 * @brief One segment of the track: a checkable tool button that paints itself.
 *
 * Painting here rather than letting QToolButton draw keeps the widget free of a
 * stylesheet and stops the active Qt style's own button frame from fighting the
 * sunken bevel the selection needs.
 */
class SegmentButton : public QToolButton
{
public:
    SegmentButton(SegmentedChoiceWidget *owner, QWidget *parent) : QToolButton(parent), owner(owner)
    {
        setCheckable(true);
        setToolButtonStyle(Qt::ToolButtonIconOnly);
        setIconSize(QSize(ICON_SIZE, ICON_SIZE));
        setCursor(Qt::PointingHandCursor);
        setFixedSize(SEGMENT_WIDTH, SEGMENT_HEIGHT);
        setFocusPolicy(Qt::NoFocus);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);

        const QRectF box = QRectF(rect()).adjusted(1.0, 1.0, -1.0, -1.0);
        const QPalette pal = palette();

        if (isChecked()) {
            painter.setPen(Qt::NoPen);
            painter.setBrush(pal.color(QPalette::Button));
            painter.drawRoundedRect(box, TRACK_RADIUS - 1.0, TRACK_RADIUS - 1.0);
        } else if (isDown()) {
            QColor tint = pal.color(QPalette::Highlight);
            tint.setAlphaF(PRESSED_ALPHA);
            painter.setPen(Qt::NoPen);
            painter.setBrush(tint);
            painter.drawRoundedRect(box, TRACK_RADIUS - 1.0, TRACK_RADIUS - 1.0);
        } else if (underMouse()) {
            QColor tint = pal.color(QPalette::Highlight);
            tint.setAlphaF(HOVER_ALPHA);
            painter.setPen(Qt::NoPen);
            painter.setBrush(tint);
            painter.drawRoundedRect(box, TRACK_RADIUS - 1.0, TRACK_RADIUS - 1.0);
        }

        if (isChecked()) {
            // Sunken bevel: the shadow sits on the top and left edges, the light
            // on the bottom and right, so the current segment reads as pressed
            // into the track rather than merely tinted.
            painter.setBrush(Qt::NoBrush);
            painter.setPen(pal.color(QPalette::Dark));
            painter.drawLine(box.topLeft(), box.topRight());
            painter.drawLine(box.topLeft(), box.bottomLeft());
            painter.setPen(pal.color(QPalette::Light));
            painter.drawLine(box.bottomLeft(), box.bottomRight());
            painter.drawLine(box.topRight(), box.bottomRight());
        }

        QRect iconRect(QPoint(0, 0), iconSize());
        iconRect.moveCenter(rect().center());
        icon().paint(&painter, iconRect, Qt::AlignCenter, isEnabled() ? QIcon::Normal : QIcon::Disabled,
                     isChecked() ? QIcon::On : QIcon::Off);

        if (hasFocus()) {
            QStyleOptionFocusRect option;
            option.initFrom(this);
            option.rect = rect().adjusted(3, 3, -3, -3);
            style()->drawPrimitive(QStyle::PE_FrameFocusRect, &option, &painter, this);
        }
    }

    void keyPressEvent(QKeyEvent *event) override
    {
        switch (event->key()) {
            case Qt::Key_Left:
            case Qt::Key_Up:
                owner->moveSelection(-1);
                return;
            case Qt::Key_Right:
            case Qt::Key_Down:
                owner->moveSelection(1);
                return;
            case Qt::Key_Space:
            case Qt::Key_Return:
            case Qt::Key_Enter:
                // Re-activating the current segment must not re-apply the setting.
                if (isChecked()) {
                    return;
                }
                break;
            default:
                break;
        }
        QToolButton::keyPressEvent(event);
    }

    void enterEvent(QEnterEvent *) override
    {
        update();
    }

    void leaveEvent(QEvent *) override
    {
        update();
    }

    void mousePressEvent(QMouseEvent *event) override
    {
        QToolButton::mousePressEvent(event);
        update();
    }

    void mouseReleaseEvent(QMouseEvent *event) override
    {
        QToolButton::mouseReleaseEvent(event);
        update();
    }

private:
    SegmentedChoiceWidget *owner;
};

SegmentedChoiceWidget::SegmentedChoiceWidget(QWidget *parent) : QWidget(parent)
{
    segmentLayout = new QHBoxLayout(this);
    segmentLayout->setContentsMargins(0, 0, 0, 0);
    segmentLayout->setSpacing(0);

    group = new QButtonGroup(this);
    group->setExclusive(true);

    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    // Focus lives on the current segment; the track itself is never a Tab stop.
    setFocusPolicy(Qt::NoFocus);
}

void SegmentedChoiceWidget::addSegment(const QString &id, const QIcon &icon, const QString &tooltip)
{
    auto *button = new SegmentButton(this, this);
    button->setIcon(icon);
    button->setObjectName(objectName() + id);
    button->setToolTip(tooltip);
    button->setAccessibleName(tooltip);

    group->addButton(button);
    segmentLayout->insertWidget(segments.size(), button);

    const int index = segments.size();
    segments.append({id, button});

    connect(button, &QToolButton::toggled, this, [this, index](bool checked) {
        if (checked) {
            select(index, true);
        }
    });

    if (current < 0) {
        select(0, false);
    }

    updateGeometry();
}

void SegmentedChoiceWidget::setSegmentTooltip(const QString &id, const QString &text)
{
    if (SegmentButton *button = buttonForId(id)) {
        button->setToolTip(text);
        button->setAccessibleName(text);
    }
}

QString SegmentedChoiceWidget::currentId() const
{
    if (current < 0 || current >= segments.size()) {
        return {};
    }
    return segments[current].id;
}

bool SegmentedChoiceWidget::setCurrentId(const QString &id)
{
    for (int i = 0; i < segments.size(); ++i) {
        if (segments[i].id == id) {
            select(i, false);
            return true;
        }
    }
    return false;
}

SegmentButton *SegmentedChoiceWidget::buttonForId(const QString &id) const
{
    for (const Segment &segment : segments) {
        if (segment.id == id) {
            return segment.button;
        }
    }
    return nullptr;
}

void SegmentedChoiceWidget::select(int index, bool emitSignal)
{
    if (index < 0 || index >= segments.size()) {
        return;
    }

    const bool changed = index != current;
    current = index;

    for (int i = 0; i < segments.size(); ++i) {
        Segment &segment = segments[i];
        const bool isCurrent = i == index;
        segment.button->setChecked(isCurrent);
        // Tab lands on the current segment only; the rest stay clickable but
        // out of the tab chain, so the control is one stop, not three.
        segment.button->setFocusPolicy(isCurrent ? Qt::TabFocus : Qt::ClickFocus);
    }

    setFocusProxy(segments[index].button);
    update();

    if (changed && emitSignal) {
        emit currentChanged(segments[index].id);
    }
}

void SegmentedChoiceWidget::moveSelection(int delta)
{
    if (segments.isEmpty()) {
        return;
    }
    const int count = segments.size();
    const int start = current < 0 ? 0 : current;
    select(((start + delta) % count + count) % count, true);
    segments[current].button->setFocus(Qt::OtherFocusReason);
}

void SegmentedChoiceWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QPalette pal = palette();
    const QRectF track = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    painter.setPen(pal.color(QPalette::Mid));
    painter.setBrush(pal.color(QPalette::Button));
    painter.drawRoundedRect(track, TRACK_RADIUS, TRACK_RADIUS);

    // One hairline between neighbours, so the control reads as a single track
    // divided into three slots rather than three floating buttons.
    painter.setBrush(Qt::NoBrush);
    painter.setPen(pal.color(QPalette::Mid));
    for (int i = 1; i < segments.size(); ++i) {
        const int x = segments[i].button->geometry().left();
        painter.drawLine(QPointF(x, 1.5), QPointF(x, height() - 1.5));
    }
}

void SegmentedChoiceWidget::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);

    if (event->type() == QEvent::PaletteChange || event->type() == QEvent::StyleChange ||
        event->type() == QEvent::EnabledChange) {
        for (const Segment &segment : segments) {
            segment.button->update();
        }
        update();
    }
}
