#ifndef COCKATRICE_SETTINGS_PAGE_KEYS_H
#define COCKATRICE_SETTINGS_PAGE_KEYS_H

#include <QHash>
#include <QString>
#include <QStringLiteral>

/**
 * @brief Stable page keys and legacy aliases for the settings pages
 *
 * Page keys are a contract with What's New entries and tab deep links: they
 * outlive page titles, page order and class names. The enum mirrors
 * SettingsView::SettingsPage; it lives here so tests can verify key resolution
 * without linking the settings view.
 */
namespace SettingsPageKeys
{
enum Page
{
    General = 0,
    Appearance,
    UserInterface,
    DeckEditor,
    VisualDeckStorage,
    CardSources,
    PictureCache,
    Chat,
    Sound,
    Shortcuts,
    NumPages
};

/**
 * @brief Resolves a page key or legacy alias to its page index
 *
 * Unknown keys fall back to General so a stale link can never land on a blank
 * pane.
 *
 * @param pageKey Stable catalog key (`user-interface`, `sound`, …) or an old key
 * @return Page index, or General for an unknown key
 */
inline int indexForKey(const QString &pageKey)
{
    // Canonical keys first; aliases keep pre-rename deep links working.
    static const QHash<QString, int> keys = {
        {QStringLiteral("general"), General},
        {QStringLiteral("appearance"), Appearance},
        {QStringLiteral("user-interface"), UserInterface},
        {QStringLiteral("deck-editor"), DeckEditor},
        {QStringLiteral("visual-deck-storage"), VisualDeckStorage},
        {QStringLiteral("card-sources"), CardSources},
        {QStringLiteral("picture-cache"), PictureCache},
        {QStringLiteral("chat"), Chat},
        {QStringLiteral("sound"), Sound},
        {QStringLiteral("shortcuts"), Shortcuts},
        // Legacy aliases from page renames and moves
        {QStringLiteral("storage"), PictureCache},
        {QStringLiteral("messages"), Chat},
    };
    return keys.value(pageKey, General);
}
} // namespace SettingsPageKeys

#endif // COCKATRICE_SETTINGS_PAGE_KEYS_H
