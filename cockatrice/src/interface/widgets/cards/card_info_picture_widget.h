/**
 * @file card_info_picture_widget.h
 * @ingroup CardWidgets
 */
//! \todo Document this file.

#ifndef CARD_INFO_PICTURE_H
#define CARD_INFO_PICTURE_H

#include <QLoggingCategory>
#include <QMouseEvent>
#include <QPixmap>
#include <QPoint>
#include <QWidget>
#include <libcockatrice/card/printing/exact_card.h>
#include <qtmetamacros.h>

class CardInfoPictureEnlargedWidget;
class QTimer;
class RaiseOnHover;

inline Q_LOGGING_CATEGORY(CardInfoPictureWidgetLog, "card_info_picture_widget");

class QMenu;

class CardInfoPictureWidget : public QWidget
{
    Q_OBJECT

public:
    /// Width of a card picture at 100 % scale, in pixels.
    static constexpr int BASE_WIDTH = 200;
    /// Height / width of a card picture.
    static constexpr qreal ASPECT_RATIO = 1.396;

    explicit CardInfoPictureWidget(QWidget *parent = nullptr,
                                   bool hoverToZoomEnabled = false,
                                   bool raiseOnEnter = false);
    ExactCard getCard()
    {
        return exactCard;
    }
    [[nodiscard]] QSize sizeHint() const override;
    /**
     * @brief Rect of the drawn artwork inside this widget.
     *
     * The pixmap is scaled with KeepAspectRatio and centred, and sideways-layout cards may be
     * rotated, so this is usually smaller than rect(). Callers that overlay the picture (rather
     * than the widget) must anchor on this. Falls back to rect() until the first paint.
     */
    [[nodiscard]] QRect artRect() const;
    /**
     * @brief Stretches the pixmap to fill the widget instead of keeping its aspect ratio.
     *
     * The hover panel sizes its picture widget to the board card's own 72:102 aspect and
     * fills it, so the panel picture matches the zoomed board card pixel for pixel and the
     * swap between them does not move the artwork.
     */
    void setStretchToFill(bool enabled);

    /**
     * @brief The size a card picture has at @p scaleFactor percent.
     * @param scaleFactor Percentage of BASE_WIDTH, as set by the card size slider.
     */
    [[nodiscard]] static QSize sizeForScaleFactor(int scaleFactor);

public slots:
    void setCard(const ExactCard &card);
    void setScaleFactor(int scale); // New slot for scaling
    void setHoverToZoomEnabled(bool enabled);
    void setRaiseOnEnterEnabled(bool enabled);
    void updatePixmap();

signals:
    void hoveredOnCard(const ExactCard &hoveredCard);
    void cardScaleFactorChanged(int _scale);
    void cardChanged(const ExactCard &card);
    void cardClicked(QMouseEvent *event, const ExactCard &card);
    /** @brief Emitted when the drawn artwork rect changes (size, scale factor, rotation, card). */
    void artRectChanged();

protected:
    void resizeEvent(QResizeEvent *event) override;
    void paintEvent(QPaintEvent *) override;
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void moveEvent(QMoveEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void hideEvent(QHideEvent *event) override;
    void loadPixmap();
    [[nodiscard]] const QPixmap &getResizedPixmap() const
    {
        return resizedPixmap;
    }
    void showEnlargedPixmap();
    void destroyEnlargedPixmapWidget();

private:
    ExactCard exactCard;
    double scaleFactor = 100;
    QPixmap resizedPixmap;
    bool pixmapDirty;
    /// Last drawn artwork rect, in widget coordinates; empty until the first paint.
    QRect artRectCache;
    /// Fill the widget with the pixmap (ignoring its aspect ratio) instead of letterboxing.
    bool stretchToFill = false;
    bool hoverToZoomEnabled;

    CardInfoPictureEnlargedWidget *enlargedPixmapWidget = nullptr;

    QTimer *hoverTimer;
    RaiseOnHover *raiseOnHover = nullptr;

    QMenu *createRightClickMenu();
    QMenu *createViewRelatedCardsMenu();
    QMenu *createAddToOpenDeckMenu();
};

#endif
