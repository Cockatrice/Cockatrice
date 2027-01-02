#ifndef COCKATRICE_DECK_EDITOR_SETTINGS_PAGE_H
#define COCKATRICE_DECK_EDITOR_SETTINGS_PAGE_H

#include "abstract_settings_page.h"

#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QToolButton>
#include <qtmetamacros.h>

class QGroupBox;

class DeckEditorSettingsPage : public AbstractSettingsPage
{
    Q_OBJECT
public:
    DeckEditorSettingsPage();
    void retranslateUi() override;

private slots:
    void updateCommanderSpellbookUiState();
    void showCommanderSpellbookBracketExplainer();
    void syncDeckPreviewStyleSelector(int style);

private:
    QCheckBox openDeckInNewTabCheckBox;
    QCheckBox visualDeckEditorShowCardCountsCheckBox;
    QLabel visualDeckStoragePromptForConversionLabel;
    QComboBox visualDeckStoragePromptForConversionSelector;
    QCheckBox visualDeckStorageInGameCheckBox;
    QCheckBox visualDeckStorageSelectionAnimationCheckBox;
    QLabel visualDeckStorageDeckPreviewStyleLabel;
    QComboBox visualDeckStorageDeckPreviewStyleSelector;
    QLabel defaultDeckEditorTypeLabel;
    QComboBox defaultDeckEditorTypeSelector;
    QLabel vdeStartupTabLabel;
    QComboBox vdeStartupTabSelector;
    QLabel commanderSpellbookIntegrationEnabledLabel;
    QComboBox commanderSpellbookIntegrationEnabledSelector;
    QLabel commanderSpellbookIntegrationUseOfficialBracketNamesLabel;
    QToolButton commanderSpellbookIntegrationUseOfficialBracketNamesExplainer;
    QComboBox commanderSpellbookIntegrationBracketNamingSelector;

    QGroupBox *deckEditorGroupBox;
};

#endif // COCKATRICE_DECK_EDITOR_SETTINGS_PAGE_H
