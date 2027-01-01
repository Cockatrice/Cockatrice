#include "theme_asset_catalogue.h"

#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QSet>
#include <QStringLiteral>
#include <utility>

namespace
{
const QStringList &assetFormats()
{
    static const QStringList formats = {QStringLiteral(".png"), QStringLiteral(".jpg"), QStringLiteral(".jpeg"),
                                        QStringLiteral(".svg")};
    return formats;
}

const QStringList &variantSuffixes()
{
    static const QStringList suffixes = {QString(), QStringLiteral("-dark"), QStringLiteral("-light")};
    return suffixes;
}

const QStringList &schemeSuffixes()
{
    static const QStringList suffixes = {QStringLiteral("-dark"), QStringLiteral("-light")};
    return suffixes;
}

struct DiscoveredFamily
{
    QString dir;     ///< Directory relative to each search directory.
    QString groupId; ///< Group the family's slots belong to.
};

const QList<DiscoveredFamily> &discoveredFamilies()
{
    static const QList<DiscoveredFamily> families = {
        DiscoveredFamily{.dir = QStringLiteral("icons"), .groupId = QStringLiteral("icons")},
        DiscoveredFamily{.dir = QStringLiteral("icons/mana"), .groupId = QStringLiteral("mana")},
        DiscoveredFamily{.dir = QStringLiteral("counters"), .groupId = QStringLiteral("counters")},
        DiscoveredFamily{.dir = QStringLiteral("phases"), .groupId = QStringLiteral("phases")},
        DiscoveredFamily{.dir = QStringLiteral("countries"), .groupId = QStringLiteral("countries")},
        DiscoveredFamily{.dir = QStringLiteral("usericons"), .groupId = QStringLiteral("usericons")},
    };
    return families;
}

QList<ThemeAssetSlot> curatedSlots()
{
    return {
        ThemeAssetSlot{.id = QStringLiteral("cardback"),
                       .groupId = QStringLiteral("cardback"),
                       .label = QCoreApplication::translate("ThemeAssetCatalogue", "Card back"),
                       .schemeSplit = true,
                       .curated = true,
                       .recommendedSize = QSize(750, 1050)},
        ThemeAssetSlot{.id = QStringLiteral("zones/handzone"),
                       .groupId = QStringLiteral("zones"),
                       .label = QCoreApplication::translate("ThemeAssetCatalogue", "Hand zone"),
                       .schemeSplit = true,
                       .curated = true,
                       .recommendedSize = QSize(256, 256)},
        ThemeAssetSlot{.id = QStringLiteral("zones/playerzone"),
                       .groupId = QStringLiteral("zones"),
                       .label = QCoreApplication::translate("ThemeAssetCatalogue", "Player zone"),
                       .schemeSplit = true,
                       .curated = true,
                       .recommendedSize = QSize(256, 256)},
        ThemeAssetSlot{.id = QStringLiteral("zones/stackzone"),
                       .groupId = QStringLiteral("zones"),
                       .label = QCoreApplication::translate("ThemeAssetCatalogue", "Stack zone"),
                       .schemeSplit = true,
                       .curated = true,
                       .recommendedSize = QSize(256, 256)},
        ThemeAssetSlot{.id = QStringLiteral("zones/tablezone"),
                       .groupId = QStringLiteral("zones"),
                       .label = QCoreApplication::translate("ThemeAssetCatalogue", "Table zone"),
                       .schemeSplit = true,
                       .curated = true,
                       .recommendedSize = QSize(256, 256)},
        ThemeAssetSlot{.id = QStringLiteral("backgrounds/home"),
                       .groupId = QStringLiteral("art"),
                       .label = QCoreApplication::translate("ThemeAssetCatalogue", "Home background"),
                       .schemeSplit = true,
                       .curated = true,
                       .recommendedSize = QSize(1920, 1080)},
        ThemeAssetSlot{.id = QStringLiteral("backgrounds/card_triplet"),
                       .groupId = QStringLiteral("art"),
                       .label = QCoreApplication::translate("ThemeAssetCatalogue", "Deck editor placeholder"),
                       .schemeSplit = false,
                       .curated = true,
                       .recommendedSize = QSize(250, 232)},
        ThemeAssetSlot{.id = QStringLiteral("backgrounds/placeholder_printing_selector"),
                       .groupId = QStringLiteral("art"),
                       .label = QCoreApplication::translate("ThemeAssetCatalogue", "Printing selector placeholder"),
                       .schemeSplit = false,
                       .curated = true,
                       .recommendedSize = QSize(173, 213)},
        ThemeAssetSlot{.id = QStringLiteral("cockatrice"),
                       .groupId = QStringLiteral("logo"),
                       .label = QCoreApplication::translate("ThemeAssetCatalogue", "App logo"),
                       .schemeSplit = false,
                       .curated = true,
                       .recommendedSize = QSize(300, 300)},
        ThemeAssetSlot{.id = QStringLiteral("cockatrice-logo-white"),
                       .groupId = QStringLiteral("logo"),
                       .label = QCoreApplication::translate("ThemeAssetCatalogue", "App logo (light)"),
                       .schemeSplit = false,
                       .curated = true,
                       .recommendedSize = QSize(300, 300)},
    };
}

QString stripSchemeSuffix(QString stem)
{
    for (const QString &suffix : schemeSuffixes()) {
        if (stem.endsWith(suffix)) {
            return stem.left(stem.size() - suffix.size());
        }
    }
    return stem;
}

bool hasHiddenComponent(const QString &relativePath)
{
    const QStringList parts = relativePath.split(QLatin1Char('/'), Qt::SkipEmptyParts);
    for (const QString &part : parts) {
        if (part.startsWith(QLatin1Char('.'))) {
            return true;
        }
    }
    return false;
}

bool isShadowedByMoreSpecificFamily(const QString &relativeToSearchDir,
                                    const DiscoveredFamily &family,
                                    const QList<DiscoveredFamily> &families)
{
    for (const DiscoveredFamily &other : families) {
        if (other.dir == family.dir || !other.dir.startsWith(family.dir + QLatin1Char('/'))) {
            continue;
        }
        if (relativeToSearchDir.startsWith(other.dir + QLatin1Char('/'))) {
            return true;
        }
    }
    return false;
}

QList<ThemeAssetSlot> discoveredSlots(const QStringList &searchDirs)
{
    const QList<DiscoveredFamily> &families = discoveredFamilies();
    QList<ThemeAssetSlot> result;

    for (const DiscoveredFamily &family : families) {
        QSet<QString> stems;
        for (const QString &searchDir : searchDirs) {
            const QString familyRoot = QDir(searchDir).absoluteFilePath(family.dir);
            if (!QFileInfo(familyRoot).isDir()) {
                continue;
            }

            QDirIterator it(familyRoot, QDir::Files | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
            while (it.hasNext()) {
                const QString filePath = it.next();
                const QFileInfo info = it.fileInfo();
                if (!info.isFile()) {
                    continue;
                }

                const QString relativeToSearchDir = QDir(searchDir).relativeFilePath(filePath);
                if (isShadowedByMoreSpecificFamily(relativeToSearchDir, family, families)) {
                    continue;
                }

                const QString relativeToFamily = QDir(familyRoot).relativeFilePath(filePath);
                if (hasHiddenComponent(relativeToFamily)) {
                    continue;
                }

                const QString extension = info.suffix();
                if (!assetFormats().contains(QStringLiteral(".") + extension)) {
                    continue;
                }

                QString stem = relativeToFamily.left(relativeToFamily.size() - extension.size() - 1);
                stem = stripSchemeSuffix(stem);
                if (stem.isEmpty()) {
                    continue;
                }
                stems.insert(stem);
            }
        }

        QStringList sortedStems = stems.values();
        sortedStems.sort();
        for (const QString &stem : sortedStems) {
            result.append(ThemeAssetSlot{.id = family.dir + QLatin1Char('/') + stem,
                                         .groupId = family.groupId,
                                         .label = stem,
                                         .schemeSplit = false,
                                         .curated = false,
                                         .recommendedSize = QSize()});
        }
    }

    return result;
}

QString findExistingFileInDir(const QString &dir, const QString &stem)
{
    for (const QString &format : assetFormats()) {
        const QString path = QDir(dir).absoluteFilePath(stem + format);
        if (QFileInfo::exists(path)) {
            return path;
        }
    }
    return QString();
}
} // namespace

ThemeAssetCatalogue::ThemeAssetCatalogue(QStringList dirs) : searchDirs(std::move(dirs))
{
    slotList = curatedSlots();
    slotList.append(discoveredSlots(searchDirs));
}

QList<ThemeAssetSlot> ThemeAssetCatalogue::allSlots() const
{
    return slotList;
}

QStringList ThemeAssetCatalogue::filesFor(const QString &slotId) const
{
    QStringList paths;
    QSet<QString> seen;
    for (const QString &dir : searchDirs) {
        for (const QString &suffix : variantSuffixes()) {
            const QString stem = slotId + suffix;
            for (const QString &format : assetFormats()) {
                const QString path = QDir(dir).absoluteFilePath(stem + format);
                if (QFileInfo::exists(path) && !seen.contains(path)) {
                    seen.insert(path);
                    paths.append(path);
                }
            }
        }
    }
    return paths;
}

QString ThemeAssetCatalogue::previewPath(const QString &slotId, bool dark) const
{
    // Search directories in priority order: a plain file in a higher-priority
    // directory beats a scheme variant in a lower-priority one, while within a
    // directory the active-scheme variant beats the plain asset.
    const QString variantStem = slotId + (dark ? QStringLiteral("-dark") : QStringLiteral("-light"));
    for (const QString &dir : searchDirs) {
        const QString variant = findExistingFileInDir(dir, variantStem);
        if (!variant.isEmpty()) {
            return variant;
        }
        const QString plain = findExistingFileInDir(dir, slotId);
        if (!plain.isEmpty()) {
            return plain;
        }
    }
    return QString();
}

bool ThemeAssetCatalogue::has(const QString &slotId) const
{
    return !filesFor(slotId).isEmpty();
}
