/**
 * @file visual_deck_storage_toggle_button.h
 * @ingroup VisualDeckStorageWidgets
 * @brief Checkable tool button for the Visual Deck Storage toolbar.
 *
 * The checked state is painted from the palette highlight rather than shipping a
 * second "on" icon asset.
 */

#ifndef VISUAL_DECK_STORAGE_TOGGLE_BUTTON_H
#define VISUAL_DECK_STORAGE_TOGGLE_BUTTON_H

#include <QColor>
#include <QPainter>
#include <QPalette>
#include <QPen>
#include <QRectF>
#include <QToolButton>

class VisualDeckStorageToggleButton final : public QToolButton
{
public:
    using QToolButton::QToolButton;

protected:
    void paintEvent(QPaintEvent *event) override
    {
        QToolButton::paintEvent(event);
        if (!isChecked()) {
            return;
        }
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        QColor fill = palette().color(QPalette::Highlight);
        fill.setAlpha(48);
        painter.setPen(QPen(palette().color(QPalette::Highlight), 1));
        painter.setBrush(fill);
        painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 4, 4);
    }
};

#endif // VISUAL_DECK_STORAGE_TOGGLE_BUTTON_H
