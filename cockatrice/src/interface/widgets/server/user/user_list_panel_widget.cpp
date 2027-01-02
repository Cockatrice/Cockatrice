#include "user_list_panel_widget.h"

#include "../../../../client/settings/cache_settings.h"
#include "../../../theme_icon.h"
#include "user_list_widget.h"

#include <QEvent>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QList>
#include <QSize>
#include <QStringList>
#include <QStringLiteral>
#include <QToolButton>
#include <QVBoxLayout>
#include <libcockatrice/settings/interface_settings.h>
#include <libcockatrice/utility/qt_utils.h>

namespace
{
// The persisted section keys are the serialization contract with the user's
// settings file, so the values must stay stable across versions.
QString sectionKey(UserListWidget::Section section)
{
    switch (section) {
        case UserListWidget::Section::Buddy:
            return QStringLiteral("buddy");
        case UserListWidget::Section::Online:
            return QStringLiteral("online");
        case UserListWidget::Section::Ignore:
            return QStringLiteral("ignore");
    }
    return {};
}
} // namespace

UserListPanelWidget::UserListPanelWidget(TabSupervisor *_tabSupervisor, AbstractClient *_client, QWidget *parent)
    : QWidget(parent)
{
    auto *mainLayout = QtUtils::makeLayout<QVBoxLayout>(this, 2);

    collapseButton = new QToolButton(this);
    collapseButton->setObjectName(QStringLiteral("friendsCollapseButton"));
    collapseButton->setAutoRaise(true);
    collapseButton->setToolButtonStyle(Qt::ToolButtonIconOnly);
    collapseButton->setIconSize(QSize(16, 16));
    collapseButton->setFixedSize(24, 24);
    collapseButton->setCursor(Qt::PointingHandCursor);
    collapseButton->setFocusPolicy(Qt::StrongFocus);
    connect(collapseButton, &QToolButton::clicked, this, &UserListPanelWidget::collapseRequested);
    updateCollapseButtonIcon();

    searchBar = new QLineEdit(this);
    searchBar->setClearButtonEnabled(true);

    auto *searchRow = QtUtils::makeLayout<QHBoxLayout>(nullptr, 2);
    searchRow->addWidget(collapseButton);
    searchRow->addWidget(searchBar, 1);
    mainLayout->addLayout(searchRow);

    userList = new UserListWidget(_tabSupervisor, _client, UserListWidget::RoomList, this);
    userList->setSectioned(
        {UserListWidget::Section::Buddy, UserListWidget::Section::Online, UserListWidget::Section::Ignore});
    mainLayout->addWidget(userList, 1);

    connect(searchBar, &QLineEdit::textChanged, userList, &UserListWidget::setFilterText);

    connect(userList, &UserListWidget::sectionExpanded, this, &UserListPanelWidget::persistExpandedSections);
    connect(userList, &UserListWidget::openMessageDialog, this, &UserListPanelWidget::openMessageDialog);

    // Restore the persisted expansion state, then apply it to the tree.
    const QStringList expandedSections = SettingsCache::instance().userInterface().getUserListExpandedSections();
    for (const UserListWidget::Section section : userList->getSectionIds()) {
        userList->setSectionExpanded(section, expandedSections.contains(sectionKey(section)));
    }

    retranslateUi();
}

void UserListPanelWidget::bind(UserListManager *manager)
{
    userList->bind(manager);
}

void UserListPanelWidget::persistExpandedSections(UserListWidget::Section section, bool expanded)
{
    const QString key = sectionKey(section);
    QStringList expandedSections = SettingsCache::instance().userInterface().getUserListExpandedSections();
    if (expanded) {
        if (!expandedSections.contains(key)) {
            expandedSections.append(key);
        }
    } else {
        expandedSections.removeAll(key);
    }
    SettingsCache::instance().userInterface().setUserListExpandedSections(expandedSections);
}

void UserListPanelWidget::retranslateUi()
{
    const QString collapseText = tr("Hide friends list");
    collapseButton->setToolTip(collapseText);
    collapseButton->setAccessibleName(collapseText);
    searchBar->setPlaceholderText(tr("Search users..."));
    userList->retranslateUi();
}

void UserListPanelWidget::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::LayoutDirectionChange) {
        updateCollapseButtonIcon();
    }
}

void UserListPanelWidget::updateCollapseButtonIcon()
{
    const bool rtl = layoutDirection() == Qt::RightToLeft;
    collapseButton->setIcon(
        loadThemedIcon(rtl ? QStringLiteral("icons/arrow_left") : QStringLiteral("icons/arrow_right")));
}

UserListWidget *UserListPanelWidget::getUserList() const
{
    return userList;
}

QToolButton *UserListPanelWidget::getCollapseButton() const
{
    return collapseButton;
}
