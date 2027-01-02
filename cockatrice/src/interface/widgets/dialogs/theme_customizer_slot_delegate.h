/**
 * @file theme_customizer_slot_delegate.h
 * @ingroup Dialogs
 */

#ifndef THEME_CUSTOMIZER_SLOT_DELEGATE_H
#define THEME_CUSTOMIZER_SLOT_DELEGATE_H

#include <QPixmap>
#include <QSize>
#include <QString>
#include <QStyledItemDelegate>
#include <functional>

class QPainter;

/**
 * @brief Paints one theme slot card in the Customize Theme grid.
 *
 * Reads only the style option palette/font and model roles; filesystem access
 * happens through the injectable preview provider owned by the dialog.
 */
class ThemeSlotCardDelegate : public QStyledItemDelegate
{
public:
    /// Model data roles shared with the slot model.
    enum DataRole
    {
        SlotIdRole = Qt::UserRole + 1,
        GroupLabelRole,
        OverriddenRole,
        SchemeOnlyRole,
        PreviewPathRole,
        MissingRole,
    };

    /// Whether a slot only ships one scheme variant.
    enum class SchemeOnly
    {
        None,
        DarkOnly,
        LightOnly,
    };

    /// Returns a preview pixmap for a resolved path at a logical target size.
    using PreviewProvider = std::function<QPixmap(const QString &previewPath, const QSize &logicalSize, qreal dpr)>;

    explicit ThemeSlotCardDelegate(QObject *parent = nullptr);

    /** @brief Supplies the dialog-owned preview cache callback. */
    void setPreviewProvider(PreviewProvider provider);

    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;

    /** @brief Badge text for a slot with overlay files (ThemeSlotCardDelegate context). */
    static QString changedText();
    /** @brief Badge text for a slot without overlay files (ThemeSlotCardDelegate context). */
    static QString defaultText();
    /** @brief Preview placeholder for an absent slot (ThemeSlotCardDelegate context). */
    static QString missingText();
    /** @brief Preview placeholder for an unreadable asset (ThemeSlotCardDelegate context). */
    static QString unavailableText();
    /** @brief Scheme note for a dark-only slot (ThemeSlotCardDelegate context). */
    static QString darkOnlyNote();
    /** @brief Scheme note for a light-only slot (ThemeSlotCardDelegate context). */
    static QString lightOnlyNote();

private:
    PreviewProvider previewProvider;
};

#endif // THEME_CUSTOMIZER_SLOT_DELEGATE_H
