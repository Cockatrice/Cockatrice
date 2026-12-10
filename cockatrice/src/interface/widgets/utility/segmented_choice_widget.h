#ifndef COCKATRICE_SEGMENTED_CHOICE_WIDGET_H
#define COCKATRICE_SEGMENTED_CHOICE_WIDGET_H

#include <QIcon>
#include <QList>
#include <QString>
#include <QWidget>
#include <qtmetamacros.h>

class QButtonGroup;
class QHBoxLayout;
class SegmentButton;

/**
 * @brief A row of icon-only toggle buttons that looks like the dialog's buttons.
 *
 * Exactly one segment is current. Each segment is a checkable QPushButton, so
 * the active Qt style draws its frame, hover and checked (pressed) state; the
 * result matches the surrounding buttons instead of carrying hand-painted
 * chrome. Icons should be `loadThemedIcon()` icons so they follow a palette
 * change.
 *
 * Segments are addressed by id (`Light`, `Dark`, `System`) and are named
 * `<objectName><id>` for playback, so set the widget's objectName before
 * calling addSegment().
 *
 * Keyboard: the control is one Tab stop that lands on the current segment,
 * Left/Right and Up/Down move the selection, and Space/Enter reaffirms the
 * current segment without emitting currentChanged() a second time.
 */
class SegmentedChoiceWidget : public QWidget
{
    Q_OBJECT
public:
    explicit SegmentedChoiceWidget(QWidget *parent = nullptr);

    void addSegment(const QString &id, const QIcon &icon, const QString &tooltip);

    /** Sets one segment's tooltip, and with it its accessible name. */
    void setSegmentTooltip(const QString &id, const QString &text);

    /** The current segment's id, or an empty string when no segment exists. */
    QString currentId() const;

    /** Makes the segment current without emitting currentChanged(). */
    bool setCurrentId(const QString &id);

signals:
    void currentChanged(const QString &id);

private:
    friend class SegmentButton;

    struct Segment
    {
        QString id;
        SegmentButton *button = nullptr;
    };

    SegmentButton *buttonForId(const QString &id) const;
    void select(int index, bool emitSignal);
    void moveSelection(int delta);

    QHBoxLayout *segmentLayout = nullptr;
    QButtonGroup *group = nullptr;
    QList<Segment> segments;
    int current = -1;
};

#endif // COCKATRICE_SEGMENTED_CHOICE_WIDGET_H
