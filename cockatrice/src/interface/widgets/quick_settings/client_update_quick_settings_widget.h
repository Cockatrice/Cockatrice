/**
 * @file client_update_quick_settings_widget.h
 * @ingroup Widgets
 * @ingroup ClientUpdate
 * @brief The pending-update glyph's quick settings menu: release channel and the dialog entry.
 */

#ifndef CLIENT_UPDATE_QUICK_SETTINGS_WIDGET_H
#define CLIENT_UPDATE_QUICK_SETTINGS_WIDGET_H

#include "settings_button_widget.h"

#include <QString>
#include <qtmetamacros.h>

class QComboBox;
class QLabel;
class QPushButton;

class ClientUpdateQuickSettingsWidget : public SettingsButtonWidget
{
    Q_OBJECT

public:
    explicit ClientUpdateQuickSettingsWidget(QWidget *parent = nullptr);

    void retranslateUi();

signals:
    /** The user picked another channel; the setting is already written, so the caller checks it. */
    void channelSelected(int index);
    /** The user asked for the release notes and the download entry. */
    void openDialogRequested();

protected:
    /** Hides the popup with the glyph: it is a separate window and would outlive it. */
    void hideEvent(QHideEvent *event) override;

    bool eventFilter(QObject *object, QEvent *event) override;

private slots:
    void onChannelSelected(int index);

private:
    /** Rebuilds the channel entries from the settings the dialog and the settings page also write. */
    void syncChannelBox();

    /** Writes the selected channel's explanation and pins the height the wrapped text needs. */
    void updateChannelInfo();

    QLabel *channelLabel;
    QComboBox *channelBox;
    QLabel *channelInfoLabel;
    QPushButton *openDialogButton;
};

#endif // CLIENT_UPDATE_QUICK_SETTINGS_WIDGET_H
