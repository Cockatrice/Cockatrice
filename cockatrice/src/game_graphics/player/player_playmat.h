/**
 * @file player_playmat.h
 * @ingroup GameGraphicsPlayers
 * @brief Resolves, caches and paints a player's playmat art behind the board.
 *
 * Owns the playmat resolution chain, the full-resolution pixmap, the per-zoom
 * scaled cache and the art attribution, so PlayerGraphicsItem only forwards
 * paint and signal plumbing.
 */

#ifndef COCKATRICE_PLAYER_PLAYMAT_H
#define COCKATRICE_PLAYER_PLAYMAT_H

#include "libcockatrice/utility/playmat_params.h"

#include <QMetaObject>
#include <QObject>
#include <QPixmap>
#include <QRectF>
#include <QSize>
#include <QSizeF>
#include <QString>
#include <qtmetamacros.h>

class PlayerLogic;
class QPainter;

class PlayerPlaymat : public QObject
{
    Q_OBJECT

public:
    PlayerPlaymat(PlayerLogic *player, QObject *parent);

    /** @brief Whether a playmat is currently resolved and ready to paint. */
    [[nodiscard]] bool hasArt() const
    {
        return hasPlaymat && !playmatPixmap.isNull();
    }

    /** @brief Paints the playmat clipped to @a area; no-op without art. */
    void paint(QPainter *painter, const QRectF &area);

public slots:
    /** @brief Re-resolves the playmat from the player, deck and settings. */
    void refresh();

signals:
    /** @brief Emitted when the board gains (true) or loses (false) a playmat. */
    void playmatChanged(bool hasPlaymat);

    /** @brief Emitted whenever the painted art changed and needs a repaint. */
    void paintRequested();

private slots:
    void clear();

private:
    QPixmap scaledFor(const QRectF &srcRect, const QSizeF &deviceDstSize);
    PlayerLogic *player;
    QPixmap playmatPixmap;
    QPixmap scaledPlaymatPixmap; // down-scaled copy of playmatPixmap for the current render size
    QSize scaledPlaymatKey;      // size bucket scaledPlaymatPixmap was rendered for
    PlaymatParams playmatParams;
    QString playmatAttribution;
    bool hasPlaymat = false;
    QMetaObject::Connection playmatPixmapConnection;
};

#endif // COCKATRICE_PLAYER_PLAYMAT_H
