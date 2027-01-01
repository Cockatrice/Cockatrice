/**
 * @file dlg_settings.h
 * @brief Main settings dialog for the Cockatrice client (thin frame around SettingsView)
 * @ingroup Dialogs
 */
#ifndef DLG_SETTINGS_H
#define DLG_SETTINGS_H

#include "settings_view.h"

#include <QDialog>
#include <QLoggingCategory>
#include <QString>
#include <qtmetamacros.h>

class QPushButton;
class AbstractSettingsPage;
class FeatureIntroService;

inline Q_LOGGING_CATEGORY(DlgSettingsLog, "dlg_settings");

/**
 * @brief Main application settings dialog hosting the shared SettingsView
 *
 * Thin QDialog frame around SettingsView: only the window title, the OK button
 * and the close validation live here. All pages, navigation and search are
 * owned by SettingsView. The dialog fills ~90% of the main window so dense
 * pages stay visible without losing the modal adjust-and-return flow.
 */
class DlgSettings : public QDialog
{
    Q_OBJECT
public:
    using SettingsPage = SettingsView::SettingsPage;
    static constexpr SettingsPage GeneralPage = SettingsView::GeneralPage;
    static constexpr SettingsPage AppearancePage = SettingsView::AppearancePage;
    static constexpr SettingsPage UserInterfacePage = SettingsView::UserInterfacePage;
    static constexpr SettingsPage DeckEditorPage = SettingsView::DeckEditorPage;
    static constexpr SettingsPage VisualDeckStoragePage = SettingsView::VisualDeckStoragePage;
    static constexpr SettingsPage CardSourcesPage = SettingsView::CardSourcesPage;
    static constexpr SettingsPage PictureCachePage = SettingsView::PictureCachePage;
    static constexpr SettingsPage ChatPage = SettingsView::ChatPage;
    // Legacy aliases kept so existing callers and deep links keep working
    static constexpr SettingsPage StoragePage = SettingsView::PictureCachePage;
    static constexpr SettingsPage MessagesPage = SettingsView::ChatPage;
    static constexpr SettingsPage SoundPage = SettingsView::SoundPage;
    static constexpr SettingsPage ShortcutsPage = SettingsView::ShortcutsPage;
    static constexpr SettingsPage NumPages = SettingsView::NumPages;

    explicit DlgSettings(QWidget *parent = nullptr);
    void setTab(int index);
    /**
     * @brief Opens the page named by @a pageKey with @a query in the search field.
     *
     * @a pageKey is the stable catalog key (`user-interface`, `sound`, …), not a
     * translated title, so an introduction keeps working in every language.
     */
    void openSetting(const QString &pageKey, const QString &query);
    /**
     * @brief Connects the "What's new…" entry points inside the pages.
     *
     * The dialog can be opened from the main window and from a game tab. Passing the
     * service here keeps both paths able to show the index without a back-reference
     * from the pages to the main window.
     */
    void setFeatureIntroService(FeatureIntroService *service);
    AbstractSettingsPage *page(SettingsPage which) const;

private slots:
    void updateLanguage();

private:
    /**
     * @brief Tracks the last value a close-validation prompt was shown for
     *
     * Closing validates paths and the card database. Remembering the value that
     * was last prompted keeps a repeated close from re-prompting while the
     * relevant value has not changed in this dialog session.
     */
    struct PromptedValue
    {
        QString value;         ///< Value the prompt was last shown for
        bool prompted = false; ///< Whether the prompt was shown in this dialog session

        /** @brief Whether a prompt is due for @a current */
        bool shouldPrompt(const QString &current) const
        {
            return !prompted || value != current;
        }

        /** @brief Records that a prompt was shown for @a current */
        void record(const QString &current)
        {
            value = current;
            prompted = true;
        }
    };

    SettingsView *settingsView;                   ///< Shared settings content
    QPushButton *okButton;                        ///< Button to close the dialog
    FeatureIntroService *featureIntros = nullptr; ///< Set by the owner that can show What's New
    bool badgesAttached = false;                  ///< Badges are created once per dialog
    PromptedValue cardDatabasePrompt;             ///< Card database location last prompted on close
    PromptedValue deckPathPrompt;                 ///< Deck directory path last prompted on close
    PromptedValue picsPathPrompt;                 ///< Card pictures directory path last prompted on close

    /**
     * @brief Creates the "New" badges the catalog places on its settings groups.
     *
     * One pass after construction: every entry with a `settingsGroup` gets a badge
     * in the named group on its page, wired to this dialog and refreshed from the
     * settings store. Pages only name the group. A new feature is a catalog entry
     * plus that object name, with no per-feature widget or connection.
     */
    void attachFeatureIntroBadges();
    void openWhatsNew();
    void retranslateUi();

protected:
    void closeEvent(QCloseEvent *event) override;
};

#endif // DLG_SETTINGS_H
