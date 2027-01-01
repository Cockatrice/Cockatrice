#ifndef COCKATRICE_MESSAGES_SETTINGS_PAGE_H
#define COCKATRICE_MESSAGES_SETTINGS_PAGE_H

#include "abstract_settings_page.h"

#include <QCheckBox>
#include <QLabel>
#include <QString>
#include <libcockatrice/utility/macros.h>
#include <qtmetamacros.h>

class QAction;
class QColor;
class QGroupBox;
class QLineEdit;
class QListWidget;
class ColorButton;

class MessagesSettingsPage : public AbstractSettingsPage
{
    Q_OBJECT
public:
    MessagesSettingsPage();
    void retranslateUi() override;

private slots:
    void actAdd();
    void actEdit();
    void actRemove();
    void updateColor(const QColor &color);
    void updateHighlightColor(const QColor &color);
    void updateChannelUnreadColor(const QColor &color);
    void updateChannelMentionColor(const QColor &color);
    void updateTextColor(QT_STATE_CHANGED_T value);
    void updateTextHighlightColor(QT_STATE_CHANGED_T value);

private:
    QListWidget *messageList;
    QAction *aAdd;
    QAction *aEdit;
    QAction *aRemove;
    QCheckBox chatMentionCheckBox;
    QCheckBox chatMentionCompleterCheckbox;
    QCheckBox invertMentionForeground;
    QCheckBox invertHighlightForeground;
    QCheckBox ignoreUnregUsersMainChat;
    QCheckBox ignoreUnregUserMessages;
    QCheckBox ignoreNonBuddyUserMessages;
    QCheckBox messagePopups;
    QCheckBox mentionPopups;
    QCheckBox roomHistory;
    QCheckBox ignoreAllPrivateMessagesCheckBox;
    QCheckBox useGameTimeCheckBox;
    QGroupBox *chatGroupBox;
    QGroupBox *highlightGroupBox;
    QGroupBox *channelGroupBox;
    QGroupBox *messageGroupBox;
    ColorButton *mentionColor;
    ColorButton *highlightColor;
    ColorButton *channelUnreadColor;
    ColorButton *channelMentionColor;
    QLineEdit *customAlertString;
    QLabel channelUnreadColorLabel;
    QLabel channelMentionColorLabel;
    QLabel customAlertStringLabel;
    QLabel mentionColorStringLabel;
    QLabel highlightColorStringLabel;
    QLabel explainMessagesLabel;

    void storeSettings();
};

#endif // COCKATRICE_MESSAGES_SETTINGS_PAGE_H
