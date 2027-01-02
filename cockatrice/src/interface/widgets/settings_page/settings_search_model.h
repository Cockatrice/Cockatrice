/**
 * @file settings_search_model.h
 * @brief Data model for the settings search feature
 * @ingroup Dialogs
 */
#ifndef COCKATRICE_SETTINGS_SEARCH_MODEL_H
#define COCKATRICE_SETTINGS_SEARCH_MODEL_H

#include <QAbstractListModel>
#include <QByteArray>
#include <QList>
#include <QMetaType>
#include <QModelIndex>
#include <QRegularExpression>
#include <QString>
#include <QStringList>
#include <qnamespace.h>
#include <qtmetamacros.h>

class QObject;
class QWidget;

/**
 * @brief Represents a single searchable setting entry
 *
 * Each settings page provides a list of these entries via getSearchEntries().
 * The model uses them for filtering, relevance scoring, and display.
 */
struct SettingsSearchEntry
{
    int pageIndex;          ///< Index of the settings page this entry belongs to
    QString groupTitle;     ///< Title of the group/section within the page
    QString widgetLabel;    ///< Display label for the setting widget
    QString fullSearchText; ///< Extended search text (label, control text, tooltip) for full-text matching
    QWidget *widget;        ///< Pointer to the setting widget for focus/scrolling
};

/**
 * @brief List model providing filtered, ranked search results
 *
 * Manages a list of SettingsSearchEntry items. When a filter string is set,
 * entries are scored by relevance and sorted so the best matches appear first.
 * Supports custom roles for accessing entry fields from views and delegates.
 */
class SettingsSearchModel : public QAbstractListModel
{
    Q_OBJECT
public:
    /**
     * @brief Custom data role for accessing the full entry
     */
    enum Roles
    {
        EntryRole = Qt::UserRole + 1, ///< Full SettingsSearchEntry object
    };

    explicit SettingsSearchModel(QObject *parent = nullptr);

    /** @brief Sets the translated page names, indexed by SettingsPage order */
    void setPageNames(const QStringList &names);
    /** @brief Replaces the source entries and rebuilds the filter */
    void setSourceEntries(const QList<SettingsSearchEntry> &entries);
    /** @brief Sets the filter string and recalculates the results */
    void setFilterString(const QString &text);
    /** @brief Whether a non-empty filter is currently active */
    bool isFilterActive() const;

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;

    /** @brief Returns the full entry for a given model index */
    SettingsSearchEntry entryForIndex(const QModelIndex &index) const;

private:
    QList<SettingsSearchEntry> sourceEntries; ///< Complete unfiltered entry list
    QList<int> filteredIndices;               ///< Indices into sourceEntries matching the filter
    QRegularExpression filterRegex;           ///< Compiled regex for the current filter
    QString filterQuery;                      ///< Current filter query string
    QStringList pageNames;                    ///< Translated page names indexed by page index
    bool filterActive = false;                ///< Whether filtering is active

    /** @brief Calculates the relevance score of one entry for the current filter */
    int relevanceScore(const SettingsSearchEntry &entry) const;
    /** @brief Recalculates the filtered index list and ranking */
    void rebuildFilter();
};

Q_DECLARE_METATYPE(SettingsSearchEntry)

#endif // COCKATRICE_SETTINGS_SEARCH_MODEL_H
