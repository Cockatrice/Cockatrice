/**
 * @file settings_popup_widget.h
 * @ingroup Widgets
 * @ingroup Settings
 */
//! \todo Document this file.

#ifndef SETTINGS_POPUP_WIDGET_H
#define SETTINGS_POPUP_WIDGET_H

#include <QWidget>
#include <qtmetamacros.h>

class QScrollArea;
class QVBoxLayout;

class SettingsPopupWidget : public QWidget
{
    Q_OBJECT

public:
    explicit SettingsPopupWidget(QWidget *parent = nullptr);
    void addSettingsWidget(QWidget *toAdd) const;
    void removeSettingsWidget(QWidget *toRemove) const;
    void adjustSizeToFitScreen();
    /**
     * @brief Whether oversized content gets a scroll area around it.
     *
     * Off for a widget that already scrolls its own body, so it keeps one scrollbar and its
     * layout instead of being cut into a viewport.
     */
    void setContentScrollable(bool scrollable)
    {
        contentScrollable = scrollable;
    }

signals:
    void aboutToClose();

protected:
    void focusOutEvent(QFocusEvent *event) override;
    void closeEvent(QCloseEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

    QVBoxLayout *layout;
    QVBoxLayout *containerLayout;
    QScrollArea *scrollArea = nullptr;
    QWidget *containerWidget;
    bool contentScrollable = true;
};

#endif // SETTINGSPOPUP_H
