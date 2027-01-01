#ifndef COCKATRICE_COLOR_BUTTON_H
#define COCKATRICE_COLOR_BUTTON_H

#include <QColor>
#include <QToolButton>
#include <qtmetamacros.h>

class QWidget;

class ColorButton : public QToolButton
{
    Q_OBJECT
public:
    /**
     * @param parent     Parent widget.
     * @param allowAlpha When true the color dialog offers alpha and the swatch
     *                   previews transparency; when false the stored color is opaque.
     */
    explicit ColorButton(QWidget *parent = nullptr, bool allowAlpha = true);

    QColor getColor() const
    {
        return color;
    }
    void setColor(const QColor &c);

signals:
    void colorChanged(const QColor &color);

private slots:
    void pickColor();

private:
    void updateSwatch();
    QColor color;
    bool allowAlpha;
};

#endif // COCKATRICE_COLOR_BUTTON_H