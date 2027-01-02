#include "commander_bracket_details_widget.h"

#include <QFont>
#include <QFrame>
#include <QLabel>
#include <QList>
#include <QPalette>
#include <QScrollArea>
#include <QSizePolicy>
#include <QStringList>
#include <QToolButton>
#include <QVBoxLayout>
#include <libcockatrice/utility/qt_utils.h>

namespace
{
constexpr int minDetailsHeight = 220;
constexpr int maxDetailsHeight = 320;
constexpr int contentSpacing = 10;
constexpr int contentMargin = 10;
constexpr int sectionSpacing = 8;
constexpr int comboCardSpacing = 4;
constexpr int comboCardMargin = 8;
constexpr int indent = 10;

void applyMutedText(QLabel *label)
{
    label->setForegroundRole(QPalette::PlaceholderText);
}
} // namespace

CommanderBracketDetailsWidget::CommanderBracketDetailsWidget(QWidget *parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("commanderBracketDetails"));

    auto *layout = QtUtils::makeLayout<QVBoxLayout>(this);

    scrollArea = QtUtils::makeScrollArea(this);
    scrollArea->setObjectName(QStringLiteral("commanderBracketDetailsScroll"));
    scrollArea->setFrameShape(QFrame::StyledPanel);
    scrollArea->setMaximumHeight(maxDetailsHeight);
    scrollArea->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    scrollArea->setFocusPolicy(Qt::StrongFocus);
    layout->addWidget(scrollArea);

    content = new QWidget;
    content->setObjectName(QStringLiteral("commanderBracketDetailsContent"));
    contentLayout = QtUtils::makeLayout<QVBoxLayout>(content, contentSpacing, contentMargin);
    scrollArea->setWidget(content);

    clear();
}

void CommanderBracketDetailsWidget::setModel(const BracketDetailsModel &value)
{
    model = value;
    hasModel = true;
    scrollArea->setMinimumHeight(minDetailsHeight);
    rebuild();
}

void CommanderBracketDetailsWidget::clear()
{
    hasModel = false;
    model = BracketDetailsModel();
    scrollArea->setMinimumHeight(0);
    QtUtils::clearLayoutRec(contentLayout, QtUtils::DeletePolicy::Immediate);
}

bool CommanderBracketDetailsWidget::hasContent() const
{
    return hasModel;
}

QWidget *CommanderBracketDetailsWidget::focusTarget() const
{
    return scrollArea;
}

void CommanderBracketDetailsWidget::rebuild()
{
    QtUtils::clearLayoutRec(contentLayout, QtUtils::DeletePolicy::Immediate);
    if (!hasModel) {
        return;
    }

    contentLayout->addWidget(createHeader(content));
    contentLayout->addWidget(createCardClassificationsSection(content));

    auto *separator = new QFrame(content);
    separator->setObjectName(QStringLiteral("commanderBracketDetailsSeparator"));
    separator->setFrameShape(QFrame::HLine);
    separator->setFrameShadow(QFrame::Sunken);
    contentLayout->addWidget(separator);

    contentLayout->addWidget(createCombosSection(content));
    contentLayout->addStretch(1);

    updateTabOrder();
}

void CommanderBracketDetailsWidget::updateTabOrder()
{
    QList<QWidget *> focusables;
    focusables.append(scrollArea);
    const QList<QWidget *> children = content->findChildren<QWidget *>();
    for (QWidget *widget : children) {
        if (widget->focusPolicy() != Qt::NoFocus) {
            focusables.append(widget);
        }
    }
    for (int i = 1; i < focusables.size(); ++i) {
        QWidget::setTabOrder(focusables.at(i - 1), focusables.at(i));
    }
}

QLabel *CommanderBracketDetailsWidget::createLabel(const QString &text, QWidget *parent, bool muted)
{
    auto *label = new QLabel(text, parent);
    label->setTextFormat(Qt::PlainText);
    label->setWordWrap(true);
    if (muted) {
        applyMutedText(label);
    }
    return label;
}

QLabel *CommanderBracketDetailsWidget::createLink(const QString &anchorText, const QString &url, QWidget *parent)
{
    auto *label = new QLabel(parent);
    label->setTextFormat(Qt::RichText);
    label->setWordWrap(true);
    label->setText(QStringLiteral("<a href=\"%1\">%2</a>").arg(url.toHtmlEscaped(), anchorText.toHtmlEscaped()));
    label->setTextInteractionFlags(Qt::LinksAccessibleByMouse | Qt::LinksAccessibleByKeyboard);
    label->setOpenExternalLinks(true);
    return label;
}

QWidget *CommanderBracketDetailsWidget::createHeader(QWidget *parent)
{
    auto *header = new QWidget(parent);
    header->setObjectName(QStringLiteral("commanderBracketDetailsHeader"));
    auto *layout = QtUtils::makeLayout<QVBoxLayout>(header, 4, 0);

    auto *title = createLabel(model.bracketName, header);
    title->setObjectName(QStringLiteral("commanderBracketDetailsBracketName"));
    QFont titleFont = QtUtils::boldFont(title->font());
    const qreal pointSize = titleFont.pointSizeF();
    if (pointSize > 0) {
        titleFont.setPointSizeF(pointSize * 1.2);
    }
    title->setFont(titleFont);
    layout->addWidget(title);

    if (!model.explanation.isEmpty()) {
        auto *explanation = createLabel(model.explanation, header);
        explanation->setObjectName(QStringLiteral("commanderBracketDetailsExplanation"));
        layout->addWidget(explanation);
    }

    const QString homeUrl = QStringLiteral("https://commanderspellbook.com");
    const QString creditLink =
        QStringLiteral("<a href=\"%1\">%2</a>").arg(homeUrl.toHtmlEscaped(), tr("Commander Spellbook").toHtmlEscaped());
    auto *credit = new QLabel(tr("Bracket estimate and combo data from %1.").arg(creditLink), header);
    credit->setObjectName(QStringLiteral("commanderBracketDetailsCredit"));
    credit->setTextFormat(Qt::RichText);
    credit->setWordWrap(true);
    credit->setTextInteractionFlags(Qt::LinksAccessibleByMouse | Qt::LinksAccessibleByKeyboard);
    credit->setOpenExternalLinks(true);
    applyMutedText(credit);
    layout->addWidget(credit);

    return header;
}

QWidget *CommanderBracketDetailsWidget::createCardClassificationsSection(QWidget *parent)
{
    auto *section = new QWidget(parent);
    section->setObjectName(QStringLiteral("commanderBracketDetailsCardClassifications"));
    auto *layout = QtUtils::makeLayout<QVBoxLayout>(section, sectionSpacing, 0);

    auto *heading = createLabel(tr("Classified by Commander Spellbook"), section);
    heading->setFont(QtUtils::boldFont(heading->font()));
    layout->addWidget(heading);

    if (model.cardGroups.isEmpty()) {
        layout->addWidget(createLabel(tr("No cards were flagged by Commander Spellbook."), section, true));
        return section;
    }

    for (const BracketDetailsCardGroup &group : model.cardGroups) {
        auto *block = new QWidget(section);
        block->setObjectName(QStringLiteral("commanderBracketDetailsCardGroup"));
        auto *blockLayout = QtUtils::makeLayout<QVBoxLayout>(block, 2, 0);

        auto *title = createLabel(group.title, block);
        title->setFont(QtUtils::boldFont(title->font()));
        blockLayout->addWidget(title);

        auto *cards = QtUtils::makeLayout<QVBoxLayout>(nullptr, 1, 0);
        cards->setContentsMargins(indent, 0, 0, 0);
        for (const QString &card : group.cards) {
            cards->addWidget(createLabel(QStringLiteral("• ") + card, block));
        }
        blockLayout->addLayout(cards);

        layout->addWidget(block);
    }

    return section;
}

QWidget *CommanderBracketDetailsWidget::createCombosSection(QWidget *parent)
{
    auto *section = new QWidget(parent);
    section->setObjectName(QStringLiteral("commanderBracketDetailsCombos"));
    auto *layout = QtUtils::makeLayout<QVBoxLayout>(section, sectionSpacing, 0);

    auto *heading = createLabel(tr("All combos found (%1)").arg(model.combos.size()), section);
    heading->setFont(QtUtils::boldFont(heading->font()));
    layout->addWidget(heading);

    if (model.combos.isEmpty()) {
        layout->addWidget(createLabel(tr("No combos were found in this deck."), section, true));
        return section;
    }

    const QString showDetailsText = tr("Show details");
    const QString hideDetailsText = tr("Hide details");
    for (const BracketDetailsCombo &combo : model.combos) {
        auto *card = new QFrame(section);
        card->setObjectName(QStringLiteral("commanderBracketDetailsCombo"));
        card->setFrameShape(QFrame::StyledPanel);
        auto *cardLayout = QtUtils::makeLayout<QVBoxLayout>(card, comboCardSpacing, comboCardMargin);

        auto *title = createLabel(combo.title, card);
        title->setFont(QtUtils::boldFont(title->font()));
        cardLayout->addWidget(title);

        if (!combo.flags.isEmpty()) {
            cardLayout->addWidget(createLabel(combo.flags, card, true));
        }

        auto *toggle = new QToolButton(card);
        toggle->setObjectName(QStringLiteral("commanderBracketDetailsComboToggle"));
        toggle->setAutoRaise(true);
        toggle->setCheckable(true);
        toggle->setFocusPolicy(Qt::StrongFocus);
        toggle->setArrowType(Qt::RightArrow);
        toggle->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        toggle->setText(showDetailsText);
        cardLayout->addWidget(toggle, 0, Qt::AlignLeft);

        QWidget *detail = createComboDetail(combo, card);
        detail->setVisible(false);
        cardLayout->addWidget(detail);

        connect(toggle, &QToolButton::toggled, card, [toggle, detail, showDetailsText, hideDetailsText](bool expanded) {
            detail->setVisible(expanded);
            toggle->setArrowType(expanded ? Qt::DownArrow : Qt::RightArrow);
            toggle->setText(expanded ? hideDetailsText : showDetailsText);
        });

        layout->addWidget(card);
    }

    return section;
}

QWidget *CommanderBracketDetailsWidget::createComboDetail(const BracketDetailsCombo &combo, QWidget *parent)
{
    auto *detail = new QWidget(parent);
    detail->setObjectName(QStringLiteral("commanderBracketDetailsComboDetail"));
    auto *layout = QtUtils::makeLayout<QVBoxLayout>(detail, 4, 0);
    layout->setContentsMargins(indent, 0, 0, 0);

    addBulletGroup(layout, tr("Cards used"), combo.uses, detail);
    addBulletGroup(layout, tr("Requires"), combo.requirements, detail);
    addBulletGroup(layout, tr("Produces"), combo.produces, detail);

    if (!combo.fields.isEmpty()) {
        auto *fields = createLabel(combo.fields.join(QStringLiteral("\n")), detail);
        fields->setTextInteractionFlags(Qt::TextSelectableByMouse);
        layout->addWidget(fields);
    }

    if (!combo.url.isEmpty()) {
        auto *link = createLink(tr("Open on Commander Spellbook"), combo.url, detail);
        link->setObjectName(QStringLiteral("commanderBracketDetailsComboLink"));
        layout->addWidget(link);
    }

    return detail;
}

void CommanderBracketDetailsWidget::addBulletGroup(QVBoxLayout *layout,
                                                   const QString &title,
                                                   const QStringList &lines,
                                                   QWidget *parent)
{
    if (lines.isEmpty()) {
        return;
    }

    auto *heading = createLabel(title, parent, true);
    heading->setFont(QtUtils::boldFont(heading->font()));
    layout->addWidget(heading);

    QStringList bullets;
    for (const QString &line : lines) {
        bullets.append(QStringLiteral("• ") + line);
    }
    auto *body = createLabel(bullets.join(QStringLiteral("\n")), parent);
    body->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(body);
}
