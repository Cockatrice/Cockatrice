#ifndef COCKATRICE_SETTINGS_UI_HELPERS_H
#define COCKATRICE_SETTINGS_UI_HELPERS_H

#include "../../theme_icon.h"

#include <QChar>
#include <QLabel>
#include <QLatin1Char>
#include <QMessageBox>
#include <QString>
#include <QStringLiteral>
#include <QToolButton>
#include <QVariant>
#include <QWidget>

/**
 * @brief Builds a focusable info button that explains a setting in detail
 *
 * The button is reachable by keyboard (Space/Enter) as well as mouse, carries
 * the explanation as its tooltip and accessible description, and opens the same
 * text in an information box when activated. Callers set the translated title
 * and body with updateSettingsInfoButton().
 */
inline QToolButton *createSettingsInfoButton(QWidget *parent = nullptr)
{
    auto *button = new QToolButton(parent);
    button->setIcon(loadThemedIcon(QStringLiteral("icons/info"), IconTint::quiet()));
    button->setAutoRaise(true);
    button->setFocusPolicy(Qt::StrongFocus);
    button->setCursor(Qt::PointingHandCursor);
    QObject::connect(button, &QToolButton::clicked, button, [button] {
        QMessageBox::information(button->window(), button->accessibleName(), button->toolTip());
    });
    return button;
}

/**
 * @brief Sets the translated title and detail text of a settings info button
 */
inline void updateSettingsInfoButton(QToolButton *button, const QString &title, const QString &body)
{
    if (button == nullptr) {
        return;
    }
    button->setAccessibleName(title);
    button->setAccessibleDescription(body);
    button->setToolTip(body);
}

/**
 * @brief Ties a setting label to its control for keyboard focus and screen readers
 *
 * Sets the QLabel buddy relation and uses the label text, without mnemonic
 * markers or the trailing colon, as the control's accessible name.
 */
inline void associateSettingsLabel(QLabel *label, QWidget *control)
{
    if (label == nullptr || control == nullptr) {
        return;
    }
    label->setBuddy(control);
    QString name = label->text();
    name.remove(QLatin1Char('&'));
    if (name.endsWith(QLatin1Char(':'))) {
        name.chop(1);
    }
    name = name.trimmed();
    if (!name.isEmpty()) {
        control->setAccessibleName(name);
    }
}

#endif // COCKATRICE_SETTINGS_UI_HELPERS_H
