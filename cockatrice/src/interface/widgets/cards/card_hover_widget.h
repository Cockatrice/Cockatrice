/**
 * @file card_hover_widget.h
 * @ingroup CardWidgets
 * @brief Hover popup: zoomed picture plus a vertical icon nav strip beside stacked action pages.
 *
 * The board card smooth-zooms first; this panel then swaps in over it with oracle
 * text and every right-click action, grouped by topic.
 */

#ifndef CARDHOVERWIDGET_H
#define CARDHOVERWIDGET_H

#include <QCursor>
#include <QFrame>
#include <QPointer>
#include <QRect>
#include <QSize>
#include <QTransform>
#include <functional>
#include <libcockatrice/card/printing/exact_card.h>

class CardInfoPictureWidget;
class CardInfoTextWidget;
class CardItem;
class CardState;
class PlayerGraphicsItem;
class QVBoxLayout;
class QHBoxLayout;
class QPushButton;
class QToolButton;
class QButtonGroup;
class QStackedWidget;
class QIcon;
class QLabel;
class QLineEdit;
class QEnterEvent;
class QHideEvent;
class QPropertyAnimation;
class QResizeEvent;
class QTimer;
class QMouseEvent;
class QWheelEvent;

class CardHoverWidget : public QFrame
{
    Q_OBJECT
    Q_PROPERTY(bool flyout READ isFlyout)
    Q_PROPERTY(bool morphing READ isMorphing)
    Q_PROPERTY(bool flyoutAnchorBottom READ isFlyoutAnchorBottom)

public:
    explicit CardHoverWidget(QWidget *parent = nullptr);

    void setCard(CardItem *card, PlayerGraphicsItem *player);
    void clearCard();
    bool hasCard() const;
    CardItem *getCardItem() const
    {
        return currentCard;
    }

    void positionNextTo(const QRectF &cardSceneRect, const QTransform &viewportTransform, const QWidget *viewport);

    /**
     * @brief Switches between the compact fly-out and the expanded panel.
     *
     * In fly-out mode the board card stays as it is and the panel draws only the
     * tab strip and the action pages beside it; expanded it adds the picture at
     * getHoverZoomCardWidth() in place of the zoomed card.
     */
    void setFlyout(bool flyout);
    bool isFlyout() const
    {
        return flyoutMode;
    }
    /** @brief True when the compact fly-out's bottom edge is the anchored vertical edge. */
    bool isFlyoutAnchorBottom() const
    {
        return flyoutAnchorBottom;
    }
    /**
     * @brief True when the compact fly-out hangs off the card's right edge.
     *
     * The outer corner of the fly-out (top-right when top-anchored, bottom-right when
     * bottom-anchored) is held fixed while the panel expands, and the board card zooms
     * out of the edge next to the panel (its right edge here, its left edge when the
     * fly-out flipped to the card's left).
     */
    bool isFlyoutOnRight() const
    {
        return flyoutOnRight;
    }
    /**
     * @brief Starts the fly-out → expanded transition.
     *
     * Captures the compact geometry and lays out the expanded target with the fly-out's
     * anchored corner held fixed, while leaving the panel on screen in its compact
     * layout. Returns the expanded picture rect in global coordinates: the scene rect
     * the board card zooms to fill behind the stationary panel.
     */
    QRect beginExpandTransition();
    /**
     * @brief Swaps the compact fly-out for the expanded panel around the zoomed card.
     *
     * Runs once the board card's zoom has landed on the picture slot. The panel's outer
     * edge, nav strip and action page do not move; the picture and its name/P-T overlays
     * appear in the slot now occupied by the card, and the board card fades out beneath.
     */
    void revealExpanded();
    /** @brief Folds the expanded panel back into the compact fly-out, anchored edge fixed. */
    void foldToFlyout();
    bool isMorphing() const
    {
        return morphing;
    }

    void showAnimated();
    void hideAnimated();

    /** @brief True while the panel is fading out towards a hide. */
    bool isClosing() const;

    /** @brief Refreshes the PT, counter, and annotation labels from the current card. */
    void refreshDisplay();

    bool isMouseOverWidget() const
    {
        return rect().contains(mapFromGlobal(QCursor::pos()));
    }

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;
    void changeEvent(QEvent *event) override;
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void hideEvent(QHideEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

signals:
    void hoverEntered();
    void hoverLeft();
    /** @brief Right-click/wheel on the panel asks the scene to blow it up or fold it back. */
    void sizeToggleRequested();
    /** @brief Asks the scene to dismiss the panel before a modal dialog opens. */
    void dismissRequested();
    /** @brief Emitted when the expanded panel is revealed with the picture in place. */
    void expandedRevealed();

private slots:
    void onCardChanged();
    void onCardDestroyed();
    void applyThemeStyle();

private:
    QPointer<CardItem> currentCard;
    QPointer<PlayerGraphicsItem> currentPlayer;
    ExactCard shownCard;

    // Which side of the card the panel ended up on (drives the image-adjacent layout flip)
    bool popupOnRight = true;
    // Compact fly-out (no panel picture; the board card stays visible) vs the full panel
    bool flyoutMode = false;
    // Picture width in pixels while the picture is shown (the configured full width)
    int imageWidth = 0;
    // Last placement inputs, so the panel can re-place itself when its size changes
    QRectF lastCardSceneRect;
    QTransform lastViewportTransform;
    QPointer<const QWidget> lastViewport;

    // Compact fly-out geometry and vertical anchor edge kept across the expand transition
    QRect flyoutGeometry;
    bool flyoutGeometryValid = false;
    bool flyoutAnchorBottom = false;
    bool flyoutOnRight = true;
    // Expanded target geometry computed before the card zoom, and the picture slot
    QRect expandedTargetGeometry;
    bool expandedTargetValid = false;
    // True while the picture/overlays may be shown; false while the card zoom is in flight
    bool pictureRevealed = true;
    // True while the fly-out → expanded transition waits for the board card zoom to land
    bool morphing = false;

    // Viewport area the panel covered at its last placement; used to repaint what the
    // overlay window uncovers when it moves or hides.
    QRect lastViewportRect;

    // Coalesces rapid state-change bursts into a single refresh
    QTimer *refreshTimer;

    // Card image area (kept on the card-adjacent side) with overlaid controls
    QHBoxLayout *mainLayout;
    QWidget *imageContainer;
    CardInfoPictureWidget *pic;

    // Name bar overlay (top of card image)
    QWidget *nameBarOverlay;
    QLabel *nameLabel;
    QLineEdit *nameEdit;
    QLabel *annotationLabel;

    // P/T overlay (bottom-right of card image): a compact value pill at rest that
    // lifts its control rows out of itself while the P/T area is hovered.
    QWidget *ptOverlay;
    QWidget *ptControls;
    QLabel *ptPillLabel;
    bool ptExpanded = false;
    QSize ptCompactSize;
    QSize ptFullSize;
    QLabel *ptPowerLabel;
    QLabel *ptToughLabel;
    QPushButton *btnIncP;
    QPushButton *btnDecP;
    QPushButton *btnIncT;
    QPushButton *btnDecT;
    QPushButton *btnSetPT;
    QPushButton *btnResetPT;

    // Vertical icon nav strip plus stacked content pages (no nested tab bars)
    QWidget *sideBar;
    QToolButton *navInfoBtn;
    QToolButton *navMainBtn;
    QToolButton *navMoveBtn;
    QToolButton *navCounterBtn;
    QToolButton *navTokenBtn;
    QButtonGroup *navGroup;

    QStackedWidget *contentStack;
    QWidget *infoPage;
    QWidget *mainPage;
    QWidget *movePage;
    QWidget *counterPage;
    QWidget *tokenPage;
    QVBoxLayout *infoPageLayout;
    QVBoxLayout *mainPageLayout;
    QVBoxLayout *movePageLayout;
    QVBoxLayout *counterPageLayout;
    QVBoxLayout *tokenPageLayout;
    CardInfoTextWidget *text;

    // Window fade (sole reveal animation: per-layer opacity effects flashed black
    // on scroll areas, so the whole panel fades as one)
    QPropertyAnimation *fadeIn;
    QPropertyAnimation *fadeOut;

    void createImageArea();
    void createNameBarOverlay();
    void createPTOverlay();
    void createNavBar();
    void resizePicture(int width);
    void applyPlacement();
    /** @brief Lays out the compact fly-out and returns its geometry; updates its anchors. */
    QRect computeFlyoutGeometry();
    /**
     * @brief Lays out the expanded panel and returns its geometry.
     *
     * @param fromFlyoutTransition Keep the compact fly-out's anchored vertical edge.
     * @param outPictureGlobal     Receives the picture slot in global coordinates.
     */
    QRect computeExpandedGeometry(bool fromFlyoutTransition, QRect *outPictureGlobal);
    /** @brief Pins the action pane to the compact fly-out width and direction. */
    void applyCompactContentWidth();
    QToolButton *createNavButton(const QString &title, const QIcon &icon, int pageIndex);
    void createContentStack();
    QWidget *makeStackPage(QVBoxLayout *&layout);
    void showPage(int index);

    /**
     * @brief Dismisses the panel, then runs an action that opens a modal dialog.
     *
     * A Qt::ToolTip window is always on top and holds the input grab, so a modal
     * dialog opened from inside the panel lands behind it and cannot be
     * activated. Hide the panel synchronously, then defer the action so the grab
     * is released before the dialog's event loop starts.
     */
    void runModalAction(const std::function<void()> &action);

    QLabel *createSectionHeader(const QString &text, QWidget *parent);
    QLabel *createNoteLabel(const QString &text, QWidget *parent);

    void connectCardSignals();
    void disconnectCardSignals();
    void scheduleRefresh();

    void rebuildActionsForZone();
    /** @brief Whether the local player may edit the current card (own card, judge, writable zone). */
    bool canModifyCurrentCard() const;
    void buildMainTab(const QList<CardState *> &cardList, const QString &zoneName, bool canModify);
    void buildMoveTab(const QList<CardState *> &cardList, const QString &zoneName, bool canModify);
    void buildCounterTab(const QList<CardState *> &cardList, const QString &zoneName, bool canModify);
    void buildTokenTab(CardItem *card, bool canModify);
    void addRelatedViewButtons(QVBoxLayout *layout);
    void updatePTDisplay();
    void positionOverlays();
    /** @brief Shows/hides the P/T control rows; the value pill stays at the bottom. */
    void setPTExpanded(bool expanded);
    /** @brief Anchors the pill on the printed P/T box, or the expanded stack above it. */
    void applyPTOverlayGeometry();
    /** @brief Resting pill geometry, in @c imageContainer coordinates. */
    QRect compactPillRect() const;
    /** @brief Pill plus halo: the only area that opens the rows, in @c pic coordinates. */
    QRect ptOpenRegion() const;
    /** @brief Bottom-right band the rows stay open in (never opens them), in @c pic coordinates. */
    QRect ptHoverRegion() const;
    /** @brief True while the cursor is over the overlay or the printed P/T area. */
    bool isCursorOverPTArea() const;
    /** @brief Re-measures the resting pill from its current text. */
    QSize measureCompactPTSize() const;
    /** @brief Repaints the viewport area this window covers and the one it just left. */
    void invalidateCoveredArea();

    void clearLayout(QLayout *layout);

    QPushButton *createOverlayButton(const QString &text, const QString &tooltip, const std::function<void()> &slot);
    QToolButton *createGridButton(const QString &text,
                                  const QIcon &icon,
                                  const std::function<void()> &slot,
                                  QWidget *parent,
                                  const QString &tooltip = QString());
    QPushButton *createSmallButton(const QString &text, const std::function<void()> &slot, QWidget *parent = nullptr);
    QPushButton *createSmallButton(const QString &text,
                                   const QString &tooltip,
                                   const std::function<void()> &slot,
                                   QWidget *parent = nullptr);
};

#endif // CARDHOVERWIDGET_H
