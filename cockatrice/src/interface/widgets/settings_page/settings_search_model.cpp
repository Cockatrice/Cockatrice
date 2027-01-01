/**
 * @file settings_search_model.cpp
 * @brief Implementation of the settings search list model
 * @ingroup Dialogs
 */
#include "settings_search_model.h"

#include <QPair>
#include <QSharedPointer>
#include <QStringLiteral>
#include <QVariant>
#include <QWidget>
#include <algorithm>
#include <utility>

class QObject;

SettingsSearchModel::SettingsSearchModel(QObject *parent) : QAbstractListModel(parent)
{
}

void SettingsSearchModel::setPageNames(const QStringList &names)
{
    if (pageNames == names) {
        return;
    }
    pageNames = names;
    if (filterActive) {
        rebuildFilter();
    } else if (rowCount() > 0) {
        emit dataChanged(index(0), index(rowCount() - 1));
    }
}

void SettingsSearchModel::setSourceEntries(const QList<SettingsSearchEntry> &entries)
{
    beginResetModel();
    sourceEntries = entries;
    endResetModel();
    rebuildFilter();
}

void SettingsSearchModel::setFilterString(const QString &text)
{
    filterActive = !text.trimmed().isEmpty();
    if (filterActive) {
        filterQuery = text.trimmed();
        filterRegex =
            QRegularExpression(QRegularExpression::escape(filterQuery), QRegularExpression::CaseInsensitiveOption);
    }
    rebuildFilter();
}

bool SettingsSearchModel::isFilterActive() const
{
    return filterActive;
}

/**
 * @brief Calculates a relevance score for a single entry against the query
 *
 * Scoring priorities (highest to lowest):
 * 1. Label starts with query -> 100
 * 2. Label contains query    -> 80
 * 3. Group title starts with query -> 60
 * 4. Group title contains query    -> 40
 * 5. Full text or page name match  -> 20
 * 6. No match                -> 0 (excluded from results)
 */
int SettingsSearchModel::relevanceScore(const SettingsSearchEntry &entry) const
{
    const QString lowerQuery = filterQuery.toLower();

    // Label matches are most relevant
    const QString label = entry.widgetLabel.toLower();
    if (label.startsWith(lowerQuery)) {
        return 100;
    }
    if (label.contains(lowerQuery)) {
        return 80;
    }

    // Group title matches are next
    const QString group = entry.groupTitle.toLower();
    if (group.startsWith(lowerQuery)) {
        return 60;
    }
    if (group.contains(lowerQuery)) {
        return 40;
    }

    // Full text and page name matches are least relevant
    if (entry.fullSearchText.contains(filterRegex) || pageNames.value(entry.pageIndex).contains(filterRegex)) {
        return 20;
    }

    return 0;
}

void SettingsSearchModel::rebuildFilter()
{
    beginResetModel();
    filteredIndices.clear();

    if (!filterActive) {
        for (int i = 0; i < sourceEntries.size(); ++i) {
            filteredIndices.append(i);
        }
    } else {
        QList<QPair<int, int>> scored; // <score, index>
        for (int i = 0; i < sourceEntries.size(); ++i) {
            const SettingsSearchEntry &entry = sourceEntries[i];
            // Skip conditional settings that are currently disabled or hidden
            if (entry.widget && (!entry.widget->isEnabled() || entry.widget->isHidden())) {
                continue;
            }
            int score = relevanceScore(entry);
            if (score > 0) {
                scored.append({-score, i}); // negative for descending sort
            }
        }
        std::sort(scored.begin(), scored.end());
        for (const auto &pair : scored) {
            filteredIndices.append(pair.second);
        }
    }
    endResetModel();
}

int SettingsSearchModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return filteredIndices.size();
}

QVariant SettingsSearchModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= filteredIndices.size()) {
        return {};
    }

    const SettingsSearchEntry &entry = sourceEntries[filteredIndices[index.row()]];

    switch (role) {
        case EntryRole:
            return QVariant::fromValue(entry);
        case Qt::DisplayRole:
            return entry.widgetLabel;
        case Qt::ToolTipRole: {
            QStringList parts;
            const QString pageName = pageNames.value(entry.pageIndex);
            if (!pageName.isEmpty()) {
                parts.append(pageName);
            }
            if (!entry.groupTitle.isEmpty()) {
                parts.append(entry.groupTitle);
            }
            parts.append(entry.widgetLabel);
            return parts.join(QStringLiteral(" > "));
        }
        default:
            return {};
    }
}

SettingsSearchEntry SettingsSearchModel::entryForIndex(const QModelIndex &index) const
{
    if (!index.isValid() || index.row() >= filteredIndices.size()) {
        return {};
    }
    return sourceEntries[filteredIndices[index.row()]];
}
