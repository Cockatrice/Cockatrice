#ifndef COCKATRICE_SHORTCUT_SETTINGS_PAGE_H
#define COCKATRICE_SHORTCUT_SETTINGS_PAGE_H

#include "abstract_settings_page.h"

#include <QString>
#include <qtmetamacros.h>

class SequenceEdit;
class ShortcutTreeView;
class SearchLineEdit;
class QComboBox;
class QGridLayout;
class QGroupBox;
class QHBoxLayout;
class QLabel;
class QPushButton;
class QVBoxLayout;

class ShortcutSettingsPage : public AbstractSettingsPage
{
    Q_OBJECT
public:
    ShortcutSettingsPage();
    void retranslateUi() override;

private:
    SearchLineEdit *searchEdit;
    ShortcutTreeView *shortcutsTable;
    QVBoxLayout *mainLayout;
    QHBoxLayout *buttonsLayout;
    QGroupBox *editShortcutGroupBox;
    QGridLayout *editLayout;
    QLabel *currentActionGroupLabel;
    QLabel *currentActionGroupName;
    QLabel *currentActionLabel;
    QLabel *currentActionName;
    QLabel *currentShortcutLabel;
    SequenceEdit *editTextBox;
    QLabel *gameProfileLabel;
    QComboBox *gameProfileSelector;
    QLabel *faqLabel;
    QPushButton *btnResetAll;
    QPushButton *btnClearAll;

private slots:
    void resetShortcuts();
    void clearShortcuts();
    void currentItemChanged(const QString &key);
};

#endif // COCKATRICE_SHORTCUT_SETTINGS_PAGE_H
