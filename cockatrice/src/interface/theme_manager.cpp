#include "theme_manager.h"

#include "../../client/settings/cache_settings.h"
#include "pixel_map_generator.h"
#include "theme_config.h"
#include "theme_icon_ink.h"

#include <QApplication>
#include <QChar>
#include <QColor>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFlags>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QIODevice>
#include <QLatin1Char>
#include <QList>
#include <QMap>
#include <QMessageLogger>
#include <QMetaEnum>
#include <QPalette>
#include <QPixmap>
#include <QPixmapCache>
#include <QSharedPointer>
#include <QString>
#include <QStringList>
#include <QStringLiteral>
#include <QStyle>
#include <QStyleFactory>
#include <QStyleHints>
#include <QTextStream>
#include <QWidget>
#include <Qt>
#include <QtGlobal>
#include <libcockatrice/settings/paths_settings.h>
#include <qlogging.h>
#include <qnumeric.h>

#define SYSTEM_THEME_NAME "System"
#define LEGACY_SYSTEM_THEME_NAME "Default"
#define FUSION_THEME_NAME "Fusion"
#define STYLE_CSS_NAME "style.css"
#define HANDZONE_BG_NAME "handzone"
#define PLAYERZONE_BG_NAME "playerzone"
#define STACKZONE_BG_NAME "stackzone"
#define TABLEZONE_BG_NAME "tablezone"
static const QColor HANDZONE_BG_DEFAULT = QColor(80, 100, 50);
static const QColor TABLEZONE_BG_DEFAULT = QColor(70, 50, 100);
static const QColor PLAYERZONE_BG_DEFAULT = QColor(200, 200, 200);
static const QColor STACKZONE_BG_DEFAULT = QColor(113, 43, 43);
static const QStringList DEFAULT_RESOURCE_PATHS = {":/resources"};

struct PaletteColorInfo
{
    QPalette::ColorGroup group;
    QPalette::ColorRole role;
    QColor color;
};

[[maybe_unused]] static inline QList<PaletteColorInfo> queryAllPaletteColors(const QPalette &palette = qApp->palette())
{
    QList<PaletteColorInfo> colors;

    // Iterate through relevant color groups (Active, Disabled, Inactive)
    const QList<QPalette::ColorGroup> groups = {QPalette::Active, QPalette::Disabled, QPalette::Inactive};

    for (auto group : groups) {
        // Iterate through all color roles (excluding NoRole and NColorRoles)
        for (int r = 0; r < QPalette::NColorRoles; ++r) {
            auto role = static_cast<QPalette::ColorRole>(r);
            if (role == QPalette::NoRole) {
                continue;
            }

            PaletteColorInfo info;
            info.group = group;
            info.role = role;
            info.color = palette.color(group, role);
            colors.append(info);
        }
    }

    return colors;
}

// Pretty print version
[[maybe_unused]] static inline void printPaletteColors(const QPalette &palette = qApp->palette())
{
    QMetaEnum groupEnum = QMetaEnum::fromType<QPalette::ColorGroup>();
    QMetaEnum roleEnum = QMetaEnum::fromType<QPalette::ColorRole>();

    const QList<QPalette::ColorGroup> groups = {QPalette::Active, QPalette::Disabled, QPalette::Inactive};

    for (auto group : groups) {
        qInfo() << "\n===========" << groupEnum.valueToKey(group) << "===========";

        for (int r = 0; r < QPalette::NColorRoles; ++r) {
            auto role = static_cast<QPalette::ColorRole>(r);
            if (role == QPalette::NoRole) {
                continue;
            }

            QColor color = palette.color(group, role);
            qInfo().nospace() << qPrintable(QString("%1").arg(roleEnum.valueToKey(role), -20)) << " : "
                              << qPrintable(color.name(QColor::HexArgb)) << " (RGBA: " << color.red() << ", "
                              << color.green() << ", " << color.blue() << ", " << color.alpha() << ")";
        }
    }
}

static QString usableDefaultStyle(const QString &style)
{
    // Only the OS/default ("System") style is sanitized: the Windows 11 and
    // Windows Vista native styles are broken (dragging cards across zones can
    // shrink the board to a tiny grey window that is unfixable without
    // rejoining), so a "System" choice falls through to the built-in "windows"
    // style (QWindowsStyle) instead. They remain selectable by hand, where the
    // settings page warns about them.
    if (style.compare("windows11", Qt::CaseInsensitive) == 0 ||
        style.compare("windowsvista", Qt::CaseInsensitive) == 0) {
        return QStringLiteral("windows");
    }
    return style;
}

static void registerBundledFonts()
{
    // Shipped with the client so the Fusion theme can name Fira Sans without
    // relying on it being installed system-wide.
    const QStringList fontFiles = {
        QStringLiteral(":/resources/fonts/FiraSans-Regular.ttf"),
        QStringLiteral(":/resources/fonts/FiraSans-Italic.ttf"),
        QStringLiteral(":/resources/fonts/FiraSans-Bold.ttf"),
        QStringLiteral(":/resources/fonts/FiraSans-BoldItalic.ttf"),
    };
    for (const QString &fontFile : fontFiles) {
        if (QFontDatabase::addApplicationFont(fontFile) < 0) {
            qCWarning(ThemeManagerLog) << "Could not register bundled font:" << fontFile;
        }
    }
}

ThemeManager::ThemeManager(QObject *parent) : QObject(parent)
{
    registerBundledFonts();
    defaultStyleName = usableDefaultStyle(qApp->style()->objectName());
    // Capture the untouched application palette and font before any theme is
    // applied.
    defaultPalette = qApp->palette();
    defaultFont = qApp->font();
    ensureThemeDirectoryExists();
#if (QT_VERSION >= QT_VERSION_CHECK(6, 5, 0))
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, [this] {
        // Reload so scheme-qualified assets and palettes follow the OS, but do
        // NOT recapture defaultPalette: qApp->palette() already carries the
        // currently-applied theme palette at this point, so recapturing it
        // would contaminate the base for every later theme switch.
        themeChangedSlot();
    });
#endif
    connect(&SettingsCache::instance(), &SettingsCache::themeChanged, this, &ThemeManager::themeChangedSlot);
    themeChangedSlot();
}

// Copy every file of sourceDir into targetDir without ever overwriting an
// existing file, recursing into subdirectories (zones/, backgrounds/, ...).
// Returns false as soon as an entry could not be copied, leaving the source
// untouched so the caller can retry later.
static bool mergeDirWithoutOverwrite(const QString &sourceDir, const QString &targetDir)
{
    const QDir target(targetDir);
    bool merged = true;

    const QDir::Filters filters = QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden;
    for (const QFileInfo &entry : QDir(sourceDir).entryInfoList(filters)) {
        const QString targetEntry = target.absoluteFilePath(entry.fileName());
        if (entry.isDir()) {
            if (!QDir().mkpath(targetEntry) || !mergeDirWithoutOverwrite(entry.absoluteFilePath(), targetEntry)) {
                merged = false;
            }
        } else if (!target.exists(entry.fileName()) && !QFile::copy(entry.absoluteFilePath(), targetEntry)) {
            qCWarning(ThemeManagerLog) << "Could not migrate theme file:" << entry.absoluteFilePath();
            merged = false;
        }
    }

    return merged;
}

void ThemeManager::migrateLegacyThemeDir(const QString &themesPath, const QString &currentThemeName)
{
    const QString legacyPath = QDir(themesPath).absoluteFilePath(LEGACY_SYSTEM_THEME_NAME);
    if (!QDir(legacyPath).exists()) {
        return;
    }

    // Only the renamed theme's own directory is migrated. A user sitting on a
    // different theme may well have hand-made a "Default" folder of their own,
    // and silently folding it into "System" would be rude. The check accepts
    // both the pre-rename name and the post-rename one, since a user who
    // already ran the rename keeps their settings on "System" while their
    // customised directory is still called "Default".
    if (currentThemeName != LEGACY_SYSTEM_THEME_NAME && currentThemeName != SYSTEM_THEME_NAME) {
        return;
    }

    const QString targetPath = QDir(themesPath).absoluteFilePath(SYSTEM_THEME_NAME);
    if (!QDir(targetPath).exists() && QDir().rename(legacyPath, targetPath)) {
        qCInfo(ThemeManagerLog) << "Migrated customised theme directory" << LEGACY_SYSTEM_THEME_NAME << "to"
                                << SYSTEM_THEME_NAME;
        return;
    }

    // The rename is only possible when the target does not exist yet. When it
    // does (a partial earlier upgrade, or a user who re-customised the theme
    // after the rename), fall back to merging so nothing is lost: existing
    // "System" files win, legacy files only fill gaps. Because every legacy
    // file either already exists at the target or is copied there, removing
    // the legacy directory afterwards cannot drop user data.
    if (!mergeDirWithoutOverwrite(legacyPath, targetPath)) {
        qCWarning(ThemeManagerLog) << "Could not fully migrate theme directory" << legacyPath << "; keeping it for a"
                                   << "later retry";
        return;
    }
    if (!QDir(legacyPath).removeRecursively()) {
        qCWarning(ThemeManagerLog) << "Migrated theme directory but could not remove the legacy one:" << legacyPath;
        return;
    }
    qCInfo(ThemeManagerLog) << "Merged customised theme directory" << LEGACY_SYSTEM_THEME_NAME << "into"
                            << SYSTEM_THEME_NAME;
}

void ThemeManager::ensureThemeDirectoryExists()
{
    auto &settings = SettingsCache::instance();

    // Carry the user's theme customisations (zone graphics, stylesheets,
    // palettes, theme.cfg) across before the stored name is rewritten.
    migrateLegacyThemeDir(settings.paths().getThemesPath(), settings.getThemeName());

    // Migrate the old "Default" theme name to "System"
    if (settings.getThemeName() == LEGACY_SYSTEM_THEME_NAME) {
        settings.setThemeName(SYSTEM_THEME_NAME);
    }

    if (settings.getThemeName().isEmpty() || !getAvailableThemes().contains(settings.getThemeName())) {
        qCInfo(ThemeManagerLog) << "Theme name not set, setting default value";
        settings.setThemeName(FUSION_THEME_NAME);
    }
}

bool ThemeManager::isDarkMode(const QString &themeDirPath) const
{
    // The theme directory is always named after the theme, so the shipped
    // fallback for a user directory that carries no theme.cfg is the same-named
    // directory under the system themes base path — mirroring the font and
    // palette fallbacks. A resolved directory that does not exist yet is a stock
    // theme (getAvailableThemes() maps System/Fusion to a user path that
    // writableThemeDir() only creates on save), so it keeps following the OS
    // instead of inheriting a shipped ColorScheme such as Dark.
    const QString systemThemeDir = QDir(bundledThemesBasePath()).absoluteFilePath(QFileInfo(themeDirPath).fileName());
    const ThemeConfig themeConfig = loadColorSchemeConfig(themeDirPath, systemThemeDir);
    if (themeConfig.colorScheme.compare("Dark", Qt::CaseInsensitive) == 0) {
        return true;
    }
    if (themeConfig.colorScheme.compare("Light", Qt::CaseInsensitive) == 0) {
        return false;
    } else {
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
        bool osDark = (QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark);
#else
        bool osDark = false;
#endif
        return osDark;
    }
}

namespace
{
QString findThemeAssetInDir(const QString &dirPath, const QString &stem)
{
    // Probe order mirrors tryLoadImage: a theme may override the default SVG
    // with a raster of the same stem, so raster wins over SVG within a stem.
    static const QStringList formats = {QStringLiteral(".png"), QStringLiteral(".jpg"), QStringLiteral(".jpeg"),
                                        QStringLiteral(".svg")};
    for (const QString &format : formats) {
        const QString relativeName = stem + format;
        if (QFileInfo::exists(QDir(dirPath).absoluteFilePath(relativeName))) {
            return relativeName;
        }
    }
    return QString();
}
} // namespace

QString ThemeManager::schemeVariantPath(QStringView prefix) const
{
    const QString scheme = isDarkMode(currentThemePath) ? QStringLiteral("dark") : QStringLiteral("light");
    const QString variantStem = prefix.toString() + QLatin1Char('-') + scheme;
    const QStringList searchDirs = QDir::searchPaths(QStringLiteral("theme"));
    for (const QString &dirPath : searchDirs) {
        const QString variant = findThemeAssetInDir(dirPath, variantStem);
        if (!variant.isEmpty()) {
            return variant;
        }
    }
    return QString();
}

QString ThemeManager::assetPath(QStringView prefix) const
{
    // Directory priority beats scheme qualification and format order: a plain
    // file in the user theme directory shadows a variant in the bundled
    // directory, while within one directory the active-scheme variant beats
    // the plain asset. Both return the resolved path including its extension
    // so callers can load it directly.
    const QString scheme = isDarkMode(currentThemePath) ? QStringLiteral("dark") : QStringLiteral("light");
    const QString variantStem = prefix.toString() + QLatin1Char('-') + scheme;
    const QString plainStem = prefix.toString();
    const QStringList searchDirs = QDir::searchPaths(QStringLiteral("theme"));
    for (const QString &dirPath : searchDirs) {
        const QString variant = findThemeAssetInDir(dirPath, variantStem);
        if (!variant.isEmpty()) {
            return variant;
        }
        const QString plain = findThemeAssetInDir(dirPath, plainStem);
        if (!plain.isEmpty()) {
            return plain;
        }
    }
    return plainStem;
}

// Probe whether a directory is truly writable by trying to create and remove a
// temporary file. QFileInfo::isWritable() on a directory is unreliable (notably
// on Windows where UAC VirtualStore can make a system dir appear writable).
bool ThemeManager::isDirReallyWritable(const QString &dirPath)
{
    const QString probe = QDir(dirPath).absoluteFilePath(".cockatrice_write_test");
    QFile f(probe);
    if (!f.open(QIODevice::WriteOnly)) {
        return false;
    }
    f.close();
    f.remove();
    return true;
}

QString ThemeManager::writableThemeDir(const QString &themeName)
{
    // All theme writes go to the user themes directory regardless of whether
    // the resolved (system) theme directory happens to be writable. Even when a
    // write would succeed in-place, routing it to the user directory keeps the
    // install intact and guarantees changes survive upgrades.
    const QString dirPath = QDir(SettingsCache::instance().paths().getThemesPath()).absoluteFilePath(themeName);
    if (!QDir().mkpath(dirPath)) {
        qWarning() << "Failed to create theme save directory:" << dirPath;
    }
    return dirPath;
}

// System (read-only) themes location, relative to the application binary.
QString ThemeManager::bundledThemesBasePath()
{
    QString base = qApp->applicationDirPath();
#ifdef Q_OS_MACOS
    base += "/../Resources/themes";
#elif defined(Q_OS_WIN)
    base += "/themes";
#else // linux
    base += "/../share/cockatrice/themes";
#endif
    return base;
}

QStringList ThemeManager::themeDirsFor(const QString &themeName)
{
    QStringList dirs;
    const QString userDir = QDir(SettingsCache::instance().paths().getThemesPath()).absoluteFilePath(themeName);
    if (QFileInfo(userDir).isDir()) {
        dirs.append(userDir);
    }
    const QString bundledDir = QDir(bundledThemesBasePath()).absoluteFilePath(themeName);
    if (QFileInfo(bundledDir).isDir()) {
        dirs.append(bundledDir);
    }
    return dirs;
}

QStringMap &ThemeManager::getAvailableThemes()
{
    QDir dir;
    availableThemes.clear();

    // load themes from user profile dir
    dir.setPath(SettingsCache::instance().paths().getThemesPath());

    availableThemes.insert(SYSTEM_THEME_NAME, dir.absoluteFilePath("System"));
    availableThemes.insert(FUSION_THEME_NAME, dir.absoluteFilePath("Fusion"));

    for (QString themeName : dir.entryList(QDir::AllDirs | QDir::NoDotAndDotDot, QDir::Name)) {
        if (!availableThemes.contains(themeName)) {
            availableThemes.insert(themeName, dir.absoluteFilePath(themeName));
        }
    }

    // Load themes from Cockatrice system dir
    dir.setPath(bundledThemesBasePath());

    for (QString themeName : dir.entryList(QDir::AllDirs | QDir::NoDotAndDotDot, QDir::Name)) {
        if (!availableThemes.contains(themeName)) {
            availableThemes.insert(themeName, dir.absoluteFilePath(themeName));
        }
    }

    return availableThemes;
}

QBrush ThemeManager::loadBrush(QString fileName, QColor fallbackColor)
{
    QBrush brush;
    QPixmap tmp = QPixmap("theme:" + assetPath(QStringLiteral("zones/") + fileName));
    if (tmp.isNull()) {
        brush.setColor(fallbackColor);
        brush.setStyle(Qt::SolidPattern);
    } else {
        brush.setTexture(tmp);
    }

    return brush;
}

QBrush ThemeManager::loadExtraBrush(QString fileName, QBrush &fallbackBrush)
{
    QBrush brush;
    QPixmap tmp = QPixmap("theme:" + assetPath(QStringLiteral("zones/") + fileName));

    if (tmp.isNull()) {
        brush = fallbackBrush;
    } else {
        brush.setTexture(tmp);
    }

    return brush;
}

ThemeConfig ThemeManager::loadGlobalConfig(const QString &themeDirPath)
{
    return ThemeConfig::fromThemeDir(themeDirPath);
}

bool ThemeManager::saveGlobalConfig(const QString &themeDirPath, const ThemeConfig &cfg)
{
    return cfg.save(themeDirPath);
}

ThemeConfig ThemeManager::loadDefaultThemeConfig(const QString &themeDirPath, const QString &systemThemeDirPath)
{
    if (themeDirPath.isEmpty()) {
        return {};
    }

    // The shipped theme.cfg may live in the system theme directory rather than
    // the resolved (user) directory. A user directory that only holds a seeded
    // fonts.toml (or a saved palette) must still inherit the shipped style and
    // colour scheme instead of shadowing them with an empty config.
    if (QFileInfo::exists(QDir(themeDirPath).absoluteFilePath("theme.cfg"))) {
        return ThemeConfig::fromThemeDir(themeDirPath);
    }
    return ThemeConfig::fromThemeDir(systemThemeDirPath);
}

ThemeConfig ThemeManager::loadColorSchemeConfig(const QString &themeDirPath, const QString &systemThemeDirPath)
{
    // Only an existing user directory is layered on the shipped theme: it can
    // hold seeded files (fonts.toml, a saved palette) without a theme.cfg of its
    // own, so it inherits the shipped style and colour scheme. A directory that
    // does not exist yet means the user has never customised this theme, and
    // inheriting a shipped Dark scheme there would override the OS preference on
    // a fresh profile.
    if (themeDirPath.isEmpty() || !QFileInfo(themeDirPath).isDir()) {
        return {};
    }
    return loadDefaultThemeConfig(themeDirPath, systemThemeDirPath);
}

QString ThemeManager::themeStyleSheetPath(const QString &themeDirPath, const QString &systemThemeDirPath, bool dark)
{
    const QString schemeCss = QFileInfo(QStringLiteral(STYLE_CSS_NAME)).completeBaseName() + QLatin1Char('-') +
                              (dark ? QStringLiteral("dark") : QStringLiteral("light")) + QStringLiteral(".css");

    // Scheme-qualified stylesheet first, plain style.css as the super fallback,
    // both inside the resolved (user) directory before the shipped one. A user
    // directory holding only fonts.toml therefore keeps the shipped styling.
    const QStringList candidateDirs = {themeDirPath, systemThemeDirPath};
    const QStringList candidateNames = {schemeCss, QString(STYLE_CSS_NAME)};
    for (const QString &dirPath : candidateDirs) {
        if (dirPath.isEmpty()) {
            continue;
        }
        for (const QString &name : candidateNames) {
            const QString path = QDir(dirPath).absoluteFilePath(name);
            if (QFileInfo::exists(path)) {
                return path;
            }
        }
    }
    return {};
}

PaletteConfig ThemeManager::loadPaletteConfig(const QString &themeDirPath, const QString &colorScheme)
{
    if (themeDirPath.isEmpty()) {
        return {};
    }
    return PaletteConfig::fromScheme(themeDirPath, colorScheme);
}

bool ThemeManager::savePaletteConfig(const QString &themeDirPath, const QString &colorScheme, const PaletteConfig &cfg)
{
    if (themeDirPath.isEmpty()) {
        return false;
    }

    QDir dir(themeDirPath);
    if (!dir.exists()) {
        dir.mkpath(".");
    }

    QFile f(dir.absoluteFilePath(PaletteConfig::fileName(colorScheme)));
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        return false;
    }

    QTextStream(&f) << cfg.toToml();
    return true;
}

PaletteConfig ThemeManager::loadDefaultPaletteConfig(const QString &themeDirPath,
                                                     const QString &themeName,
                                                     const QString &colorScheme)
{
    PaletteConfig cfg = PaletteConfig::fromDefault(themeDirPath, colorScheme);
    if (!cfg.hasPalette()) {
        // The shipped default may live in the system theme directory rather
        // than the resolved (user) theme directory, so built-in themes still
        // get their curated defaults.
        cfg = PaletteConfig::fromDefault(QDir(bundledThemesBasePath()).absoluteFilePath(themeName), colorScheme);
    }
    return cfg;
}

FontConfig ThemeManager::loadFontConfig(const QString &themeDirPath)
{
    if (themeDirPath.isEmpty()) {
        return {};
    }
    return FontConfig::fromThemeDir(themeDirPath);
}

FontConfig ThemeManager::loadDefaultFontConfig(const QString &themeDirPath, const QString &themeName)
{
    FontConfig cfg = FontConfig::fromThemeDir(themeDirPath);
    if (!cfg.hasFonts()) {
        // The shipped fonts.toml may live in the system theme directory rather
        // than the resolved (user) theme directory, so built-in themes still
        // get their curated fonts.
        cfg = FontConfig::fromThemeDir(QDir(bundledThemesBasePath()).absoluteFilePath(themeName));
    }
    return cfg;
}

bool ThemeManager::saveFontConfig(const QString &themeDirPath, const FontConfig &cfg)
{
    if (themeDirPath.isEmpty()) {
        return false;
    }

    QDir dir(themeDirPath);
    if (!dir.exists()) {
        dir.mkpath(".");
    }

    QFile f(dir.absoluteFilePath(FontConfig::fileName()));
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        return false;
    }

    QTextStream(&f) << cfg.toToml();
    return true;
}

bool ThemeManager::commitPalette(const QString &themeDirPath, const QString &colorScheme, const PaletteConfig &cfg)
{
    if (!savePaletteConfig(themeDirPath, colorScheme, cfg)) {
        return false;
    }

    ThemeConfig globalCfg = ThemeConfig::fromThemeDir(themeDirPath);
    globalCfg.colorScheme = colorScheme;
    globalCfg.save(themeDirPath);

    return true;
}

void ThemeManager::setColorScheme(const QString &scheme)
{
    const QString dirPath = writableThemeDir(SettingsCache::instance().getThemeName());
    ThemeConfig cfg = ThemeConfig::fromThemeDir(dirPath);

    cfg.colorScheme = scheme;

    cfg.save(dirPath);
    reloadCurrentTheme();
}

void ThemeManager::setStyleName(const QString &styleName)
{
    const QString dirPath = writableThemeDir(SettingsCache::instance().getThemeName());
    ThemeConfig cfg = ThemeConfig::fromThemeDir(dirPath);

    cfg.styleName = styleName;

    cfg.save(dirPath);
    reloadCurrentTheme();
}

void ThemeManager::reloadCurrentTheme()
{
    themeChangedSlot();
}

void ThemeManager::previewPalette(const PaletteConfig &cfg, const QString &scheme)
{
    const QString themeName = SettingsCache::instance().getThemeName();
    const QString dirPath = getAvailableThemes().value(themeName);
    // Same shipped fallback as themeChangedSlot(): a user directory that only
    // holds seeded files must not preview the theme with its style reset.
    const QString sysPath = QDir(bundledThemesBasePath()).absoluteFilePath(themeName);
    const ThemeConfig themeCfg = loadDefaultThemeConfig(dirPath, sysPath);
    applyStyleAndPalette(themeName, themeCfg, cfg, scheme);
}

void ThemeManager::previewFonts(const FontConfig &cfg)
{
    currentFonts = cfg;

    // QApplication::setFont already sends a font change to every widget, so a
    // repolish pass is not needed for fonts (unlike the palette path).
    const auto it = cfg.fonts.constFind(AppFont::InterfaceDefault);
    if (it != cfg.fonts.constEnd()) {
        qApp->setFont(it.value());
    } else {
        // A config without InterfaceDefault means "no override": restore the
        // startup font instead of leaving the last preview applied.
        qApp->setFont(defaultFont);
    }

    emit fontsChanged();
}

void ThemeManager::applyStyleAndPalette(const QString &themeName,
                                        const ThemeConfig &themeCfg,
                                        const PaletteConfig &palCfg,
                                        const QString &activeScheme)
{
#if (QT_VERSION < QT_VERSION_CHECK(6, 5, 0))
    Q_UNUSED(activeScheme)
#endif
    QString styleName = themeCfg.styleName;
    if (styleName.isEmpty() || styleName.compare("System", Qt::CaseInsensitive) == 0) {
        if (themeName == FUSION_THEME_NAME) {
            styleName = "Fusion";
        } else {
            // "System" resolves through the guard, which steers the broken
            // Windows native styles to "windows". An explicitly chosen style
            // name is honored as-is.
            styleName = usableDefaultStyle(defaultStyleName);
        }
    }

    QStyle *style = QStyleFactory::create(styleName);
    if (!style) {
        style = QStyleFactory::create(usableDefaultStyle(defaultStyleName));
    }

    // Base palette
    QPalette base;
    if (styleName.compare("Fusion", Qt::CaseInsensitive) == 0) {
        base = style->standardPalette();
#if (QT_VERSION >= QT_VERSION_CHECK(6, 5, 0))
        if (activeScheme == "Dark") {
            base.setColor(QPalette::AlternateBase, QColor(53, 53, 53));
        }
#endif
    } else {
        // Use the pristine startup palette rather than qApp->palette(): the
        // latter may already carry a previously-applied custom (e.g. dark)
        // palette, which would otherwise persist when switching to a scheme
        // that supplies no palette of its own.
        base = defaultPalette;
    }

    // Overlay custom palette colours
    if (palCfg.hasPalette()) {
        base = palCfg.apply(base);
    }

    // Palette BEFORE style — setStyle() triggers a synchronous repolish of all
    // widgets immediately. If the palette isn't set yet at that point, every
    // widget gets polished against the stale colours, requiring a second apply
    // to fully resolve. Setting palette first means setStyle's repolish cascade
    // already sees the correct colours.
    qApp->setPalette(base);
    qApp->setStyle(style);

    currentAppColors = palCfg.appColors;

    // Force every widget to re-polish and repaint immediately rather than
    // waiting for natural expose events, which produces a patchwork of old
    // and new colours during a live preview.
    // Note: we do NOT call widget->setPalette(base) here — qApp->setPalette()
    // already propagates to all widgets that haven't explicitly overridden their
    // palette (WA_SetPalette not set). Calling it unconditionally would clobber
    // intentional per-widget palette customisations across the whole app.
    for (QWidget *widget : qApp->allWidgets()) {
        style->unpolish(widget);
        style->polish(widget);
        widget->update();
    }

    // Palette-only previews do not run themeChangedSlot(), so drop snapshots
    // generated under the previous palette here as well.
    clearPixmapGeneratorCaches();
    emit paletteChanged();
}

QColor ThemeManager::appColor(AppColor::Role role) const
{
    const auto it = currentAppColors.constFind(role);
    if (it != currentAppColors.constEnd()) {
        return it.value();
    }

    // QPalette::Accent was introduced in Qt 6.6 and several shipped palettes
    // set it to a value barely distinguishable from Window, so it is not a
    // reliable accent source. The selection highlight is the stable accent
    // (Accent defaults to Highlight when unset), and deriving from it
    // unconditionally keeps every Qt version rendering identically.
    const QColor accent = qApp->palette().color(QPalette::Active, QPalette::Highlight);

    switch (role) {
        case AppColor::AccentStrong:
            return accent;
        case AppColor::AccentSoft: {
            constexpr int SOFT_SATURATION_PERCENT = 70;
            constexpr int SOFT_LIGHTNESS_OFFSET = 60;

            // Light end of the gradient: same hue, softened and lightened
            return QColor::fromHsl(qMax(0, accent.hslHue()),
                                   qBound(0, qRound(accent.hslSaturation() * SOFT_SATURATION_PERCENT / 100.0), 255),
                                   qBound(0, accent.lightness() + SOFT_LIGHTNESS_OFFSET, 255));
        }
        case AppColor::Icon:
        case AppColor::IconStrong:
        case AppColor::IconSoft: {
            // Legacy fallback for a theme written before the icon roles
            // existed, or one that deliberately leaves the neutral family
            // unauthored (System). No accent chroma is borrowed here: the
            // palette file that would carry it cannot know the platform scheme,
            // so neutral ink is the live WindowText held to the label floor.
            // The three levels are the ink rule this series shipped, applied
            // once here so authored roles never get recomputed at paint time.
            const QPalette &palette = qApp->palette();
            const QColor text = palette.color(QPalette::Active, QPalette::WindowText);
            const QColor surface = ThemeIconInk::harderSurface(palette.color(QPalette::Active, QPalette::Window),
                                                               palette.color(QPalette::Active, QPalette::Button), text);
            const QColor ink = ThemeIconInk::glyphInk(text, surface, accent, 0.0);
            switch (role) {
                case AppColor::IconStrong:
                    return ThemeIconInk::forEmphasis(ink, surface, IconEmphasis::Primary);
                case AppColor::IconSoft:
                    return ThemeIconInk::forEmphasis(ink, surface, IconEmphasis::Quiet);
                case AppColor::Icon:
                default:
                    return ink;
            }
        }
        case AppColor::Positive:
        case AppColor::PositiveStrong:
        case AppColor::PositiveSoft:
        case AppColor::Negative:
        case AppColor::NegativeStrong:
        case AppColor::NegativeSoft:
        case AppColor::Informational:
        case AppColor::InformationalStrong:
        case AppColor::InformationalSoft:
        case AppColor::Hidden:
        case AppColor::HiddenStrong:
        case AppColor::HiddenSoft:
        case AppColor::Marked:
        case AppColor::MarkedStrong:
        case AppColor::MarkedSoft:
        case AppColor::Movement:
        case AppColor::MovementStrong:
        case AppColor::MovementSoft:
            // Semantic colors are independent of the accent: a missing role must
            // not silently paint "remove" in the theme's highlight color.
            return defaultAppColor(role, isDarkModeActive());
    }

    return accent;
}

QFont ThemeManager::appFont(AppFont::Role role) const
{
    const auto it = currentFonts.fonts.constFind(role);
    if (it != currentFonts.fonts.constEnd()) {
        return it.value();
    }

    // Role fallbacks preserve the pre-theme defaults when no fonts.toml is
    // present: an unset role resolves to the application font. Surfaces that
    // hardcoded a different family ask for it explicitly: counter painters
    // through cardTextFont(), the deck view headers and printed deck list
    // through deckListFont(), the report dialogs through
    // report_utils::reportLogFont(). Only the family basis is fixed there;
    // sizes stay caller-side.
    return qApp->font();
}

bool ThemeManager::hasAppFont(AppFont::Role role) const
{
    return currentFonts.fonts.contains(role);
}

QFont ThemeManager::cardTextFont() const
{
    if (hasAppFont(AppFont::CardText)) {
        return appFont(AppFont::CardText);
    }
    QFont serifFont(QStringLiteral("Serif"));
    serifFont.setStyleHint(QFont::Serif);
    serifFont.setPointSize(12);
    return serifFont;
}

QFont ThemeManager::deckListFont() const
{
    if (hasAppFont(AppFont::DeckList)) {
        return appFont(AppFont::DeckList);
    }
    QFont serifFont(QStringLiteral("Serif"));
    serifFont.setStyleHint(QFont::Serif);
    return serifFont;
}

QFont ThemeManager::defaultAppFont(AppFont::Role /*role*/) const
{
    // No per-role scaling and no preview: an unset role resolves to the font
    // captured at startup, which is what the theme falls back to once the
    // editor closes.
    return defaultFont;
}

int ThemeManager::cardTextMaxSize() const
{
    // Resolved through FontConfig so the board and the font editor share one
    // representable range: a stored size the editor cannot show (e.g. a migrated
    // appearance/maxFontSize of 100) renders at the editor's maximum instead of
    // at a size the next save would silently rewrite.
    return currentFonts.resolvedCardTextMaxSize();
}

int ThemeManager::cardTextMinSize() const
{
    return currentFonts.resolvedCardTextMinSize();
}

void ThemeManager::themeChangedSlot()
{
    QString themeName = SettingsCache::instance().getThemeName();
    QString dirPath = getAvailableThemes().value(themeName);
    currentThemePath = dirPath;
    QDir dir(dirPath);
    const QString sysPath = QDir(bundledThemesBasePath()).absoluteFilePath(themeName);

    // CSS — prefer the scheme-qualified stylesheet (style-dark.css /
    // style-light.css) when present, else the plain style.css as fallback.
    // A user theme directory that only carries seeded files falls back to the
    // shipped stylesheet of the same theme.
    const bool darkMode = isDarkMode(dirPath);
    const QString styleSheetPath = themeStyleSheetPath(dirPath, sysPath, darkMode);
    qApp->setStyleSheet(styleSheetPath.isEmpty() ? QString() : "file:///" + styleSheetPath);

    // load theme.cfg for style + scheme preference, falling back to the shipped
    // theme directory when the user copy does not carry one
    ThemeConfig themeCfg = loadDefaultThemeConfig(dirPath, sysPath);

    // Resolve active scheme:
    // theme.cfg says Dark/Light → use that
    // theme.cfg says System or is absent → follow the OS
    QString activeScheme = darkMode ? "Dark" : "Light";

    // ── Load palette: custom first, then theme default ────────────────────
    PaletteConfig palette = PaletteConfig::fromScheme(dirPath, activeScheme);
    const PaletteConfig themeDefault = ThemeManager::loadDefaultPaletteConfig(dirPath, themeName, activeScheme);
    if (palette.hasPalette()) {
        // A custom palette written before [AppColors] existed carries no app
        // colors; merge the theme's shipped defaults so the identity colors
        // survive (hasPalette() counts an app-colors-only file as a palette,
        // so those are kept wholesale and never reach here empty).
        for (auto it = themeDefault.appColors.cbegin(); it != themeDefault.appColors.cend(); ++it) {
            if (!palette.appColors.contains(it.key())) {
                palette.appColors.insert(it.key(), it.value());
            }
        }
    } else {
        palette = themeDefault;
    }

    applyStyleAndPalette(themeName, themeCfg, palette, activeScheme);

    // ── Load fonts: shared per theme, no light/dark split ───────────────────
    FontConfig fonts = loadDefaultFontConfig(dirPath, themeName);
    currentFonts = fonts;
    const auto fontIt = currentFonts.fonts.constFind(AppFont::InterfaceDefault);
    if (fontIt != currentFonts.fonts.constEnd()) {
        qApp->setFont(fontIt.value());
    } else {
        // No theme font: restore the pristine application font captured at
        // startup, so a reverted preview cannot leak into the live theme.
        qApp->setFont(defaultFont);
    }
    emit fontsChanged();

    QStringList resources;
    if (!dirPath.isEmpty()) {
        resources << dir.absolutePath();
    }

    // When the resolved dir is a user copy (e.g. user/<theme>), also
    // include the system theme dir as a fallback so shipped assets like
    // zones/*.png and style.css still resolve for themes that ship only
    // those files (e.g. Leather, Plasma, Fabric, VelvetMarble).
    if (sysPath != dirPath && QDir(sysPath).exists()) {
        resources << sysPath;
    }

    resources << DEFAULT_RESOURCE_PATHS;

    QDir::setSearchPaths("theme", resources);

    brushes[Role::Hand] = loadBrush(HANDZONE_BG_NAME, HANDZONE_BG_DEFAULT);

    brushes[Role::Table] = loadBrush(TABLEZONE_BG_NAME, TABLEZONE_BG_DEFAULT);

    brushes[Role::Player] = loadBrush(PLAYERZONE_BG_NAME, PLAYERZONE_BG_DEFAULT);

    brushes[Role::Stack] = loadBrush(STACKZONE_BG_NAME, STACKZONE_BG_DEFAULT);
    for (auto &brushCache : brushesCache) {
        brushCache.clear();
    }

    QPixmapCache::clear();
    clearPixmapGeneratorCaches();

    emit themeChanged();
}

static QString roleBgName(ThemeManager::Role role)
{
    switch (role) {
        case ThemeManager::Hand:
            return HANDZONE_BG_NAME;

        case ThemeManager::Player:
            return PLAYERZONE_BG_NAME;

        case ThemeManager::Stack:
            return STACKZONE_BG_NAME;

        case ThemeManager::Table:
            return TABLEZONE_BG_NAME;

        default:
            Q_ASSERT(false);
            return {};
    }
}

QBrush &ThemeManager::getBgBrush(Role role)
{
    return brushes[role];
}

QBrush ThemeManager::getExtraBgBrush(Role role, int zoneId)
{
    if (zoneId <= 0) {
        return getBgBrush(role);
    }

    QBrushMap &brushCache = brushesCache[role];

    if (!brushCache.contains(zoneId)) {
        QBrush brush = loadExtraBrush(roleBgName(role) + QString::number(zoneId), getBgBrush(role));
        brushCache.insert(zoneId, brush);
        return brush;
    }

    return brushCache.value(zoneId);
}
