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

#include "../../../game_graphics/player/action/card_action_context.h"
#include "../../../game_graphics/player/action/card_action_ref.h"

#include <QCursor>
#include <QFrame>
#include <QIcon>
#include <QKeySequence>
#include <QList>
#include <QPoint>
#include <QPointer>
#include <QRect>
#include <QSize>
#include <QTransform>
#include <functional>
#include <libcockatrice/card/printing/exact_card.h>
#include <optional>

class CardInfoPictureWidget;
class CardInfoTextWidget;
class CardItem;
class CardState;
class PlayerGraphicsItem;
class QVBoxLayout;
class QHBoxLayout;
class QAbstractButton;
class QPushButton;
class QToolButton;
class QButtonGroup;
class QStackedWidget;
class QIcon;
class QLabel;
class QLineEdit;
class QEnterEvent;
class QHideEvent;
class QPaintEvent;
class QPropertyAnimation;
class QResizeEvent;
class QShowEvent;
class QTimer;
class QMouseEvent;
class QWheelEvent;

class CardHoverWidget : public QFrame
{
    Q_OBJECT

public:
    explicit CardHoverWidget(QWidget *parent = nullptr);

    /**
     * @brief Where the panel is in its show → fly-out → expand lifecycle.
     *
     * Exactly one state is current, so expanded-without-picture and
     * morphing-while-hidden cannot be represented.
     */
    enum class State
    {
        Hidden,    ///< not on screen, or fading out: the next show starts from scratch
        Flyout,    ///< compact strip and action page beside the board card, no picture
        Expanding, ///< fly-out → expanded: the board card is zooming into the picture slot
        Expanded   ///< full panel, picture over the zoomed board card
    };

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
     * getHoverZoomPanelSize().width() in place of the zoomed card.
     */
    void setFlyout(bool flyout);
    bool isFlyout() const
    {
        return state == State::Flyout;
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
        return panelOnRight;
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
        return state == State::Expanding;
    }

    void showAnimated();
    void hideAnimated();

    /**
     * @brief True when the open panel would act on this key: a page or action shortcut.
     *
     * The panel is a tooltip window that never takes keyboard focus, so the game view
     * offers keys to it before the game's own shortcuts see them.
     */
    [[nodiscard]] bool handlesShortcutKey(const QKeySequence &pressed) const;
    /** @brief Switches to the page or runs the action bound to @p pressed; false if none. */
    bool activateShortcutKey(const QKeySequence &pressed);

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
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;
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
    void refreshShortcuts();

private:
    /** @brief Shows or hides the picture for the current state; see State. */
    void applyState();
    /** @brief Creates the corner grip that resizes the panel by dragging. */
    void createResizeGrip();
    /** @brief Pins the grip to the panel's free corner and sets its diagonal cursor. */
    void positionResizeGrip();
    /** @brief Effective action-pane width, including a live drag override. */
    [[nodiscard]] int effectiveFlyoutWidth() const;
    /** @brief Effective panel height for the current state, including a live drag override. */
    [[nodiscard]] int effectivePanelHeight() const;
    /** @brief Smallest panel height the current state can render, floored by the layout minimum. */
    [[nodiscard]] int effectiveMinPanelHeight() const;
    void beginResize(const QPoint &globalPos);
    void updateResize(const QPoint &globalPos);
    void endResize(const QPoint &globalPos);
    void cancelResize();
    /**
     * @brief Drops the expanded target of an in-flight expand.
     *
     * The expanded rect is only meaningful between beginExpandTransition() and
     * revealExpanded(). Every path that leaves the transition without revealing (a hide,
     * a fold back, or a direct state switch) clears it, so no stale geometry survives to
     * be used by a later reveal.
     */
    void abandonExpandTarget();

    QPointer<CardItem> currentCard;
    QPointer<PlayerGraphicsItem> currentPlayer;
    ExactCard shownCard;

    // Panel lifecycle; the picture and its overlays are shown exactly in the Expanded state.
    State state = State::Hidden;
    // Picture width in pixels while the picture is shown (the configured full width)
    int imageWidth = 0;
    // Last placement inputs, so the panel can re-place itself when its size changes
    QRectF lastCardSceneRect;
    QTransform lastViewportTransform;
    QPointer<const QWidget> lastViewport;

    // Compact fly-out rect and the expanded rect computed before the card zoom. Each only
    // holds a value while its transition can still use it.
    std::optional<QRect> flyoutGeometry;
    std::optional<QRect> expandedTarget;
    // Placement facts kept across the expand transition: which vertical edge is anchored
    // and which side of the card the panel hangs off (drives the image-adjacent layout flip).
    bool flyoutAnchorBottom = false;
    bool panelOnRight = true;

    // Corner-drag resize: the grip sits on the free corner (outer side of the card,
    // away from the anchored vertical edge) and updates the size settings on release.
    // Width is always the compact fly-out width; height is the active state's panel height.
    QWidget *resizeGrip = nullptr;
    bool resizing = false;
    QPoint resizedStartGlobal;
    QSize resizedBaseSize;
    QSize resizedMaxGrowth;
    std::optional<QSize> resizedSize;
    std::optional<QRect> resizedFlyoutGeometryStart;

    // Keyboard shortcuts the open panel answers: a key sequence plus the button it clicks.
    // Page shortcuts bound to the nav strip live in the first list (rebuilt on settings
    // changes); the second follows the action pages and is rebuilt whenever their buttons are.
    struct ShortcutBinding
    {
        QList<QKeySequence> keys;
        QPointer<QAbstractButton> button;
    };
    struct NavPage
    {
        QToolButton *button;
        QString title;
        QString shortcutName;
    };
    QList<NavPage> navPages;
    QList<ShortcutBinding> navShortcutBindings;
    QList<ShortcutBinding> actionShortcutBindings;

    // Viewport area the panel covered at its last placement; used to repaint what the
    // overlay window uncovers when it moves or hides.
    QRect lastViewportRect;

    // Coalesces rapid state-change bursts into a single refresh
    QTimer *refreshTimer;

    // Card image area (kept on the card-adjacent side) with overlaid controls
    QHBoxLayout *mainLayout;
    QWidget *imageContainer;
    QVBoxLayout *pictureLayout;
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
    /**
     * @brief Width of the action pane in the compact fly-out, in pixels.
     *
     * The configured fly-out width is a floor: a label that carries its shortcut hint
     * in brackets is wider than the bare label, and clipping its tail would hide the
     * very reminder the hint exists to be.
     */
    [[nodiscard]] int compactContentWidth() const;
    /** @brief Width of the nav strip, grown past its minimum to fit a configured shortcut hint. */
    [[nodiscard]] int navStripWidth() const;
    QToolButton *createNavButton(const QString &title,
                                 const QString &shortcutName,
                                 const QIcon &icon,
                                 int pageIndex,
                                 const QString &objectName);
    /** @brief Rebuilds the nav strip's page shortcuts and bracket hints from the settings. */
    void bindNavShortcuts();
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
    /** @brief The catalog inputs for the hovered card; the menu builds the same context. */
    CardActionContext actionContext() const;
    /**
     * @brief Resolves which cards a hover-panel action applies to.
     *
     * If the hovered card is selected, returns all selected cards, matching
     * the right-click menu. Otherwise returns only the hovered card.
     */
    [[nodiscard]] QList<CardState *> getTargetedCards() const;
    /** @brief Runs a catalog action for the panel, deferring modal dialogs behind the popup. */
    void performAction(const CardActionRef &ref);
    /** @brief Theme icon for a catalog action, or a null icon when the catalog draws it itself. */
    QIcon iconForAction(CardActionId id) const;
    void buildMainTab(const CardActionContext &context);
    void buildMoveTab(const CardActionContext &context);
    void buildCounterTab(const CardActionContext &context);
    void buildTokenTab(const CardActionContext &context);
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

    /**
     * @brief Registers @p button for the catalog action's shortcut, if any.
     *
     * Resolves the shortcut through CardActionRef::shortcutKey() + the shortcuts settings
     * and shows it in brackets after the button label. The button's clicked handler
     * already dispatches through CardActions::perform().
     */
    void bindShortcut(QAbstractButton *button, const CardActionRef &ref);
    /** @brief The button bound to @p pressed, if any; nav page shortcuts win over actions. */
    [[nodiscard]] QAbstractButton *shortcutButtonFor(const QKeySequence &pressed) const;
};

#endif // CARDHOVERWIDGET_H
