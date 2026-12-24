/**
 * @file game_view.h
 * @ingroup GameGraphics
 */
//! \todo Document this file.

#ifndef GAMEVIEW_H
#define GAMEVIEW_H

#include "tally/tally.h"

#include <QGraphicsView>
#include <QList>
#include <QPointF>
#include <QRect>
#include <QRectF>
#include <QSize>
#include <qtmetamacros.h>

class GameScene;
class QGridLayout;
class QLabel;
class QRubberBand;
class QAction;
class QWidget;

class GameView : public QGraphicsView
{
    Q_OBJECT
private:
    QAction *aCloseMostRecentZoneView;
    QAction *aShowHoverPanel;
    QRubberBand *rubberBand;
    QLabel *dragCountLabel;
    QLabel *totalCountLabel;
    QWidget *tallyContainer;
    QGridLayout *tallyLayout;
    QPointF selectionOrigin;
    QRect previousBandRect;          ///< Last rubber-band rect for targeted repaint
    QList<TallyRow> cachedTallyRows; ///< Cached entries to avoid redundant rebuilds

    QSize rebuildTallyLabels(const QList<TallyRow> &entries);
    void clearTallyLabels();

protected:
    bool event(QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
private slots:
    void startRubberBand(const QPointF &selectionOrigin);
    void resizeRubberBand(const QPointF &cursorPoint, int selectedCount);
    void stopRubberBand();
    void refreshShortcuts();
    void updateTotalSelectionCount(const QSize &viewSize = QSize());
    void setFocusDisabled(bool disabled);
    void applyDeckOverlayFonts();
public slots:
    void updateSceneRect(const QRectF &rect);

public:
    explicit GameView(GameScene *scene, QWidget *parent = nullptr);
};

#endif
