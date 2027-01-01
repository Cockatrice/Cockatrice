/**
 * @file settings_view.h
 * @brief Settings content widget hosted by the settings dialog
 * @ingroup Dialogs
 */
#ifndef SETTINGS_VIEW_H
#define SETTINGS_VIEW_H

#include <QList>
#include <QString>
#include <QStringList>
#include <QWidget>
#include <qtmetamacros.h>

class QModelIndex;
class QObject;
class QEvent;

class QStackedWidget;
class QTreeWidget;
class QTreeWidgetItem;
class QListView;
class QLabel;
class QLineEdit;
class QPushButton;
class AbstractSettingsPage;
class SettingsSearchModel;
class SettingsSearchDelegate;

/**
 * @brief Settings pages with grouped left navigation and search, without any dialog chrome
 *
 * Owns the search bar, the navigation tree, the stacked settings pages and the search
 * results view. The settings dialog only adds its own frame (buttons, titles).
 */
class SettingsView : public QWidget
{
    Q_OBJECT
public:
    /**
     * @brief Page order in the navigation, matching the order pages are added in setupUi()
     *
     * Use these values instead of raw indices so reordering pages never silently
     * breaks external callers like tab_room.cpp.
     */
    enum SettingsPage
    {
        GeneralPage = 0,
        AppearancePage,
        UserInterfacePage,
        DeckEditorPage,
        VisualDeckStoragePage,
        CardSourcesPage,
        PictureCachePage,
        ChatPage,
        SoundPage,
        ShortcutsPage,
        NumPages
    };

    /**
     * @brief Resolves a stable catalog page key (`user-interface`, `sound`, …) to a page.
     *
     * Keys rather than titles, so an introduction keeps working in every translation.
     * Legacy keys from earlier page names resolve through the alias map in
     * settings_page_keys.h, so an old link never lands on a blank pane.
     */
    static SettingsPage pageForKey(const QString &pageKey);

    explicit SettingsView(QWidget *parent = nullptr);
    void setTab(int index);
    /**
     * @brief Shows @a page and runs @a query in the search field.
     *
     * Used by feature introductions so "Settings…" lands on the group that owns
     * the feature instead of the top of the page.
     */
    void openSetting(SettingsPage page, const QString &query);
    /**
     * @brief Shows @a page and isolates and flashes the section with @a sectionObjectName.
     *
     * Falls back to the page itself when no section carries that object name.
     *
     * @param page SettingsPage to show
     * @param sectionObjectName objectName of the group box to reveal
     */
    void openSection(SettingsPage page, const QString &sectionObjectName);
    AbstractSettingsPage *page(SettingsPage which) const;

private slots:
    void onTabClicked(int index);
    void onSearchTextChanged(const QString &text);
    void onSearchResultClicked(const QModelIndex &index);

private:
    // UI elements
    QLineEdit *searchEdit;               ///< Search bar for filtering settings
    QTreeWidget *navTree;                ///< Grouped navigation tree for the pages
    QList<QTreeWidgetItem *> groupItems; ///< Group header rows, indexed by group
    QList<QTreeWidgetItem *> pageItems;  ///< Page rows, indexed by SettingsPage
    QStackedWidget *pagesWidget;         ///< Stacked widget containing settings pages
    QListView *searchResultsView;        ///< Search results list view
    QLabel *noResultsLabel;              ///< Centred message shown when a search has no matches
    QPushButton *showAllSectionsButton;  ///< Exit cue shown while a single section is isolated
    QWidget *pagesContainer;             ///< Container stacking pages and search results

    // Data
    QList<AbstractSettingsPage *> pages;    ///< All settings page instances
    SettingsSearchModel *searchModel;       ///< Model for search results
    SettingsSearchDelegate *searchDelegate; ///< Delegate for search result rendering
    int currentTabIndex;                    ///< Currently active tab index
    bool searchActive;                      ///< Whether search mode is active
    QWidget *isolatedSection = nullptr;     ///< Isolated section group box, or nullptr for full pages
    bool pressWasOnCurrentItem = false;     ///< True when the mouse press started on the already-current item

    void setupUi();
    void setupNavTree();
    void buildSearchIndex();
    void switchToTabMode();
    void switchToSearchMode();
    void navigateToSearchResult(const QModelIndex &index);
    void navigateToSection(int pageIndex, QWidget *sectionWidget);
    void updateSearchEmptyState();
    void setActiveTab(int index);
    void switchPageContent(int index);
    void applySectionFilter(int pageIndex, QWidget *sectionWidget);
    void selectSectionRow(int pageIndex, QWidget *sectionWidget);
    QTreeWidgetItem *findSectionItem(int pageIndex, QWidget *sectionWidget) const;
    static void flashWidget(QWidget *widget);
    static void scrollToAndFlash(QWidget *target);
    static QStringList translatedPageNames();
    static QStringList translatedGroupNames();

    void retranslateUi();
    void retranslateNavNames();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
};

#endif // SETTINGS_VIEW_H
