#include "player_playmat.h"

#include "../../client/settings/cache_settings.h"
#include "../../interface/card_picture_loader/card_picture_loader.h"
#include "../../interface/widgets/cards/art_crop_attribution.h"
#include "../../interface/widgets/cards/card_art_utils.h"
#include "../../interface/widgets/playmat/playmat_utils.h"
#include "libcockatrice/card/card_info.h"
#include "libcockatrice/card/database/card_database_manager.h"
#include "libcockatrice/card/database/card_database_querier.h"
#include "libcockatrice/card/printing/exact_card.h"
#include "libcockatrice/deck_list/deck_list.h"
#include "libcockatrice/deck_list/playmat_resolver.h"
#include "libcockatrice/game/player/player_info.h"
#include "libcockatrice/game/player/player_logic.h"
#include "libcockatrice/interfaces/interface_interface_settings_provider.h"
#include "libcockatrice/settings/interface_settings.h"
#include "libcockatrice/utility/card_ref.h"

#include <QPainter>
#include <QtGlobal>

PlayerPlaymat::PlayerPlaymat(PlayerLogic *_player, QObject *parent) : QObject(parent), player(_player)
{
}

void PlayerPlaymat::paint(QPainter *painter, const QRectF &area)
{
    if (!hasArt()) {
        return;
    }

    const QRectF srcRect = PlaymatUtils::computeArtSourceRect(playmatPixmap.size(), playmatParams);
    const QRectF dstRect = PlaymatUtils::coverFitRect(area, srcRect.size());

    painter->save();
    painter->setClipRect(area);
    painter->setRenderHint(QPainter::SmoothPixmapTransform, true);

    // Render from a down-scaled copy of the art so the full-resolution source
    // pixmap is never re-sampled at a tiny device size (also much cheaper than
    // scaling it on every frame).
    const QPixmap scaledPixmap = scaledFor(srcRect, painter->worldTransform().mapRect(dstRect).size());
    painter->drawPixmap(dstRect, scaledPixmap, QRectF(scaledPixmap.rect()));

    painter->restore();

    if (!playmatAttribution.isEmpty()) {
        paintArtAttribution(*painter, area, playmatAttribution, Qt::AlignRight | Qt::AlignBottom, 0.8);
    }
}

QPixmap PlayerPlaymat::scaledFor(const QRectF &srcRect, const QSizeF &deviceDstSize)
{
    // Bucket the render size so the source pixmap is re-scaled at most once per
    // zoom step instead of once per frame.
    constexpr int bucketSize = 32;
    const QSize target = QSize(qMax(1, qRound(deviceDstSize.width() / bucketSize) * bucketSize),
                               qMax(1, qRound(deviceDstSize.height() / bucketSize) * bucketSize))
                             .boundedTo(srcRect.toAlignedRect().size());

    if (scaledPlaymatKey != target) {
        const QPixmap crop = playmatPixmap.copy(srcRect.toAlignedRect());
        scaledPlaymatPixmap = crop.scaled(target, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        scaledPlaymatKey = target;
    }
    return scaledPlaymatPixmap;
}

void PlayerPlaymat::refresh()
{
    int visibility = SettingsCache::instance().userInterface().getPlaymatVisibility();

    // "Don't use playmats" — never show
    if (visibility == PlaymatVisibilityNone) {
        clear();
        return;
    }

    // "Show own playmat only" — hide playmats for remote players
    if (visibility == PlaymatVisibilityOwnOnly && !player->getPlayerInfo().isLocal) {
        clear();
        return;
    }

    CardRef playmatCard;
    PlaymatParams params;

    if (player->getHasRemotePlaymat()) {
        // Prefer the server-confirmed playmat (updated by Command_SetPlaymat).
        playmatCard = player->getRemotePlaymatCard();
        params = player->getRemotePlaymatParams();
    } else if (player->getPlayerInfo().isLocal) {
        // Local player without a server broadcast yet: apply the full
        // settings-based resolution chain (mode, fallback list, behavior).
        const auto &settings = SettingsCache::instance().userInterface();
        const PlaymatInfo resolved = resolvePlaymatForDeck(
            player->getDeck(), settings.getPlaymatFallbackList(), static_cast<PlaymatMode>(settings.getPlaymatMode()),
            static_cast<PlaymatFallbackMode>(settings.getPlaymatFallbackBehavior()), 0);
        playmatCard = resolved.card;
        params = resolved.params;
    } else {
        // Opponent without a server broadcast: use the deck-embedded playmat.
        const DeckList &deck = player->getDeck();
        const PlaymatInfo &deckPlaymat = deck.getPlaymat();
        if (!deckPlaymat.card.isEmpty()) {
            playmatCard = deckPlaymat.card;
            params = deckPlaymat.params;
        }
    }

    if (playmatCard.isEmpty()) {
        clear();
        return;
    }

    playmatParams = params;
    scaledPlaymatKey = QSize(); // the art crop depends on the params, drop any cached scale

    ExactCard card = CardDatabaseManager::query()->getCard(playmatCard);
    if (!card) {
        clear();
        return;
    }

    playmatAttribution = buildArtAttribution(card);

    QPixmap fullRes;
    CardPictureLoader::getPixmap(fullRes, card, QSize(745, 1040));

    if (fullRes.isNull()) {
        disconnect(playmatPixmapConnection);
        CardInfo *cardInfo = card.getCardPtr().data();
        if (cardInfo) {
            playmatPixmapConnection = connect(cardInfo, &CardInfo::pixmapUpdated, this, &PlayerPlaymat::refresh);
        }
        return;
    }

    if (!hasPlaymat) {
        hasPlaymat = true;
        emit playmatChanged(true);
    }
    playmatPixmap = CardArtUtils::rotateSidewaysLayoutArt(fullRes, card);
    emit paintRequested();
}

void PlayerPlaymat::clear()
{
    disconnect(playmatPixmapConnection);
    playmatAttribution.clear();
    if (hasPlaymat) {
        hasPlaymat = false;
        playmatPixmap = QPixmap();
        scaledPlaymatKey = QSize();
        emit playmatChanged(false);
        emit paintRequested();
    }
}
