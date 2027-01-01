#include "theme_overlay.h"

#include "theme_asset_catalogue.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QIODevice>
#include <QList>
#include <QMap>
#include <QSaveFile>
#include <QTemporaryDir>
#include <utility>

namespace
{
const QStringList &assetFormats()
{
    static const QStringList formats = {QStringLiteral(".png"), QStringLiteral(".jpg"), QStringLiteral(".jpeg"),
                                        QStringLiteral(".svg")};
    return formats;
}

enum class MaterializedAssetRole
{
    None,
    Plain,
    Dark,
    Light,
};

struct MaterializedAssetKey
{
    QString slot;
    MaterializedAssetRole role = MaterializedAssetRole::None;
};

MaterializedAssetKey parseMaterializedAsset(const QString &relativePath)
{
    const QString suffix = QFileInfo(relativePath).suffix();
    if (suffix.isEmpty()) {
        return {};
    }
    const QString extension = QLatin1Char('.') + suffix;
    if (!assetFormats().contains(extension)) {
        return {};
    }

    QString stem = relativePath.left(relativePath.size() - extension.size());
    MaterializedAssetRole role = MaterializedAssetRole::Plain;
    if (stem.endsWith(QStringLiteral("-dark"))) {
        stem.chop(5);
        role = MaterializedAssetRole::Dark;
    } else if (stem.endsWith(QStringLiteral("-light"))) {
        stem.chop(6);
        role = MaterializedAssetRole::Light;
    }
    if (stem.isEmpty()) {
        return {};
    }
    return {stem, role};
}

struct MaterializedSlotSupply
{
    bool plain = false;
    bool dark = false;
    bool light = false;

    void record(MaterializedAssetRole role)
    {
        switch (role) {
            case MaterializedAssetRole::Plain:
                plain = true;
                break;
            case MaterializedAssetRole::Dark:
                dark = true;
                break;
            case MaterializedAssetRole::Light:
                light = true;
                break;
            case MaterializedAssetRole::None:
                break;
        }
    }

    void merge(const MaterializedSlotSupply &other)
    {
        plain = plain || other.plain;
        dark = dark || other.dark;
        light = light || other.light;
    }

    bool shadows(MaterializedAssetRole role) const
    {
        switch (role) {
            case MaterializedAssetRole::Plain:
                return plain;
            case MaterializedAssetRole::Dark:
                return plain || dark;
            case MaterializedAssetRole::Light:
                return plain || light;
            case MaterializedAssetRole::None:
                return false;
        }
        return false;
    }
};

struct MaterializedEntry
{
    QString sourcePath;
    QString relativePath;
    MaterializedAssetKey key;
};

struct MaterializedSource
{
    bool exists = false;
    QList<MaterializedEntry> entries;
};

const QStringList &variantSuffixes()
{
    static const QStringList suffixes = {QString(), QStringLiteral("-dark"), QStringLiteral("-light")};
    return suffixes;
}

bool isValidSlotId(const QString &slotId)
{
    if (slotId.isEmpty() || QDir::isAbsolutePath(slotId) || slotId.contains(QLatin1Char('\\'))) {
        return false;
    }
    const QString cleaned = QDir::cleanPath(slotId);
    if (cleaned != slotId || cleaned == QStringLiteral(".")) {
        return false;
    }
    const QStringList parts = cleaned.split(QLatin1Char('/'));
    for (const QString &part : parts) {
        if (part.isEmpty() || part == QStringLiteral(".") || part == QStringLiteral("..")) {
            return false;
        }
    }
    return true;
}

QString normalizedAbsolutePath(const QString &path)
{
    return QDir::cleanPath(QFileInfo(path).absoluteFilePath());
}

QString overlayPath(const QString &root, const QString &relativePath)
{
    return QDir(root).absoluteFilePath(relativePath);
}

bool readFileBytes(const QString &path, QByteArray &bytes)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }
    bytes = file.readAll();
    return file.error() == QFileDevice::NoError;
}

bool writeFileBytesAtomic(const QString &path, const QByteArray &bytes)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }
    if (file.write(bytes) != bytes.size()) {
        file.cancelWriting();
        return false;
    }
    return file.commit();
}
} // namespace

ThemeOverlay::ThemeOverlay(QString overlayDir, QStringList themeSearchDirs)
    : overlayDir(std::move(overlayDir)), themeSearchDirs(std::move(themeSearchDirs))
{
}

ThemeOverlay::~ThemeOverlay() = default;

QString ThemeOverlay::overlayRoot() const
{
    if (overlayDir.isEmpty()) {
        return {};
    }
    return normalizedAbsolutePath(overlayDir);
}

QStringList ThemeOverlay::overlayFiles(const QString &slotId) const
{
    QStringList files;
    const QString root = overlayRoot();
    if (root.isEmpty() || !isValidSlotId(slotId)) {
        return files;
    }

    for (const QString &suffix : variantSuffixes()) {
        for (const QString &format : assetFormats()) {
            const QString path = overlayPath(root, slotId + suffix + format);
            if (QFileInfo(path).isFile()) {
                files.append(path);
            }
        }
    }
    return files;
}

QStringList ThemeOverlay::conflictsForPort(const QString &slotId) const
{
    return overlayFiles(slotId);
}

bool ThemeOverlay::portSlot(const QString &slotId, const QStringList &sourceFiles, bool confirmed)
{
    const QString root = overlayRoot();
    if (root.isEmpty() || !isValidSlotId(slotId)) {
        return false;
    }

    QHash<QString, QString> relativeByBaseName;
    for (const QString &suffix : variantSuffixes()) {
        for (const QString &format : assetFormats()) {
            const QString relativePath = slotId + suffix + format;
            relativeByBaseName.insert(QFileInfo(relativePath).fileName(), relativePath);
        }
    }

    QMap<QString, QByteArray> desiredFiles;
    for (const QString &sourceFile : sourceFiles) {
        const auto relativeIt = relativeByBaseName.constFind(QFileInfo(sourceFile).fileName());
        if (relativeIt == relativeByBaseName.constEnd()) {
            continue;
        }
        const QString destination = overlayPath(root, relativeIt.value());
        if (desiredFiles.contains(destination)) {
            continue;
        }
        QByteArray bytes;
        if (!readFileBytes(sourceFile, bytes)) {
            return false;
        }
        desiredFiles.insert(destination, bytes);
    }
    if (desiredFiles.isEmpty()) {
        return false;
    }

    return writeSlotFiles(slotId, desiredFiles, confirmed);
}

bool ThemeOverlay::importSlotImage(const QString &slotId, const QString &sourceFile, bool confirmed)
{
    const QString root = overlayRoot();
    if (root.isEmpty() || !isValidSlotId(slotId) || sourceFile.isEmpty()) {
        return false;
    }
    const QFileInfo sourceInfo(sourceFile);
    if (!sourceInfo.isFile()) {
        return false;
    }
    const QString extension = sourceInfo.suffix().toLower();
    if (!assetFormats().contains(QStringLiteral(".") + extension)) {
        return false;
    }

    QByteArray bytes;
    if (!readFileBytes(sourceFile, bytes)) {
        return false;
    }

    QMap<QString, QByteArray> desiredFiles;
    desiredFiles.insert(overlayPath(root, slotId + QLatin1Char('.') + extension), bytes);
    return writeSlotFiles(slotId, desiredFiles, confirmed);
}

bool ThemeOverlay::writeSlotFiles(const QString &slotId, const QMap<QString, QByteArray> &desiredFiles, bool confirmed)
{
    if (desiredFiles.isEmpty() || overlayRoot().isEmpty() || !isValidSlotId(slotId)) {
        return false;
    }

    const QStringList existingFiles = overlayFiles(slotId);
    if (!confirmed && !existingFiles.isEmpty()) {
        return false;
    }

    for (const QString &existing : existingFiles) {
        if (desiredFiles.contains(existing)) {
            continue;
        }
        if (!backupBeforeMutation(existing) || !recordBeforeMutation(existing)) {
            return false;
        }
        if (!QFile::remove(existing)) {
            return false;
        }
    }

    for (auto it = desiredFiles.constBegin(); it != desiredFiles.constEnd(); ++it) {
        const QString &destination = it.key();
        if (!backupBeforeMutation(destination) || !recordBeforeMutation(destination)) {
            return false;
        }
        if (!ensureParentDir(destination)) {
            return false;
        }
        if (!writeFileAtomic(destination, it.value())) {
            return false;
        }
    }
    return true;
}

bool ThemeOverlay::resetSlot(const QString &slotId)
{
    if (!isValidSlotId(slotId)) {
        return false;
    }

    bool ok = true;
    const QStringList files = overlayFiles(slotId);
    for (const QString &path : files) {
        if (!recordBeforeMutation(path) || !QFile::remove(path)) {
            ok = false;
        }
    }
    pruneEmptyCreatedDirs();
    return ok;
}

bool ThemeOverlay::resetAll()
{
    const QString root = overlayRoot();
    if (root.isEmpty() || !QFileInfo(root).isDir()) {
        return true;
    }

    QStringList searchDirs;
    searchDirs.append(root);
    for (const QString &dir : themeSearchDirs) {
        if (!dir.isEmpty()) {
            searchDirs.append(dir);
        }
    }

    const ThemeAssetCatalogue catalogue(searchDirs);
    bool ok = true;
    const QList<ThemeAssetSlot> slotList = catalogue.allSlots();
    for (const ThemeAssetSlot &slot : slotList) {
        if (!resetSlot(slot.id)) {
            ok = false;
        }
    }
    return ok;
}

bool ThemeOverlay::beginSession()
{
    if (sessionActive) {
        return true;
    }
    if (overlayRoot().isEmpty()) {
        return false;
    }

    snapshotDir.reset(new QTemporaryDir());
    if (!snapshotDir->isValid()) {
        snapshotDir.reset();
        return false;
    }
    snapshotPaths.clear();
    absentPaths.clear();
    backedUpPaths.clear();
    createdDirs.clear();
    snapshotCounter = 0;
    rootCreatedInSession = !QFileInfo(overlayRoot()).isDir();
    sessionActive = true;
    return true;
}

bool ThemeOverlay::restoreSession()
{
    if (!sessionActive) {
        return false;
    }

    for (auto it = snapshotPaths.constBegin(); it != snapshotPaths.constEnd(); ++it) {
        if (it.value().isEmpty()) {
            continue;
        }
        QByteArray bytes;
        if (!readFileBytes(it.value(), bytes) || !writeFileAtomic(it.key(), bytes)) {
            return false;
        }
    }

    for (auto it = snapshotPaths.constBegin(); it != snapshotPaths.constEnd(); ++it) {
        if (!it.value().isEmpty()) {
            continue;
        }
        if (QFileInfo(it.key()).isFile() && !QFile::remove(it.key())) {
            return false;
        }
    }

    pruneEmptyCreatedDirs();

    snapshotPaths.clear();
    absentPaths.clear();
    backedUpPaths.clear();
    createdDirs.clear();
    snapshotCounter = 0;
    sessionActive = false;
    rootCreatedInSession = false;
    snapshotDir.reset();
    return true;
}

void ThemeOverlay::endSession()
{
    snapshotPaths.clear();
    absentPaths.clear();
    backedUpPaths.clear();
    createdDirs.clear();
    snapshotCounter = 0;
    sessionActive = false;
    rootCreatedInSession = false;
    snapshotDir.reset();
}

bool ThemeOverlay::hasSessionChanges() const
{
    return !snapshotPaths.isEmpty() || !createdDirs.isEmpty();
}

bool ThemeOverlay::materializeTheme(const QStringList &sourceDirs, const QString &destinationDir)
{
    if (destinationDir.isEmpty() || QFileInfo::exists(destinationDir)) {
        return false;
    }
    if (!QDir().mkpath(destinationDir)) {
        return false;
    }

    QList<MaterializedSource> sources;
    QList<QHash<QString, MaterializedSlotSupply>> supplies;
    sources.reserve(sourceDirs.size());
    supplies.reserve(sourceDirs.size());
    for (const QString &sourceDir : sourceDirs) {
        MaterializedSource source;
        QHash<QString, MaterializedSlotSupply> supply;
        if (QFileInfo(sourceDir).isDir()) {
            source.exists = true;
            const QDir sourceRoot(sourceDir);
            QDirIterator it(sourceDir, QDir::Files | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
            while (it.hasNext()) {
                const QString sourcePath = it.next();
                const QFileInfo info = it.fileInfo();
                if (!info.isFile()) {
                    continue;
                }
                if (info.fileName().endsWith(QStringLiteral(".bak"), Qt::CaseInsensitive)) {
                    continue;
                }
                const QString relativePath = sourceRoot.relativeFilePath(sourcePath);
                const MaterializedAssetKey key = parseMaterializedAsset(relativePath);
                if (key.role != MaterializedAssetRole::None) {
                    supply[key.slot].record(key.role);
                }
                source.entries.append({sourcePath, relativePath, key});
            }
        }
        sources.append(source);
        supplies.append(supply);
    }

    // What higher-priority directories supply for each slot, computed before
    // copying so a lower-priority file that would shadow a higher-priority
    // asset in a single-directory fork is skipped.
    QList<QHash<QString, MaterializedSlotSupply>> higherSupplies;
    higherSupplies.reserve(sourceDirs.size());
    QHash<QString, MaterializedSlotSupply> accumulated;
    for (int i = 0; i < sources.size(); ++i) {
        higherSupplies.append(accumulated);
        for (auto it = supplies.at(i).cbegin(); it != supplies.at(i).cend(); ++it) {
            accumulated[it.key()].merge(it.value());
        }
    }

    for (int i = sourceDirs.size() - 1; i >= 0; --i) {
        if (!sources.at(i).exists) {
            return false;
        }
        const auto &higher = higherSupplies.at(i);
        for (const MaterializedEntry &entry : sources.at(i).entries) {
            if (entry.key.role != MaterializedAssetRole::None) {
                const auto higherIt = higher.constFind(entry.key.slot);
                if (higherIt != higher.constEnd() && higherIt->shadows(entry.key.role)) {
                    continue;
                }
            }
            const QString destinationPath = QDir(destinationDir).absoluteFilePath(entry.relativePath);
            if (!QDir().mkpath(QFileInfo(destinationPath).absolutePath())) {
                return false;
            }
            QByteArray bytes;
            if (!readFileBytes(entry.sourcePath, bytes) || !writeFileBytesAtomic(destinationPath, bytes)) {
                return false;
            }
        }
    }
    return true;
}

bool ThemeOverlay::recordBeforeMutation(const QString &path)
{
    if (!sessionActive) {
        return true;
    }
    if (!snapshotDir || !snapshotDir->isValid()) {
        return false;
    }
    if (snapshotPaths.contains(path)) {
        return true;
    }

    if (!QFileInfo(path).isFile()) {
        snapshotPaths.insert(path, QString());
        absentPaths.insert(path);
        return true;
    }

    const QString snapshotPath =
        QDir(snapshotDir->path()).absoluteFilePath(QStringLiteral("%1.snap").arg(snapshotCounter++));
    if (!QFile::copy(path, snapshotPath)) {
        return false;
    }
    snapshotPaths.insert(path, snapshotPath);
    return true;
}

bool ThemeOverlay::backupBeforeMutation(const QString &path)
{
    if (!QFileInfo(path).isFile() || absentPaths.contains(path)) {
        return true;
    }

    const QString backupPath = path + QStringLiteral(".bak");
    if (backedUpPaths.contains(backupPath)) {
        return true;
    }

    QByteArray bytes;
    if (!readFileBytes(path, bytes)) {
        return false;
    }
    if (!recordBeforeMutation(backupPath) || !writeFileAtomic(backupPath, bytes)) {
        return false;
    }
    backedUpPaths.insert(backupPath);
    return true;
}

bool ThemeOverlay::ensureParentDir(const QString &filePath)
{
    const QString parent = QFileInfo(filePath).absolutePath();
    if (QDir(parent).exists()) {
        return true;
    }

    QStringList missingDirs;
    QString current = parent;
    while (!current.isEmpty() && !QDir(current).exists()) {
        missingDirs.prepend(current);
        const QString up = QFileInfo(current).absolutePath();
        if (up == current) {
            break;
        }
        current = up;
    }

    if (!QDir().mkpath(parent)) {
        return false;
    }
    if (sessionActive) {
        createdDirs.append(missingDirs);
    }
    return true;
}

bool ThemeOverlay::writeFileAtomic(const QString &filePath, const QByteArray &bytes)
{
    return writeFileBytesAtomic(filePath, bytes);
}

void ThemeOverlay::pruneEmptyCreatedDirs()
{
    for (int i = createdDirs.size() - 1; i >= 0; --i) {
        const QString &dir = createdDirs.at(i);
        if (!QDir(dir).exists() || QDir().rmdir(dir)) {
            createdDirs.removeAt(i);
        }
    }
    if (rootCreatedInSession) {
        const QString root = overlayRoot();
        if (!root.isEmpty() && QDir(root).exists()) {
            QDir().rmdir(root);
        }
    }
}
