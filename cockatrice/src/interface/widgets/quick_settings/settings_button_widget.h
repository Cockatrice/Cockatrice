/**
 * @file settings_button_widget.h
 * @ingroup Widgets
 * @ingroup Settings
 */
//! \todo Document this file.

#ifndef SETTINGS_BUTTON_WIDGET_H
#define SETTINGS_BUTTON_WIDGET_H

#include <QString>
#include <QWidget>
#include <qtmetamacros.h>

class QHBoxLayout;
class QIcon;
class QToolButton;
class SettingsPopupWidget;

class SettingsButtonWidget : public QWidget
{
    Q_OBJECT

public:
    explicit SettingsButtonWidget(QWidget *parent = nullptr);

    ~SettingsButtonWidget() override;

    void addSettingsWidget(QWidget *toAdd) const;
    void removeSettingsWidget(QWidget *toRemove) const;
    void setButtonIcon(const QIcon &icon);
    void setButtonText(const QString &buttonText);
    /** @brief Sets the tooltip and accessible name of the icon button. */
    void setButtonDescription(const QString &description);
    void setCompact(bool compact);
    bool isCompact() const
    {
        return compact;
    }

protected:
    void mousePressEvent(QMouseEvent *event) override;

    /** @brief The icon button, so a subclass can match its host's button style and size. */
    [[nodiscard]] QToolButton *getButton() const
    {
        return button;
    }

private slots:
    void togglePopup();
    void onPopupClosed() const;

private:
    QHBoxLayout *layout;
    QToolButton *button;
    QString buttonText;
    bool compact;

public:
    SettingsPopupWidget *popup;
};

#endif // SETTINGS_BUTTON_WIDGET_H
