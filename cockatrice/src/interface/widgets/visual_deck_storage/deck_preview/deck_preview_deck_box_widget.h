/**
 * @file deck_preview_deck_box_widget.h
 * @ingroup VisualDeckPreviewWidgets
 * @brief One deck in the Visual Deck Storage, rendered as a deck box.
 */

#ifndef DECK_PREVIEW_DECK_BOX_WIDGET_H
#define DECK_PREVIEW_DECK_BOX_WIDGET_H

#include <QColor>
#include <QFont>
#include <QRect>
#include <QSet>
#include <QSize>
#include <QString>
#include <QStringList>
#include <QWidget>
#include <qtmetamacros.h>

class DeckPreviewCardPictureWidget;
class QEvent;
class QKeyEvent;
class QMouseEvent;
class QPaintEvent;
class QPainter;
class QResizeEvent;
class RaiseOnHover;

/**
 * @brief A deck as a box: a painted body with the deck name and card count on a
 * lid band, the deck's colour identity as a slanted mana band under them, and the
 * banner card art inset as a window.
 *
 * The box keeps the footprint the card-size slider gives a card picture, so the
 * grid does not grow: the artwork shrinks into the window instead. Every colour
 * comes from the palette or the theme app colours, so a theme can recolor the box
 * without touching this code.
 *
 * The box owns the hover lift for the whole surface. The picture inside it is a
 * passive render target that never raises on its own, otherwise the artwork would
 * slide up under the lid.
 *
 * @ref Style::Banner is the pre-box presentation: the artwork fills the tile and
 * the name is painted over it. The style is a presentation choice, so the class
 * keeps both looks in one widget and one footprint rather than duplicating the
 * click, keyboard and focus handling in a second tile class.
 */
class DeckPreviewDeckBoxWidget final : public QWidget
{
    Q_OBJECT

public:
    explicit DeckPreviewDeckBoxWidget(QWidget *parent = nullptr);

    /** @brief The banner card artwork displayed in the box window. */
    [[nodiscard]] DeckPreviewCardPictureWidget *cardPicture() const
    {
        return picture;
    }

    /** @brief The deck name: on the lid, or over the artwork in the banner style. Elided when it does not fit. */
    void setDeckName(const QString &name);

    /**
     * @brief The card count shown on the lid; @p count < 0 hides it (deck still loading).
     *
     * The banner style has no lid, so the count is announced to assistive technology
     * only.
     */
    void setCardCount(int count);

    /**
     * @brief The deck's colour identity, shown as a mana strip under the name.
     *
     * The string follows the model's format: WUBRG letters in WUBRG order. The strip
     * draws all five colours dimmed when the setting asks for unused identities, and
     * only the deck's colours at full strength otherwise.
     */
    void setColorIdentity(const QString &identity);

    /**
     * @brief Gives the mana strip a row of its own, or takes that row back.
     *
     * The lid only grows while the box style draws the strip, so turning the colour
     * identity setting off restores the single-row lid and its larger artwork window.
     * The banner style has no lid, so its owner keeps the standalone identity row.
     */
    void setColorIdentityVisible(bool visible);

    void setSelected(bool selected);
    [[nodiscard]] bool isSelected() const
    {
        return selected;
    }

    /**
     * @brief How the tile is drawn.
     *
     * The box keeps the card-size footprint in both styles, so switching never
     * reflows the grid.
     */
    enum class Style
    {
        Box,    ///< Painted body and lid, with the artwork inset in a window.
        Banner, ///< The banner card fills the tile, with the name over the art.
    };

    void setStyle(Style style);
    [[nodiscard]] Style style() const
    {
        return tileStyle;
    }

    /** @brief Enables or disables the hover lift. */
    void setRaiseOnEnterEnabled(bool enabled);

    /**
     * @brief Sizes the box like a card picture at @p scale, so the grid geometry is
     * unchanged by the box chrome.
     */
    void setScaleFactor(int scale);
    [[nodiscard]] QSize sizeHint() const override;

signals:
    /**
     * @brief A left click anywhere on the box.
     *
     * The lid and the body margins are part of the click surface, so selecting a
     * deck does not depend on hitting the artwork.
     */
    void clicked();

    /** @brief A left double click anywhere on the box. */
    void doubleClicked();

    /** @brief A right click anywhere on the box; the owner pops the deck menu. */
    void contextMenuRequested();

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    [[nodiscard]] int lidHeight() const;
    [[nodiscard]] int sideInset() const;
    [[nodiscard]] int lidGap() const;
    [[nodiscard]] int bottomInset() const;
    [[nodiscard]] qreal cornerRadius() const;

    /** @brief The height of the name-and-count row, the lid's first band. */
    [[nodiscard]] int nameRowHeight() const;
    /** @brief The inset the name and the count share from the body edge. */
    [[nodiscard]] int lidPadding() const;
    /** @brief The thickness of the mana band, which is also the height of one segment. */
    [[nodiscard]] int manaBandHeight() const;

    /**
     * @brief Recomputes the paint-time inputs of the mana band.
     *
     * The identity parse and the two settings reads happen here, not in paintEvent:
     * a tile repaints on hover and on resize, and every settings read constructs a
     * QSettings. The band then only reads the cached list, set and opacity.
     */
    void refreshManaCache();

    /**
     * @brief Paints the mana band under the name: one continuous strip of colour
     * segments, each with the mana icon centred on its own colour.
     *
     * Unused segments are faded by the cached opacity, and only drawn at all when the
     * draw-unused-identities setting is on.
     */
    void paintManaBand(QPainter &painter, const QPainterPath &bodyPath) const;

    /** @brief The area left for the window once the lid and the body margins are taken. */
    [[nodiscard]] QRect windowArea() const;

    /**
     * @brief The artwork rect: the largest card-aspect rect inside the window area,
     * so the pixmap fills it, or the whole tile inset by the cue gutter in
     * @ref Style::Banner.
     */
    [[nodiscard]] QRect artRect() const;

    void layoutPicture();

    /**
     * @brief Rebuilds the accessible description from the deck name's companions:
     * the selected state, the card count and the colour identity.
     *
     * The lid shows all three as pixels only, so a screen reader needs them spelled out.
     */
    void updateAccessibleDescription();

    [[nodiscard]] QFont nameFont() const;
    [[nodiscard]] QColor countColor() const;

    DeckPreviewCardPictureWidget *picture;
    RaiseOnHover *raiseOnHover;
    QString deckName;
    QString colorIdentity;
    int cardCount = -1;
    int scaleFactor = 100;
    Style tileStyle = Style::Box;
    bool selected = false;
    bool colorIdentityVisible = false;

    /**
     * @brief The deck's parsed identity, in WUBRG order, shared by the band and the
     * description.
     */
    QStringList identityColors;
    /**
     * @brief The colours the band draws, in WUBRG order. Empty while the band is
     * hidden.
     */
    QStringList manaBandSymbols;
    /**
     * @brief The colours the deck actually has, for the unused-segment opacity.
     */
    QSet<QString> usedManaSymbols;
    /**
     * @brief The opacity of an unused segment, cached from the setting.
     */
    qreal unusedManaOpacity = 1.0;
};

#endif // DECK_PREVIEW_DECK_BOX_WIDGET_H
