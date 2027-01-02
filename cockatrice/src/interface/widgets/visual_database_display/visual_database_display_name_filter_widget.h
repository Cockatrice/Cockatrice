/**
 * @file visual_database_display_name_filter_widget.h
 * @ingroup VisualCardDatabaseWidgets
 */
//! \todo Document this file.

#ifndef VISUAL_DATABASE_DISPLAY_NAME_FILTER_WIDGET_H
#define VISUAL_DATABASE_DISPLAY_NAME_FILTER_WIDGET_H

#include <QMap>
#include <QString>
#include <QWidget>
#include <libcockatrice/utility/debouncer.h>
#include <qtmetamacros.h>

class DeckListModel;
class FilterTreeModel;
class FlowWidget;
class QLineEdit;
class QPushButton;
class QVBoxLayout;

class VisualDatabaseDisplayNameFilterWidget : public QWidget
{
    Q_OBJECT
public:
    explicit VisualDatabaseDisplayNameFilterWidget(QWidget *parent,
                                                   FilterTreeModel *filterModel,
                                                   DeckListModel *deckListModel = nullptr);

    void createNameFilter(const QString &name);
    // Removes the filter button for the given name from the UI only; the
    // filter model is left untouched. Callers that remove a user filter must
    // follow with updateFilterModel() to apply the change to the model.
    void removeNameFilter(const QString &name);
    void updateFilterList();
    void updateFilterModel();
    void syncWithFilterModel();

public slots:
    void retranslateUi();

private:
    FilterTreeModel *filterModel;
    DeckListModel *deckListModel;
    QVBoxLayout *layout;
    QLineEdit *searchBox;
    FlowWidget *flowWidget;
    QPushButton *loadFromDeckButton;
    QPushButton *loadFromClipboardButton;

    QMap<QString, QPushButton *> activeFilters; // Store active name filter buttons
    QtUtils::Debouncer syncDebouncer{100};

private slots:
    void actLoadFromDeck();
    void actLoadFromClipboard();
};

#endif // VISUAL_DATABASE_DISPLAY_NAME_FILTER_WIDGET_H
