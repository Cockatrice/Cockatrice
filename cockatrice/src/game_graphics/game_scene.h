#ifndef GAMESCENE_H
#define GAMESCENE_H

#include "animated_item.h"
#include "board/arrow_item.h"
#include "board/arrow_registry.h"
#include "scene_layout.h"

#include <QGraphicsScene>
#include <QHash>
#include <QList>
#include <QLoggingCategory>
#include <QMap>
#include <QMetaObject>
#include <QPair>
#include <QPointF>
#include <QPointer>
#include <QRectF>
#include <QSize>
#include <QSizeF>
#include <QString>
#include <QTransform>
#include <QtGlobal>
#include <libcockatrice/game/board/arrow_data.h>
#include <libcockatrice/game/zones/card_zone_logic.h>
#include <qtmetamacros.h>

// IWYU pragma: keep
// ServerInfo_Card appears inside QList<...> in signal and slot
// signatures, which the moc-generated code needs to be complete.
#include <libcockatrice/protocol/pb/serverinfo_card.pb.h>

class CardZoneLogic;
class IAnimatedItem;
class QGraphicsItem;
class QGraphicsObject;
class QPainter;
class QPoint;
struct ArrowData;
template <class T> class QSharedPointer;

inline Q_LOGGING_CATEGORY(GameSceneLog, "game_scene");
inline Q_LOGGING_CATEGORY(GameScenePlayerAdditionRemovalLog, "game_scene.player_addition_removal");

class PlayerLogic;
class PlayerGraphicsItem;
class HandLayer;
class ZoneViewWidget;
class CardZone;
class AbstractCardItem;
class CardItem;
class CardState;
class ServerInfo_Card;
class PhasesToolbar;
class QBasicTimer;
class QObject;
class QTimer;
class CardHoverWidget;

/**
 * @class GameScene
 * @ingroup GameGraphics
 * @brief Manages the game board display including players, zones, cards, and animations.
 *
 * GameScene handles:
 * - Dynamic arrangement of players in columns/rows.
 * - Player rotation adjustments.
 * - Zone views for cards (e.g., graveyard, library, revealed zones).
 * - Hover and animation handling for cards.
 * - Scene resizing and responsive layout.
 */
class GameScene : public QGraphicsScene
{
    Q_OBJECT
private:
    static const int playerAreaSpacing = 5; ///< Space between player areas

    PhasesToolbar *phasesToolbar;                        ///< Toolbar showing game phases
    QMap<int, PlayerGraphicsItem *> playerViews;         ///< ID lookup for player graphics items
    QHash<PlayerGraphicsItem *, HandLayer *> handLayers; ///< Scene-level hand container per player
    QList<QList<PlayerGraphicsItem *>> playersByColumn;  ///< Players organized by column
    ArrowRegistry arrowRegistry;                         ///< ID registry for arrow graphics items
    QList<ZoneViewWidget *> zoneViews;                   ///< Active zone view widgets
    QSize viewSize;                                      ///< Current view size
    QPointer<CardItem> hoveredCard;                      ///< Card the cursor is resting on
    QPointer<CardItem> hoverZoomedCard;                  ///< Card that is currently being hover zoomed
    QPointer<CardItem> activeCard;                       ///< Card the currently open context menu targets
    /// Card armed for double-confirm panel summon (first trigger zooms, repeat shows).
    QPointer<CardItem> confirmArmedCard;
    /// Ancestor chain of the hovered card with pre-hover Z-values. Lifted while hovering
    /// because Qt orders subtrees level by level: the card z alone cannot beat a sibling
    /// zone, and the top ancestor alone cannot beat same-area sibling zones either — every
    /// level from the zone up must win its own comparison. Guarded pointers: if the card
    /// is destroyed mid-hover (or an ancestor goes away first), the guards null out and
    /// the next restore skips them instead of touching freed memory. An orphaned lift is
    /// invisible — areas and zones tile without overlapping and all UI layers still win —
    /// and any outstanding lift is restored by the next hover transition.
    QList<QPair<QPointer<QGraphicsObject>, qreal>> hoverLiftedAncestors;
    /// Card whose ancestor chain is currently lifted (cleared together with the chain).
    QPointer<CardItem> liftOwner;
    QBasicTimer *animationTimer;                     ///< Timer for scene animations
    QHash<QObject *, IAnimatedItem *> animatedItems; ///< Items currently animating
    QHash<QObject *, QMetaObject::Connection>
        animationItemConnections; ///< destroyed->removeAnimatedItem handles per animated item
    int playerRotation;           ///< Rotation offset for player layout
    bool rearranging = false;     ///< Guard against re-entrant rearrange
    bool needsReArrange = false;  ///< Pending rearrange requested during a pass

    // Card hover popup
    QPointer<CardHoverWidget> cardHoverWidget; ///< The hover popup widget
    QTimer *hoverActivateTimer;                ///< Dwell delay before the hover zoom kicks in
    QTimer *hoverPanelTimer;                   ///< Delay after the zoom before the tab panel shows
    QTimer *hoverGraceTimer;                   ///< Grace period before hiding popup (200ms)
    QPointer<CardItem> hoverPopupTarget;       ///< Card the popup is intended for
    QPointer<CardItem> hoverPanelTarget;       ///< Card the panel timer will show
    bool hoverGracePending = false;            ///< Grace timer armed (mouse left a card or the popup)

    /**
     * @brief Updates which card is currently hovered based on scene coordinates.
     * @param scenePos Scene position of the cursor.
     */
    void updateHover(const QPointF &scenePos);

    /**
     * @brief Activates hover zoom state and escapes the card from its clip container
     * so hover scaling is visible beyond zone bounds.
     */
    void beginHoverZoom(CardItem *card);
    /** @brief Deactivates hover zoom state and restores the card to its clip container. */
    void endHoverZoom(CardItem *card);
    /** @brief Restores every lifted ancestor to its pre-hover Z-value and drops the chain. */
    void restoreHoverLift();
    /** @brief Settles a finished shrink-out: clip container and ancestor lift restore. */
    void onHoverZoomShrinkFinished(AbstractCardItem *card);
    /**
     * @brief Repaints the zones that dodge the zoomed card when its footprint moves.
     *
     * Those zones cut the hovered card out of their paint, but they are cached: another
     * item's geometry change does not dirty them, so without this the previous hole stays
     * transparent in the cache and a black rectangle shows under the zoom.
     */
    void onHoverZoomFootprintChanged(const QRectF &oldFootprint, const QRectF &newFootprint);

    // Card hover popup methods
    void showCardHoverPopup(CardItem *card);
    void hideCardHoverPopup();
    void positionCardHoverPopup();

    /**
     * @brief Rebuilds playersByColumn for @p playersPlaying and returns each column's metrics.
     * @param playersPlaying Active players in layout order.
     * @param columns Number of columns.
     * @return Per-column player metrics, rows top→bottom.
     */
    QList<QList<SceneLayout::PlayerMetrics>> buildColumns(const QList<PlayerLogic *> &playersPlaying, int columns);

    /**
     * @brief Layout metrics of the current playersByColumn, without rebuilding it.
     * @return Per-column player metrics, rows top→bottom.
     */
    QList<QList<SceneLayout::PlayerMetrics>> currentColumnMetrics() const;

    /**
     * @brief Builds the pure layout input around @p columns.
     * @param columns Per-column player metrics for the current columns.
     * @return Input for SceneLayout::compute.
     */
    SceneLayout::Input buildLayoutInput(const QList<QList<SceneLayout::PlayerMetrics>> &columns) const;

    /**
     * @brief Applies a computed layout to the toolbar, the scene rect and every player item.
     * @param layout Result of SceneLayout::compute for the current columns.
     */
    void applyLayout(const SceneLayout::Output &layout);

public:
    /**
     * @brief Constructs the GameScene.
     * @param _phasesToolbar Toolbar widget for phases.
     * @param parent Optional parent QObject.
     */
    explicit GameScene(PhasesToolbar *_phasesToolbar, QObject *parent = nullptr);

    /** @brief Destructor, cleans up timer and zone views. */
    ~GameScene() override;

    /** @brief Updates UI text for all zone views. */
    void retranslateUi();

    /** @brief Gets all selected CardItems. */
    QList<CardItem *> selectedCards() const;
    QList<CardState *> selectedCardStates() const;

    /** @brief Selects every card sharing the zone of @p card. */
    void selectAllInZone(const CardItem *card);

    /** @brief Selects the cards laid out in the same visual row as @p card. */
    void selectSameRow(const CardItem *card);

    /** @brief Selects the cards laid out in the same visual column as @p card. */
    void selectSameColumn(const CardItem *card);

    /** @brief Card the currently open context menu targets, or null. */
    CardItem *getActiveCard() const;

    /** @brief Sets the card the currently open context menu targets. */
    void setActiveCard(CardItem *card);

    /**
     * @brief Adds a player to the scene and stores their graphics item.
     * @param player Player to add.
     */
    void addPlayer(PlayerLogic *player);

    /**
     * @brief Removes a player from the scene.
     * @param player Player to remove.
     */
    void removePlayer(PlayerLogic *player);

    QMap<int, PlayerGraphicsItem *> getPlayers() const
    {
        return playerViews;
    }

    PlayerGraphicsItem *viewForPlayer(int playerId)
    {
        return playerViews.value(playerId);
    }

    /**
     * @brief Adjusts the global rotation offset for player layout.
     * @param rotationAdjustment Number of positions to rotate.
     */
    void adjustPlayerRotation(int rotationAdjustment);

    /** @brief Recomputes the layout of players and the scene size. */
    void rearrange();

    /**
     * @brief Handles view resize and redistributes player positions.
     * @param newSize New view size.
     */
    void processViewSizeChange(const QSize &newSize);

    /**
     * @brief Collects all active (non-conceded) players.
     * @param firstPlayerIndex Output index of first local player.
     * @return List of active players.
     */
    QList<PlayerLogic *> collectActivePlayers(int &firstPlayerIndex) const;

    /**
     * @brief Rotates the list of players for layout.
     * @param players Original list of players.
     * @param firstPlayerIndex Index of first local player.
     * @return Rotated list.
     */
    QList<PlayerLogic *> rotatePlayers(const QList<PlayerLogic *> &players, int firstPlayerIndex) const;

    /**
     * @brief Determines the number of columns to display players in.
     * @param playerCount Total number of active players.
     * @return Number of columns (1 or 2).
     */
    static int determineColumnCount(int playerCount);

    /** @brief Finds the topmost card zone under the cursor. */
    static CardZone *findTopmostZone(const QList<QGraphicsItem *> &items);

    /** @brief Finds the topmost card in a given zone, considering attachments and Z-order. */
    static CardItem *findTopmostCardInZone(const QList<QGraphicsItem *> &items, CardZone *zone);

    /** @brief Updates hovered card highlighting. */
    void updateHoveredCard(CardItem *newCard);

    /** @brief Topmost card at a scene position, without side effects. */
    CardItem *pickCardAt(const QPointF &scenePos);

    /**
     * @brief Fires the zoom and/or panel trigger for a card (one explicit user action).
     * When both fire on one action, double-confirm arms on first fire and shows on repeat.
     */
    void fireTriggers(CardItem *card, bool zoomFired, bool panelFired);

    /** @brief Starts the hover zoom for a card without touching panel state. */
    void ensureHoverZoomed(CardItem *card);

    /** @brief The currently hover zoomed card, if any (used by zones to dodge it while painting). */
    CardItem *getHoverZoomedCard() const;

    /**
     * @brief Registers an item for animation updates with the shared scene timer.
     *
     * The item must inherit QObject; it is unregistered automatically when it is
     * destroyed, so it may be deleted mid-animation without a dangling pointer.
     */
    void registerAnimationItem(IAnimatedItem *item);

    /** @brief Unregisters an item from animation updates. */
    void unregisterAnimationItem(IAnimatedItem *item);
    void startRubberBand(const QPointF &selectionOrigin);
    void resizeRubberBand(const QPointF &cursorPoint, int selectedCount);
    void stopRubberBand();

private slots:
    /** @brief Removes a destroyed item from the animation set. */
    void removeAnimatedItem(QObject *item);

public slots:
    void onCardSelectionChanged(AbstractCardItem *card, bool selected);
    void onCardRightClicked(AbstractCardItem *card, QPoint screenPos);
    void playSelected(AbstractCardItem *card);
    void playSelectedFaceDown(AbstractCardItem *card);
    void hideSelected(AbstractCardItem *card);
    /** @brief Toggles a zone view for a player. */
    void toggleZoneView(PlayerLogic *player, const QString &zoneName, int numberCards, bool isReversed = false);

    /** @brief Adds a revealed zone view (for shown cards). */
    void addRevealedZoneView(PlayerLogic *player,
                             CardZoneLogic *zone,
                             const QList<const ServerInfo_Card *> &cardList,
                             bool withWritePermission);

    /** @brief Removes a zone view widget from the scene. */
    void removeZoneView(ZoneViewWidget *item);

    /** @brief Closes all zone views. */
    void clearViews();

    /** @brief Empties the contents of all non-reveal zone views. Used for replay rewinding */
    void emptyActiveViews();

    /** @brief Closes the most recently added zone view. */
    void closeMostRecentZoneView();
    QTransform getViewTransform() const;
    QTransform getViewportTransform() const;

    /// Directly modifies the scene
    void addArrow(QSharedPointer<ArrowData> data);
    void deleteArrow(int playerId, int arrowId);
    void clearArrowsForPlayer(int playerId);
    void clearArrowsForPlayerLocally(int playerId);

    /// Queues up arrow deletion but doesn't directly modify the scene
    void requestArrowDeletion(int playerId, int arrowId);

    void onCardZoneChanged(CardState *card, bool sameZone);
    /**
     * @brief Refreshes the view of a card that the server just moved.
     *
     * @param card The card that moved.
     * @param zoneChanged Whether the card crossed a zone boundary.
     * @param newOwner The player the card now belongs to, or nullptr to leave the owner alone.
     */
    void onCardViewRefreshRequested(CardState *card, bool zoneChanged, PlayerLogic *newOwner);

    // Card hover popup slots
    void onHoverActivateTimeout();
    void onHoverPanelTimeout();
    void onHoverGraceTimeout();
    void onHoverWidgetEntered();
    void onHoverWidgetLeft();
    /** @brief Summons the hover panel for the currently hovered card, if any. */
    void summonHoverPanel();

protected:
    /**
     * @brief Paints the scene surface with the theme's table brush.
     *
     * The scene is now as large as the viewport, so the band above the top row and the
     * widened row gaps are scene pixels: they must read as table, not as letterbox.
     */
    void drawBackground(QPainter *painter, const QRectF &rect) override;

    /** @brief Handles hover updates. */
    bool event(QEvent *event) override;

    /** @brief Repositions the hover popup when the viewport resizes. */
    bool eventFilter(QObject *watched, QEvent *event) override;

    /** @brief Handles animation timer updates. */
    void timerEvent(QTimerEvent *event) override;

signals:
    void sigStartRubberBand(const QPointF &selectionOrigin);
    void sigResizeRubberBand(const QPointF &cursorPoint, int selectedCount);
    void sigStopRubberBand();
    void arrowDeletionRequested(int creatorId, int arrowId);
};

#endif
