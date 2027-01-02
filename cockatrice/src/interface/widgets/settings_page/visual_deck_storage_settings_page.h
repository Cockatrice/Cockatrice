#ifndef COCKATRICE_VISUAL_DECK_STORAGE_SETTINGS_PAGE_H
#define COCKATRICE_VISUAL_DECK_STORAGE_SETTINGS_PAGE_H

#include "abstract_settings_page.h"

#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <qtmetamacros.h>

class QGroupBox;

class VisualDeckStorageSettingsPage : public AbstractSettingsPage
{
    Q_OBJECT
public:
    VisualDeckStorageSettingsPage();
    void retranslateUi() override;

private slots:
    void syncDeckPreviewStyleSelector(int style);

private:
    QLabel visualDeckStoragePromptForConversionLabel;
    QComboBox visualDeckStoragePromptForConversionSelector;
    QCheckBox visualDeckStorageInGameCheckBox;
    QCheckBox visualDeckStorageSelectionAnimationCheckBox;
    QLabel visualDeckStorageDeckPreviewStyleLabel;
    QComboBox visualDeckStorageDeckPreviewStyleSelector;

    QGroupBox *visualDeckStorageGroupBox;
};

#endif // COCKATRICE_VISUAL_DECK_STORAGE_SETTINGS_PAGE_H
