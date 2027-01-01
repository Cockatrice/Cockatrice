#include "theme_customizer_slot_delegate.h"

#include <QColor>
#include <QCoreApplication>
#include <QFontMetrics>
#include <QModelIndex>
#include <QPaintDevice>
#include <QPainter>
#include <QPalette>
#include <QPen>
#include <QPixmap>
#include <QRect>
#include <QRectF>
#include <QString>
#include <QStyle>
#include <QStyleOptionViewItem>
#include <QtGlobal>
#include <utility>

namespace
{
constexpr int CARD_HORIZONTAL_PADDING = 4;
constexpr int CARD_VERTICAL_PADDING = 4;
constexpr int INNER_MARGIN = 8;
constexpr int PREVIEW_SIZE = 88;
constexpr int PREVIEW_CONTENT_SIZE = 80;
constexpr int BADGE_HEIGHT = 18;
constexpr int CARD_RADIUS = 6;
constexpr int PREVIEW_RADIUS = 4;

QColor paletteColor(const QPalette &palette, QPalette::ColorRole role)
{
    return palette.color(QPalette::Active, role);
}

QString schemeNote(ThemeSlotCardDelegate::SchemeOnly schemeOnly)
{
    switch (schemeOnly) {
        case ThemeSlotCardDelegate::SchemeOnly::DarkOnly:
            return ThemeSlotCardDelegate::darkOnlyNote();
        case ThemeSlotCardDelegate::SchemeOnly::LightOnly:
            return ThemeSlotCardDelegate::lightOnlyNote();
        case ThemeSlotCardDelegate::SchemeOnly::None:
            break;
    }
    return {};
}
} // namespace

ThemeSlotCardDelegate::ThemeSlotCardDelegate(QObject *parent) : QStyledItemDelegate(parent)
{
}

void ThemeSlotCardDelegate::setPreviewProvider(PreviewProvider provider)
{
    previewProvider = std::move(provider);
}

QString ThemeSlotCardDelegate::changedText()
{
    return QCoreApplication::translate("ThemeSlotCardDelegate", "Changed");
}

QString ThemeSlotCardDelegate::defaultText()
{
    return QCoreApplication::translate("ThemeSlotCardDelegate", "Default");
}

QString ThemeSlotCardDelegate::missingText()
{
    return QCoreApplication::translate("ThemeSlotCardDelegate", "Not in this theme");
}

QString ThemeSlotCardDelegate::unavailableText()
{
    return QCoreApplication::translate("ThemeSlotCardDelegate", "Preview unavailable");
}

QString ThemeSlotCardDelegate::darkOnlyNote()
{
    return QCoreApplication::translate("ThemeSlotCardDelegate", "Dark scheme only");
}

QString ThemeSlotCardDelegate::lightOnlyNote()
{
    return QCoreApplication::translate("ThemeSlotCardDelegate", "Light scheme only");
}

QSize ThemeSlotCardDelegate::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &) const
{
    const QFontMetrics metrics(option.font);
    const int contentHeight = (CARD_VERTICAL_PADDING * 2) + (INNER_MARGIN * 2) + PREVIEW_SIZE + 4 + metrics.height() +
                              2 + metrics.height() + 4 + BADGE_HEIGHT;
    return QSize(180, qMax(168, contentHeight));
}

void ThemeSlotCardDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setRenderHint(QPainter::SmoothPixmapTransform, true);

    const QPalette &palette = option.palette;
    const QFontMetrics metrics(option.font);
    const bool selected = option.state.testFlag(QStyle::State_Selected);
    const bool focused = option.state.testFlag(QStyle::State_HasFocus);
    const bool hovered = option.state.testFlag(QStyle::State_MouseOver);

    const QRect card = option.rect.adjusted(CARD_HORIZONTAL_PADDING, CARD_VERTICAL_PADDING, -CARD_HORIZONTAL_PADDING,
                                            -CARD_VERTICAL_PADDING);
    const QRect inner = card.adjusted(INNER_MARGIN, INNER_MARGIN, -INNER_MARGIN, -INNER_MARGIN);

    const QColor cardBackground =
        selected ? paletteColor(palette, QPalette::Highlight) : paletteColor(palette, QPalette::Window);
    const QColor titleColor =
        selected ? paletteColor(palette, QPalette::HighlightedText) : paletteColor(palette, QPalette::Text);
    const QColor secondaryColor =
        selected ? paletteColor(palette, QPalette::HighlightedText) : paletteColor(palette, QPalette::PlaceholderText);

    QColor borderColor = paletteColor(palette, QPalette::Midlight);
    int borderWidth = 1;
    if (selected) {
        borderColor = paletteColor(palette, QPalette::Highlight);
    } else if (hovered) {
        borderColor = paletteColor(palette, QPalette::Mid);
    }
    if (focused) {
        borderColor =
            selected ? paletteColor(palette, QPalette::HighlightedText) : paletteColor(palette, QPalette::Highlight);
        borderWidth = 2;
    }

    painter->setPen(Qt::NoPen);
    painter->setBrush(cardBackground);
    painter->drawRoundedRect(QRectF(card), CARD_RADIUS, CARD_RADIUS);

    const qreal inset = borderWidth / 2.0;
    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(borderColor, borderWidth));
    painter->drawRoundedRect(QRectF(card).adjusted(inset, inset, -inset, -inset), CARD_RADIUS, CARD_RADIUS);

    // Preview well
    const int wellX = inner.x() + qMax(0, (inner.width() - PREVIEW_SIZE) / 2);
    const QRect well(wellX, inner.y(), PREVIEW_SIZE, PREVIEW_SIZE);
    painter->setPen(QPen(paletteColor(palette, QPalette::Mid), 1));
    painter->setBrush(paletteColor(palette, QPalette::Base));
    painter->drawRoundedRect(QRectF(well).adjusted(0.5, 0.5, -0.5, -0.5), PREVIEW_RADIUS, PREVIEW_RADIUS);
    if (focused && selected) {
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(paletteColor(palette, QPalette::HighlightedText), 1));
        painter->drawRoundedRect(QRectF(well).adjusted(-1.5, -1.5, 1.5, 1.5), PREVIEW_RADIUS + 1, PREVIEW_RADIUS + 1);
    }

    const QRect wellContent =
        well.adjusted((PREVIEW_SIZE - PREVIEW_CONTENT_SIZE) / 2, (PREVIEW_SIZE - PREVIEW_CONTENT_SIZE) / 2,
                      -(PREVIEW_SIZE - PREVIEW_CONTENT_SIZE) / 2, -(PREVIEW_SIZE - PREVIEW_CONTENT_SIZE) / 2);
    const QString previewPath = index.data(PreviewPathRole).toString();
    const bool missing = index.data(MissingRole).toBool();
    painter->setFont(option.font);
    if (missing || previewPath.isEmpty()) {
        painter->setPen(paletteColor(palette, QPalette::PlaceholderText));
        painter->drawText(well.adjusted(6, 6, -6, -6), Qt::AlignCenter | Qt::TextWordWrap, missingText());
    } else {
        const qreal dpr = painter->device() ? painter->device()->devicePixelRatio() : 1.0;
        const QPixmap preview =
            previewProvider ? previewProvider(previewPath, QSize(PREVIEW_CONTENT_SIZE, PREVIEW_CONTENT_SIZE), dpr)
                            : QPixmap();
        if (preview.isNull()) {
            painter->setPen(paletteColor(palette, QPalette::PlaceholderText));
            painter->drawText(well.adjusted(6, 6, -6, -6), Qt::AlignCenter | Qt::TextWordWrap, unavailableText());
        } else {
            const qreal ratio = preview.devicePixelRatio() > 0.0 ? preview.devicePixelRatio() : 1.0;
            qreal logicalWidth = preview.width() / ratio;
            qreal logicalHeight = preview.height() / ratio;
            const qreal scale =
                qMin(qreal(1.0), qMin(PREVIEW_CONTENT_SIZE / logicalWidth, PREVIEW_CONTENT_SIZE / logicalHeight));
            logicalWidth *= scale;
            logicalHeight *= scale;
            const QRectF target(wellContent.center().x() - logicalWidth / 2.0,
                                wellContent.center().y() - logicalHeight / 2.0, logicalWidth, logicalHeight);
            painter->drawPixmap(target, preview, QRectF(preview.rect()));
        }
    }

    // Title and secondary lines
    const int titleTop = inner.y() + PREVIEW_SIZE + 4;
    painter->setPen(titleColor);
    const QString title = index.data(Qt::DisplayRole).toString();
    painter->drawText(QRect(inner.x(), titleTop, inner.width(), metrics.height()),
                      Qt::AlignLeft | Qt::AlignVCenter | Qt::TextSingleLine,
                      metrics.elidedText(title, Qt::ElideRight, inner.width()));

    const QString groupLabel = index.data(GroupLabelRole).toString();
    const QString note = schemeNote(static_cast<SchemeOnly>(index.data(SchemeOnlyRole).toInt()));
    QString secondary;
    if (!groupLabel.isEmpty()) {
        secondary = groupLabel;
        if (!note.isEmpty()) {
            secondary += QStringLiteral(" · ") + note;
        }
    } else {
        secondary = note;
    }

    const int secondaryTop = titleTop + metrics.height() + 2;
    painter->setPen(secondaryColor);
    painter->drawText(QRect(inner.x(), secondaryTop, inner.width(), metrics.height()),
                      Qt::AlignLeft | Qt::AlignVCenter | Qt::TextSingleLine,
                      metrics.elidedText(secondary, Qt::ElideRight, inner.width()));

    // Badge row
    const bool overridden = index.data(OverriddenRole).toBool();
    const QString badgeText = overridden ? changedText() : defaultText();
    const int badgeWidth = metrics.horizontalAdvance(badgeText) + 16;
    const QRect badge(inner.x(), inner.bottom() - BADGE_HEIGHT + 1, badgeWidth, BADGE_HEIGHT);
    if (overridden) {
        const QColor fill =
            selected ? paletteColor(palette, QPalette::HighlightedText) : paletteColor(palette, QPalette::Highlight);
        const QColor ink =
            selected ? paletteColor(palette, QPalette::Highlight) : paletteColor(palette, QPalette::HighlightedText);
        painter->setPen(Qt::NoPen);
        painter->setBrush(fill);
        painter->drawRoundedRect(QRectF(badge), BADGE_HEIGHT / 2.0, BADGE_HEIGHT / 2.0);
        painter->setPen(ink);
    } else {
        const QColor outline =
            selected ? paletteColor(palette, QPalette::HighlightedText) : paletteColor(palette, QPalette::Midlight);
        const QColor ink =
            selected ? paletteColor(palette, QPalette::HighlightedText) : paletteColor(palette, QPalette::Text);
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(outline, 1));
        painter->drawRoundedRect(QRectF(badge).adjusted(0.5, 0.5, -0.5, -0.5), BADGE_HEIGHT / 2.0, BADGE_HEIGHT / 2.0);
        painter->setPen(ink);
    }
    painter->drawText(badge, Qt::AlignCenter, badgeText);

    painter->restore();
}
