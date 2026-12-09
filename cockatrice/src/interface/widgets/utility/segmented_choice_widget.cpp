#include "segmented_choice_widget.h"

#include <QButtonGroup>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QPushButton>

namespace
{
constexpr int SEGMENT_HEIGHT = 30;
constexpr int SEGMENT_WIDTH = 34;
constexpr int ICON_SIZE = 16;
constexpr int SEGMENT_SPACING = 2;
} // namespace

/**
 * @brief One segment of the row: a checkable push button drawn by the Qt style.
 *
 * The style owns the frame, fill and the pressed bevel of the checked state, so
 * a segment looks like every other button in the dialog and follows the active
 * Qt style and palette without a stylesheet or hand-painted chrome.
 */
class SegmentButton : public QPushButton
{
public:
    SegmentButton(SegmentedChoiceWidget *owner, QWidget *parent) : QPushButton(parent), owner(owner)
    {
        setCheckable(true);
        setAutoDefault(false);
        setDefault(false);
        setIconSize(QSize(ICON_SIZE, ICON_SIZE));
        setCursor(Qt::PointingHandCursor);
        setFixedSize(SEGMENT_WIDTH, SEGMENT_HEIGHT);
        setFocusPolicy(Qt::NoFocus);
    }

protected:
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
        QPushButton::keyPressEvent(event);
    }

private:
    SegmentedChoiceWidget *owner;
};

SegmentedChoiceWidget::SegmentedChoiceWidget(QWidget *parent) : QWidget(parent)
{
    segmentLayout = new QHBoxLayout(this);
    segmentLayout->setContentsMargins(0, 0, 0, 0);
    segmentLayout->setSpacing(SEGMENT_SPACING);

    group = new QButtonGroup(this);
    group->setExclusive(true);

    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    // Focus lives on the current segment; the row itself is never a Tab stop.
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

    connect(button, &QPushButton::toggled, this, [this, index](bool checked) {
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
