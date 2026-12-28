#ifndef COCKATRICE_COMMANDER_BRACKET_DETAILS_WIDGET_H
#define COCKATRICE_COMMANDER_BRACKET_DETAILS_WIDGET_H

#include "commander_spellbook_bracket_details.h"

#include <QWidget>
#include <qtmetamacros.h>

class QLabel;
class QScrollArea;
class QVBoxLayout;

/**
 * @brief Inline, scrollable "Why this bracket?" panel.
 *
 * Renders a prebuilt, already localized BracketDetailsModel; it performs no network or settings access.
 * The owning widget rebuilds the model from its retranslateUi() so the displayed strings follow the locale.
 */
class CommanderBracketDetailsWidget : public QWidget
{
    Q_OBJECT

public:
    explicit CommanderBracketDetailsWidget(QWidget *parent = nullptr);

    /**
     * Replaces the rendered contents with @p value.
     */
    void setModel(const BracketDetailsModel &value);
    /**
     * Clears the rendered contents and drops the stored model.
     */
    void clear();
    /**
     * Whether setModel() provided a model that has not been cleared.
     */
    bool hasContent() const;
    /**
     * Widget to place after the bracket row's controls in the tab order.
     */
    QWidget *focusTarget() const;

private:
    void rebuild();
    void updateTabOrder();
    QWidget *createHeader(QWidget *parent);
    QWidget *createCardClassificationsSection(QWidget *parent);
    QWidget *createCombosSection(QWidget *parent);
    QWidget *createComboDetail(const BracketDetailsCombo &combo, QWidget *parent);
    QLabel *createLabel(const QString &text, QWidget *parent, bool muted = false);
    QLabel *createLink(const QString &anchorText, const QString &url, QWidget *parent);
    void addBulletGroup(QVBoxLayout *layout, const QString &title, const QStringList &lines, QWidget *parent);

    QScrollArea *scrollArea = nullptr;
    QWidget *content = nullptr;
    QVBoxLayout *contentLayout = nullptr;
    BracketDetailsModel model;
    bool hasModel = false;
};

#endif // COCKATRICE_COMMANDER_BRACKET_DETAILS_WIDGET_H
