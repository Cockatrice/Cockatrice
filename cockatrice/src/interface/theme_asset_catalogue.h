/**
 * @file theme_asset_catalogue.h
 * @ingroup Interface
 */

#ifndef THEME_ASSET_CATALOGUE_H
#define THEME_ASSET_CATALOGUE_H

#include <QList>
#include <QSize>
#include <QString>
#include <QStringList>

/** @brief One editable theme asset slot. */
struct ThemeAssetSlot
{
    QString id;            ///< Stable asset prefix, e.g. "zones/handzone" or "icons/search".
    QString groupId;       ///< Catalogue group, e.g. "cardback", "zones", "art", "logo".
    QString label;         ///< Curated: translated display name; discovered: asset stem verbatim.
    bool schemeSplit;      ///< The asset convention carries -dark/-light variants for this slot.
    bool curated;          ///< Fixed curated slot vs discovered family member.
    QSize recommendedSize; ///< Curated recommended pixel size; invalid for discovered slots.
};

/**
 * @brief Read-only catalogue of theme asset slots and their files on disk.
 *
 * Constructed from an ordered list of search directories (first wins) so it is
 * independent of ThemeManager, SettingsCache and widgets.
 */
class ThemeAssetCatalogue
{
public:
    explicit ThemeAssetCatalogue(QStringList searchDirs);

    /** @brief All slots: curated in fixed order, then discovered family members. */
    QList<ThemeAssetSlot> allSlots() const;
    /** @brief Existing absolute paths for slotId across search dirs and variants. */
    QStringList filesFor(const QString &slotId) const;
    /** @brief Absolute path the theme would load for slotId in the given scheme. */
    QString previewPath(const QString &slotId, bool dark) const;
    /** @brief Whether any file exists for slotId. */
    bool has(const QString &slotId) const;

private:
    QStringList searchDirs;
    QList<ThemeAssetSlot> slotList;
};

#endif
