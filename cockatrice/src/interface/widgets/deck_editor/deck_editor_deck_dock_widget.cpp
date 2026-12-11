#include "deck_editor_deck_dock_widget.h"

#include "../../../client/settings/cache_settings.h"
#include "../../../client/settings/shortcuts_settings.h"
#include "../../key_signals.h"
#include "../../theme_icon.h"
#include "../playmat/playmat_settings_dialog.h"
#include "../quick_settings/settings_button_widget.h"
#include "../tabs/abstract_tab_deck_editor.h"
#include "../tabs/api/commander_spellbook/commander_bracket_widget.h"
#include "../utility/custom_line_edit.h"
#include "../visual_deck_storage/deck_preview/deck_preview_deck_tags_display_widget.h"
#include "deck_list_history_manager_widget.h"
#include "deck_list_model.h"
#include "deck_list_style_proxy.h"
#include "deck_state_manager.h"
#include "deck_zone_dialog.h"
#include "libcockatrice/card/card_info.h"
#include "libcockatrice/card/database/card_database.h"
#include "libcockatrice/card/database/card_database_loader.h"
#include "libcockatrice/card/database/card_database_querier.h"
#include "libcockatrice/card/printing/printing_info.h"
#include "libcockatrice/deck_list/deck_list.h"
#include "libcockatrice/deck_list/tree/abstract_deck_list_node.h"
#include "libcockatrice/deck_list/tree/inner_deck_list_node.h"
#include "libcockatrice/utility/card_ref.h"
#include "libcockatrice/utility/playmat_params.h"

#include <QAbstractItemModel>
#include <QAbstractItemView>
#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QDebug>
#include <QDialog>
#include <QDockWidget>
#include <QFlags>
#include <QGridLayout>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QLabel>
#include <QList>
#include <QMap>
#include <QMenu>
#include <QMessageBox>
#include <QModelIndex>
#include <QPair>
#include <QPoint>
#include <QPushButton>
#include <QSet>
#include <QSharedPointer>
#include <QSignalBlocker>
#include <QSize>
#include <QSizePolicy>
#include <QSplitter>
#include <QStringList>
#include <QStringLiteral>
#include <QTextEdit>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>
#include <QVariant>
#include <QWidget>
#include <QtGlobal>
#include <algorithm>
#include <compare>
#include <functional>
#include <libcockatrice/card/database/card_database_manager.h>
#include <libcockatrice/deck_list/deck_list_node_tree.h>
#include <libcockatrice/settings/deck_editor_settings.h>
#include <libcockatrice/utility/macros.h>
#include <libcockatrice/utility/string_limits.h>
#include <qnamespace.h>
#include <utility>

static int findRestoreIndex(const CardRef &wanted, const QComboBox *combo)
{
    // Try providerId + name (strongest match)
    if (!wanted.providerId.isEmpty()) {
        for (int i = 0; i < combo->count(); ++i) {
            auto pair = combo->itemData(i).value<QPair<QString, QString>>();
            if (pair.second == wanted.providerId && pair.first == wanted.name) {
                return i;
            }
        }
    }

    // Try name only
    for (int i = 0; i < combo->count(); ++i) {
        auto pair = combo->itemData(i).value<QPair<QString, QString>>();
        if (pair.first == wanted.name) {
            return i;
        }
    }

    // Not found
    return -1;
}

DeckEditorDeckDockWidget::DeckEditorDeckDockWidget(AbstractTabDeckEditor *parent)
    : QDockWidget(parent), deckEditor(parent), deckStateManager(parent->deckStateManager)
{
    setObjectName("deckDock");

    setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    setFeatures(QDockWidget::DockWidgetClosable | QDockWidget::DockWidgetFloatable | QDockWidget::DockWidgetMovable);

    installEventFilter(deckEditor);
    createDeckDock();
}

void DeckEditorDeckDockWidget::createDeckDock()
{
    connect(getModel(), &DeckListModel::deckHashChanged, this, &DeckEditorDeckDockWidget::updateHash);

    proxy = new DeckListStyleProxy(this);
    proxy->setSourceModel(getModel());

    historyManagerWidget = new DeckListHistoryManagerWidget(deckStateManager, proxy, this);
    connect(historyManagerWidget, &DeckListHistoryManagerWidget::requestDisplayWidgetSync, this,
            &DeckEditorDeckDockWidget::syncDisplayWidgetsToModel);

    connect(deckStateManager, &DeckStateManager::focusIndexChanged, this, &DeckEditorDeckDockWidget::setSelectedIndex);
    connect(deckStateManager, &DeckStateManager::deckReplaced, this,
            &DeckEditorDeckDockWidget::syncDisplayWidgetsToModel);
    connect(deckStateManager, &DeckStateManager::deckReplaced, this,
            &DeckEditorDeckDockWidget::applyActiveGroupCriteria);

    deckView = new QTreeView();
    deckView->setObjectName("deckView");
    deckView->setModel(proxy);
    deckView->setUniformRowHeights(true);
    deckView->setSortingEnabled(true);
    deckView->sortByColumn(1, Qt::AscendingOrder);
    deckView->header()->setSectionResizeMode(QHeaderView::ResizeToContents);
    deckView->installEventFilter(&deckViewKeySignals);
    deckView->setSelectionMode(QAbstractItemView::ExtendedSelection);
    connect(deckView->selectionModel(), &QItemSelectionModel::currentRowChanged, this,
            &DeckEditorDeckDockWidget::updateCard);
    connect(deckView, &QTreeView::doubleClicked, this, &DeckEditorDeckDockWidget::actSwapSelection);
    deckView->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(deckView, &QTreeView::customContextMenuRequested, this, &DeckEditorDeckDockWidget::decklistCustomMenu);
    connect(&deckViewKeySignals, &KeySignals::onShiftS, this, &DeckEditorDeckDockWidget::actSwapSelection);
    connect(&deckViewKeySignals, &KeySignals::onEnter, this, &DeckEditorDeckDockWidget::actIncrementSelection);
    connect(&deckViewKeySignals, &KeySignals::onCtrlAltEqual, this, &DeckEditorDeckDockWidget::actIncrementSelection);
    connect(&deckViewKeySignals, &KeySignals::onCtrlAltMinus, this, &DeckEditorDeckDockWidget::actDecrementSelection);
    connect(&deckViewKeySignals, &KeySignals::onShiftRight, this, &DeckEditorDeckDockWidget::actIncrementSelection);
    connect(&deckViewKeySignals, &KeySignals::onShiftLeft, this, &DeckEditorDeckDockWidget::actDecrementSelection);
    connect(&deckViewKeySignals, &KeySignals::onDelete, this, &DeckEditorDeckDockWidget::actRemoveCard);

    nameLabel = new QLabel();
    nameLabel->setObjectName("nameLabel");
    nameEdit = new LineEditUnfocusable;
    nameEdit->setMaxLength(MAX_NAME_LENGTH);
    nameEdit->setObjectName("nameEdit");
    nameLabel->setBuddy(nameEdit);

    nameDebounceTimer = new QTimer(this);
    nameDebounceTimer->setSingleShot(true);
    nameDebounceTimer->setInterval(300); // debounce duration in ms
    connect(nameDebounceTimer, &QTimer::timeout, this, &DeckEditorDeckDockWidget::writeName);

    connect(nameEdit, &LineEditUnfocusable::textChanged, this, [this]() {
        nameDebounceTimer->start(); // restart debounce timer
    });

    quickSettingsWidget = new SettingsButtonWidget(this);

    showBannerCardCheckBox = new QCheckBox();
    showBannerCardCheckBox->setObjectName("showBannerCardCheckBox");
    showBannerCardCheckBox->setChecked(SettingsCache::instance().deckEditor().getBannerCardComboBoxVisible());
    connect(showBannerCardCheckBox, &QCheckBox::QT_STATE_CHANGED, &SettingsCache::instance().deckEditor(),
            &DeckEditorSettings::setBannerCardComboBoxVisible);
    connect(&SettingsCache::instance().deckEditor(), &DeckEditorSettings::bannerCardComboBoxVisibleChanged, this,
            &DeckEditorDeckDockWidget::updateShowBannerCardComboBox);

    showTagsWidgetCheckBox = new QCheckBox();
    showTagsWidgetCheckBox->setObjectName("showTagsWidgetCheckBox");
    showTagsWidgetCheckBox->setChecked(SettingsCache::instance().deckEditor().getTagsWidgetVisible());
    connect(showTagsWidgetCheckBox, &QCheckBox::QT_STATE_CHANGED, &SettingsCache::instance().deckEditor(),
            &DeckEditorSettings::setTagsWidgetVisible);
    connect(&SettingsCache::instance().deckEditor(), &DeckEditorSettings::tagsWidgetVisibleChanged, this,
            &DeckEditorDeckDockWidget::updateShowTagsWidget);

    quickSettingsWidget->addSettingsWidget(showBannerCardCheckBox);
    quickSettingsWidget->addSettingsWidget(showTagsWidgetCheckBox);

    formatLabel = new QLabel(this);

    formatComboBox = new QComboBox(this);
    formatComboBox->setObjectName("deckFormatComboBox");
    formatComboBox->addItem(tr("Loading Database..."));
    formatComboBox->setEnabled(false); // Disable until loaded

    commanderBracketWidget = new CommanderBracketWidget(this);
    connect(formatComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int index) {
        formatComboBox->setPlaceholderText(QString());
        formatComboBox->setToolTip(QString());
        deckStateManager->setFormat(index >= 0 ? formatComboBox->itemData(index).toString() : QString());
        commanderBracketWidget->setDeck(deckStateManager->getDeckListShared());
    });

    commentsLabel = new QLabel();
    commentsLabel->setObjectName("commentsLabel");
    commentsEdit = new QTextEdit;
    commentsEdit->setAcceptRichText(false);
    commentsEdit->setMinimumHeight(nameEdit->minimumSizeHint().height());
    commentsEdit->setObjectName("commentsEdit");
    commentsLabel->setBuddy(commentsEdit);

    commentsDebounceTimer = new QTimer(this);
    commentsDebounceTimer->setSingleShot(true);
    commentsDebounceTimer->setInterval(400); // longer debounce for multi-line
    connect(commentsDebounceTimer, &QTimer::timeout, this, &DeckEditorDeckDockWidget::writeComments);

    connect(commentsEdit, &QTextEdit::textChanged, this, [this]() {
        commentsDebounceTimer->start(); // restart debounce timer
    });

    bannerCardLabel = new QLabel();
    bannerCardLabel->setObjectName("bannerCardLabel");
    bannerCardLabel->setText(tr("Banner Card"));
    bannerCardLabel->setHidden(!SettingsCache::instance().deckEditor().getBannerCardComboBoxVisible());
    bannerCardComboBox = new QComboBox(this);
    connect(getModel(), &DeckListModel::cardNodesChanged, this, [this]() {
        // Delay the update to avoid race conditions
        QTimer::singleShot(100, this, &DeckEditorDeckDockWidget::updateBannerCardComboBox);
    });
    connect(getModel(), &DeckListModel::cardAddedAt, this, &DeckEditorDeckDockWidget::recursiveExpand);
    connect(getModel(), &DeckListModel::modelReset, this, &DeckEditorDeckDockWidget::expandAll);

    connect(bannerCardComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            &DeckEditorDeckDockWidget::writeBannerCard);
    bannerCardComboBox->setHidden(!SettingsCache::instance().deckEditor().getBannerCardComboBoxVisible());

    deckTagsDisplayWidget = new DeckPreviewDeckTagsDisplayWidget(this, {});
    deckTagsDisplayWidget->setHidden(!SettingsCache::instance().deckEditor().getTagsWidgetVisible());
    connect(deckTagsDisplayWidget, &DeckPreviewDeckTagsDisplayWidget::tagsChanged, deckStateManager,
            &DeckStateManager::setTags);

    activeGroupCriteriaLabel = new QLabel(this);

    activeGroupCriteriaComboBox = new QComboBox(this);
    activeGroupCriteriaComboBox->addItem(tr("Main Type"), DeckListModelGroupCriteria::MAIN_TYPE);
    activeGroupCriteriaComboBox->addItem(tr("Mana Cost"), DeckListModelGroupCriteria::MANA_COST);
    activeGroupCriteriaComboBox->addItem(tr("Colors"), DeckListModelGroupCriteria::COLOR);
    connect(activeGroupCriteriaComboBox, qOverload<int>(&QComboBox::currentIndexChanged), this,
            &DeckEditorDeckDockWidget::applyActiveGroupCriteria);

    aIncrement = new QAction(QString(), this);
    aIncrement->setIcon(loadThemedIcon(QStringLiteral("icons/increment"), AppColor::Positive, IconStyle::Sticker));
    connect(aIncrement, &QAction::triggered, this, &DeckEditorDeckDockWidget::actIncrementSelection);
    auto *tbIncrement = new QToolButton(this);
    tbIncrement->setDefaultAction(aIncrement);

    aDecrement = new QAction(QString(), this);
    aDecrement->setIcon(loadThemedIcon(QStringLiteral("icons/decrement"), AppColor::Negative, IconStyle::Sticker));
    connect(aDecrement, &QAction::triggered, this, &DeckEditorDeckDockWidget::actDecrementSelection);
    auto *tbDecrement = new QToolButton(this);
    tbDecrement->setDefaultAction(aDecrement);

    aRemoveCard = new QAction(QString(), this);
    aRemoveCard->setIcon(loadThemedIcon(QStringLiteral("icons/remove_row"), AppColor::Negative, IconStyle::Sticker));
    connect(aRemoveCard, &QAction::triggered, this, &DeckEditorDeckDockWidget::actRemoveCard);
    auto *tbRemoveCard = new QToolButton(this);
    tbRemoveCard->setDefaultAction(aRemoveCard);

    aSwapCard = new QAction(QString(), this);
    aSwapCard->setIcon(loadThemedIcon(QStringLiteral("icons/swap")));
    connect(aSwapCard, &QAction::triggered, this, &DeckEditorDeckDockWidget::actSwapSelection);
    auto *tbSwapCard = new QToolButton(this);
    tbSwapCard->setDefaultAction(aSwapCard);

    auto *upperLayout = new QGridLayout;
    upperLayout->setObjectName("upperLayout");
    upperLayout->setContentsMargins(11, 11, 11, 0);

    upperLayout->addWidget(nameLabel, 0, 0);
    upperLayout->addWidget(nameEdit, 0, 1);
    upperLayout->addWidget(quickSettingsWidget, 0, 2);

    upperLayout->addWidget(commentsLabel, 1, 0);
    upperLayout->addWidget(commentsEdit, 1, 1);

    upperLayout->addWidget(formatLabel, 2, 0);
    upperLayout->addWidget(formatComboBox, 2, 1);

    upperLayout->addWidget(commanderBracketWidget, 3, 0, 1, 2);

    upperLayout->addWidget(bannerCardLabel, 4, 0);
    upperLayout->addWidget(bannerCardComboBox, 4, 1);

    playmatLabel = new QLabel();
    playmatLabel->setObjectName("playmatLabel");
    playmatLabel->setText(tr("Playmat"));
    playmatSettingsButton = new QPushButton(tr("Edit Playmat..."));
    connect(playmatSettingsButton, &QPushButton::clicked, this, &DeckEditorDeckDockWidget::openPlaymatSettings);
    upperLayout->addWidget(playmatLabel, 5, 0);
    upperLayout->addWidget(playmatSettingsButton, 5, 1);

    upperLayout->addWidget(deckTagsDisplayWidget, 6, 1);

    upperLayout->addWidget(activeGroupCriteriaLabel, 7, 0);
    upperLayout->addWidget(activeGroupCriteriaComboBox, 7, 1);

    hashLabel1 = new QLabel();
    hashLabel1->setObjectName("hashLabel1");
    auto *hashSizePolicy = new QSizePolicy();
    hashSizePolicy->setHorizontalPolicy(QSizePolicy::Fixed);
    hashLabel1->setSizePolicy(*hashSizePolicy);
    hashLabel = new LineEditUnfocusable;
    hashLabel->setObjectName("hashLabel");
    hashLabel->setReadOnly(true);
    hashLabel->setFrame(false);

    auto *lowerLayout = new QGridLayout;
    lowerLayout->setObjectName("lowerLayout");
    lowerLayout->addWidget(hashLabel1, 0, 0);
    lowerLayout->addWidget(hashLabel, 0, 1);
    lowerLayout->addWidget(tbIncrement, 0, 2);
    lowerLayout->addWidget(tbDecrement, 0, 3);
    lowerLayout->addWidget(tbRemoveCard, 0, 4);
    lowerLayout->addWidget(tbSwapCard, 0, 5);
    lowerLayout->addWidget(historyManagerWidget, 0, 6);
    lowerLayout->addWidget(deckView, 1, 0, 1, 7);

    // Create widgets for both layouts to make splitter work correctly
    auto *topWidget = new QWidget;
    topWidget->setObjectName("deckInfoPane");
    topWidget->setLayout(upperLayout);
    auto *bottomWidget = new QWidget;
    bottomWidget->setObjectName("deckListPane");
    bottomWidget->setLayout(lowerLayout);

    auto *split = new QSplitter;
    split->setObjectName("deckSplitter");
    split->setOrientation(Qt::Vertical);
    split->setChildrenCollapsible(true);
    split->addWidget(topWidget);
    split->addWidget(bottomWidget);
    split->setStretchFactor(0, 1);
    split->setStretchFactor(1, 4);

    auto *rightFrame = new QVBoxLayout;
    rightFrame->setObjectName("rightFrame");
    rightFrame->addWidget(split);

    auto *deckDockContents = new QWidget();
    deckDockContents->setObjectName("deckDockContents");
    deckDockContents->setLayout(rightFrame);
    setWidget(deckDockContents);

    refreshShortcuts();
    retranslateUi();

    connect(CardDatabaseManager::getInstance(), &CardDatabase::cardDatabaseLoadingFinished, this,
            &DeckEditorDeckDockWidget::initializeFormats);

    if (CardDatabaseManager::getInstance()->getLoadStatus() == LoadStatus::Ok) {
        initializeFormats();
    }
}

void DeckEditorDeckDockWidget::initializeFormats()
{
    QStringList allFormats = CardDatabaseManager::query()->getAllFormatsWithCount().keys();

    // Rebuilding the list is a view update, not a user edit. In particular,
    // clear() emits currentIndexChanged(-1), which must not clear the deck.
    const QSignalBlocker blocker(formatComboBox);
    formatComboBox->clear(); // Remove "Loading Database..."
    formatComboBox->setEnabled(true);

    // Populate with formats
    formatComboBox->addItem("", "");
    for (auto formatName : allFormats) {
        formatComboBox->addItem(formatName, formatName); // store the raw key in itemData
    }

    syncFormatSelection();

    commanderBracketWidget->setDeck(deckStateManager->getDeckListShared());
}

void DeckEditorDeckDockWidget::syncFormatSelection()
{
    if (!formatComboBox->isEnabled()) {
        return;
    }
    const QSignalBlocker blocker(formatComboBox);
    const QString format = deckStateManager->getMetadata().gameFormat;
    const int index = format.isEmpty() ? -1 : formatComboBox->findData(format);
    const QString unavailable = index < 0 && !format.isEmpty() ? tr("Unavailable: %1").arg(format) : QString();
    formatComboBox->setPlaceholderText(unavailable);
    formatComboBox->setToolTip(unavailable);
    formatComboBox->setCurrentIndex(index);
}

ExactCard DeckEditorDeckDockWidget::getCurrentCard()
{
    QModelIndex current = deckView->selectionModel()->currentIndex();
    if (!current.isValid()) {
        return {};
    }
    // The display role holds the localized card name; the edit role always carries the
    // canonical English name needed to look the card up in the database.
    const QString cardName = current.siblingAtColumn(DeckListModelColumns::CARD_NAME).data(Qt::EditRole).toString();
    const QString cardProviderID = current.siblingAtColumn(DeckListModelColumns::CARD_PROVIDER_ID).data().toString();
    const QModelIndex gparent = current.parent().parent();

    if (!gparent.isValid()) {
        return {};
    }

    const QString zoneName = gparent.siblingAtColumn(DeckListModelColumns::CARD_NAME).data(Qt::EditRole).toString();

    if (!current.model()->hasChildren(current.siblingAtColumn(DeckListModelColumns::CARD_AMOUNT))) {
        if (ExactCard selectedCard = CardDatabaseManager::query()->getCard({cardName, cardProviderID})) {
            return selectedCard;
        }
    }
    return {};
}

void DeckEditorDeckDockWidget::updateCard(const QModelIndex /*&current*/, const QModelIndex & /*previous*/)
{
    if (ExactCard card = getCurrentCard()) {
        emit selectedCardChanged(card);
    }
}

/**
 * @brief Writes the contents of the name textBox to the DeckStateManager
 */
void DeckEditorDeckDockWidget::writeName()
{
    QString name = nameEdit->text();
    deckStateManager->setName(name);
}

/**
 * @brief Writes the contents of the comments textBox to the DeckStateManager
 */
void DeckEditorDeckDockWidget::writeComments()
{
    QString comments = commentsEdit->toPlainText();
    deckStateManager->setComments(comments);
}

void DeckEditorDeckDockWidget::updateHash()
{
    hashLabel->setText(deckStateManager->getDeckHash());
}

void DeckEditorDeckDockWidget::updateBannerCardComboBox()
{
    // Store current banner card identity
    CardRef wanted = deckStateManager->getMetadata().bannerCard;

    // Block signals temporarily
    bool wasBlocked = bannerCardComboBox->blockSignals(true);

    // Clear the existing items in the combo box
    bannerCardComboBox->clear();

    // Collect unique (name, providerId) pairs
    QSet<QPair<QString, QString>> bannerCardSet;
    QList<CardRef> cardsInDeck = getModel()->getCardRefs();

    for (auto cardRef : cardsInDeck) {
        if (!CardDatabaseManager::query()->getCard(cardRef)) {
            continue;
        }

        // Insert one entry per distinct card, ignore copies
        bannerCardSet.insert({cardRef.name, cardRef.providerId});
    }

    // Convert to sorted list
    QList<QPair<QString, QString>> pairList = bannerCardSet.values();

    // Sort QList by the first() element of the QPair
    std::sort(pairList.begin(), pairList.end(),
              [](const auto &a, const auto &b) { return a.first.toLower() < b.first.toLower(); });

    // Add to combo box
    for (const auto &pair : pairList) {
        bannerCardComboBox->addItem(pair.first, QVariant::fromValue(pair));
    }

    // Try to find an index with a matching card
    int restoreIndex = findRestoreIndex(wanted, bannerCardComboBox);

    // Handle results
    if (restoreIndex != -1) {
        bannerCardComboBox->setCurrentIndex(restoreIndex);
    } else {
        // Add a placeholder "-" and set it as the current selection
        bannerCardComboBox->insertItem(0, "-");
        bannerCardComboBox->setCurrentIndex(0);
    }

    // Restore signal state
    bannerCardComboBox->blockSignals(wasBlocked);
}

/**
 * @brief Writes the selected bannerCard to the DeckStateManager
 */
void DeckEditorDeckDockWidget::writeBannerCard(int index)
{
    auto [name, id] = bannerCardComboBox->itemData(index).value<QPair<QString, QString>>();
    CardRef bannerCard = {name, id};
    deckStateManager->setBannerCard(bannerCard);
}

void DeckEditorDeckDockWidget::openPlaymatSettings()
{
    PlaymatInfo current = deckStateManager->getMetadata().playmat;

    PlaymatSettingsDialog dialog(current.card, current.params, this);
    if (dialog.exec() == QDialog::Accepted) {
        CardRef newCard = dialog.card();
        PlaymatParams newParams = dialog.params();

        if (newCard.isEmpty()) {
            deckStateManager->setPlaymat(PlaymatInfo{});
        } else {
            deckStateManager->setPlaymat({newCard, newParams});
        }

        updatePlaymatLabel();
    }
}

void DeckEditorDeckDockWidget::updatePlaymatLabel()
{
    CardRef playmat = deckStateManager->getMetadata().playmat.card;
    if (playmat.isEmpty()) {
        playmatSettingsButton->setText(tr("Edit Playmat..."));
    } else {
        playmatSettingsButton->setText(tr("Edit Playmat (%1)").arg(playmat.name));
    }
}

void DeckEditorDeckDockWidget::applyActiveGroupCriteria()
{
    getModel()->setActiveGroupCriteria(
        static_cast<DeckListModelGroupCriteria::Type>(activeGroupCriteriaComboBox->currentData(Qt::UserRole).toInt()));
    getModel()->sort(deckView->header()->sortIndicatorSection(), deckView->header()->sortIndicatorOrder());
}

void DeckEditorDeckDockWidget::updateShowBannerCardComboBox(const bool visible)
{
    bannerCardLabel->setHidden(!visible);
    bannerCardComboBox->setHidden(!visible);
}

void DeckEditorDeckDockWidget::updateShowTagsWidget(const bool visible)
{
    deckTagsDisplayWidget->setHidden(!visible);
}

void DeckEditorDeckDockWidget::syncBannerCardComboBoxSelectionWithDeck()
{
    if (deckStateManager->getMetadata().bannerCard.name == "") {
        if (bannerCardComboBox->findText("-") != -1) {
            bannerCardComboBox->setCurrentIndex(bannerCardComboBox->findText("-"));
        } else {
            bannerCardComboBox->insertItem(0, "-");
            bannerCardComboBox->setCurrentIndex(0);
        }
    } else {
        bannerCardComboBox->setCurrentText(deckStateManager->getMetadata().bannerCard.name);
    }
}

void DeckEditorDeckDockWidget::setSelectedIndex(const QModelIndex &newCardIndex, bool preserveWidgetFocus)
{
    const QModelIndex proxyIndex = proxy->mapFromSource(newCardIndex);

    deckView->clearSelection();
    deckView->setCurrentIndex(proxyIndex);
    deckView->scrollTo(proxyIndex);
    recursiveExpand(newCardIndex);

    if (!preserveWidgetFocus) {
        deckView->setFocus(Qt::FocusReason::MouseFocusReason);
    }
}

void DeckEditorDeckDockWidget::syncDisplayWidgetsToModel()
{
    nameEdit->blockSignals(true);
    nameEdit->setText(deckStateManager->getMetadata().name);
    nameEdit->blockSignals(false);

    commentsEdit->blockSignals(true);
    commentsEdit->setText(deckStateManager->getMetadata().comments);
    commentsEdit->blockSignals(false);

    bannerCardComboBox->blockSignals(true);
    syncBannerCardComboBoxSelectionWithDeck();
    updateBannerCardComboBox();
    bannerCardComboBox->blockSignals(false);
    updatePlaymatLabel();
    updateHash();

    syncFormatSelection();

    commanderBracketWidget->setDeck(deckStateManager->getDeckListShared());

    deckTagsDisplayWidget->blockSignals(true);
    deckTagsDisplayWidget->setTags(deckStateManager->getMetadata().tags);
    deckTagsDisplayWidget->blockSignals(false);
}

/**
 * @brief Convenience method to get the underlying model instance from the DeckStateManager
 */
DeckListModel *DeckEditorDeckDockWidget::getModel() const
{
    return deckStateManager->getModel();
}

void DeckEditorDeckDockWidget::selectPrevCard()
{
    changeSelectedCard(-1);
}

void DeckEditorDeckDockWidget::selectNextCard()
{
    changeSelectedCard(1);
}

/**
 * @brief Selects a card based on the change direction.
 *
 * @param changeBy The direction to change, -1 for previous, 1 for next.
 */
void DeckEditorDeckDockWidget::changeSelectedCard(int changeBy)
{
    if (changeBy == 0) {
        return;
    }

    // Get the current index of the selected item
    auto deckViewCurrentIndex = deckView->currentIndex();

    // For some reason, if the deckModel is modified but the view is not manually reselected,
    // currentIndex will return an index for the underlying deckModel instead of the proxy.
    // That index will return an invalid index when indexBelow/indexAbove crosses a header node,
    // causing the selection to fail to move down.
    //! \todo Figure out why it's happening so we can do a proper fix instead of a hacky workaround.
    if (deckViewCurrentIndex.model() == proxy->sourceModel()) {
        deckViewCurrentIndex = proxy->mapFromSource(deckViewCurrentIndex);
    }

    auto nextIndex = deckViewCurrentIndex.siblingAtRow(deckViewCurrentIndex.row() + changeBy);
    if (!nextIndex.isValid()) {
        nextIndex = deckViewCurrentIndex;

        // Increment to the next valid index, skipping header rows
        AbstractDecklistNode *node;
        do {
            if (changeBy > 0) {
                nextIndex = deckView->indexBelow(nextIndex);
            } else {
                nextIndex = deckView->indexAbove(nextIndex);
            }
            node = static_cast<AbstractDecklistNode *>(nextIndex.internalPointer());
        } while (node && node->isDeckHeader());
    }

    if (nextIndex.isValid()) {
        deckView->setCurrentIndex(nextIndex);
        deckView->setFocus(Qt::FocusReason::MouseFocusReason);
    }
}

/**
 * @brief Expands all parents of the given index.
 * @param sourceIndex The index to expand (model source index)
 */
void DeckEditorDeckDockWidget::recursiveExpand(const QModelIndex &sourceIndex)
{
    auto index = proxy->mapFromSource(sourceIndex);

    while (index.parent().isValid()) {
        index = index.parent();
        deckView->expand(index);
    }
}

/**
 * @brief Fully expands all levels of the deck view
 */
void DeckEditorDeckDockWidget::expandAll()
{
    deckView->expandRecursively(deckView->rootIndex());
}

/**
 * Gets the source index of all the currently selected card nodes in the decklist table.
 * The list is in reverse order of the visual selection, so that rows can be deleted while iterating over them.
 *
 * @return A list containing the source indices of all selected card nodes
 */
QModelIndexList DeckEditorDeckDockWidget::getSelectedCardNodeSourceIndices() const
{
    auto selectedRows = deckView->selectionModel()->selectedRows();

    const auto mapToSource = [this](const QModelIndex &index) { return proxy->mapToSource(index); };
    std::transform(selectedRows.begin(), selectedRows.end(), selectedRows.begin(), mapToSource);

    const auto notLeafNode = [this](const QModelIndex &sourceIndex) { return getModel()->hasChildren(sourceIndex); };
    selectedRows.erase(std::remove_if(selectedRows.begin(), selectedRows.end(), notLeafNode), selectedRows.end());

    std::reverse(selectedRows.begin(), selectedRows.end());
    return selectedRows;
}

void DeckEditorDeckDockWidget::actAddCard(const ExactCard &card, const QString &zoneName)
{
    if (!card) {
        return;
    }

    deckStateManager->addCard(card, zoneName);
}

void DeckEditorDeckDockWidget::actIncrementSelection()
{
    auto selectedRows = getSelectedCardNodeSourceIndices();

    for (const auto &sourceIndex : selectedRows) {
        offsetCountAtIndex(sourceIndex, true);
    }
}

void DeckEditorDeckDockWidget::actSwapCard(const ExactCard &card, const QString &zoneName)
{

    QModelIndex foundCard =
        getModel()->findCard(card.getName(), zoneName, DeckListModel::printingRefOf(card.getPrinting()));
    if (!foundCard.isValid()) {
        foundCard = getModel()->findCard(card.getName(), zoneName);
    }

    deckStateManager->swapCardAtIndex(foundCard);
}

void DeckEditorDeckDockWidget::actSwapSelection()
{
    auto selectedRows = getSelectedCardNodeSourceIndices();

    //! \todo Remove the hack and also handle reselection when all rows of a multi-selection gets deleted.
    // Hack: maintains old reselection behavior when single-selection row is deleted.
    if (selectedRows.length() == 1) {
        deckView->setSelectionMode(QAbstractItemView::SingleSelection);
    }

    for (const auto &sourceIndex : selectedRows) {
        deckStateManager->swapCardAtIndex(sourceIndex);
    }

    deckView->setSelectionMode(QAbstractItemView::ExtendedSelection);

    update();
}

void DeckEditorDeckDockWidget::actDecrementSelection()
{
    auto selectedRows = getSelectedCardNodeSourceIndices();

    //! \todo Remove the hack and also handle reselection when all rows of a multi-selection gets deleted.
    // Hack: maintains old reselection behavior when single-selection row is deleted.
    if (selectedRows.length() == 1) {
        deckView->setSelectionMode(QAbstractItemView::SingleSelection);
    }

    for (const auto &sourceIndex : selectedRows) {
        offsetCountAtIndex(sourceIndex, false);
    }

    deckView->setSelectionMode(QAbstractItemView::ExtendedSelection);
}

void DeckEditorDeckDockWidget::actRemoveCard()
{
    auto selectedRows = getSelectedCardNodeSourceIndices();

    //! \todo Remove the hack and also handle reselection when all rows of a multi-selection gets deleted.
    // Hack: maintains old reselection behavior when single-selection row is deleted.
    if (selectedRows.length() == 1) {
        deckView->setSelectionMode(QAbstractItemView::SingleSelection);
    }

    for (const auto &sourceIndex : selectedRows) {
        deckStateManager->removeCardAtIndex(sourceIndex);
    }

    deckView->setSelectionMode(QAbstractItemView::ExtendedSelection);
}

/**
 * @brief Increments or decrements the amount of the card node at the index by 1.
 * @param idx The source index
 * @param isIncrement If true, increments the count. If false, decrements the count
 */
void DeckEditorDeckDockWidget::offsetCountAtIndex(const QModelIndex &idx, bool isIncrement)
{
    if (!idx.isValid() || getModel()->hasChildren(idx)) {
        return;
    }

    if (isIncrement) {
        deckStateManager->incrementCountAtIndex(idx);
    } else {
        deckStateManager->decrementCountAtIndex(idx);
    }
}

void DeckEditorDeckDockWidget::decklistCustomMenu(QPoint point)
{
    const QModelIndex sourceIndex = proxy->mapToSource(deckView->indexAt(point));

    QMenu menu;

    const bool isCustomZoneRow = sourceIndex.isValid() && sourceIndex.data(DeckRoles::IsCustomZoneRole).toBool();
    const bool isBoardZoneRow = sourceIndex.isValid() && !isCustomZoneRow && !sourceIndex.parent().isValid();
    const bool isCardRow =
        sourceIndex.isValid() && !isCustomZoneRow && !isBoardZoneRow && !getModel()->hasChildren(sourceIndex);

    // Walk the row up to its top-level node to find the hosting board. Cards in
    // the tokens board cannot be moved (moveCardsToZone filters them out), so
    // the move menu is skipped for them.
    QString currentBoardName;
    QModelIndex board = sourceIndex.parent();
    while (board.isValid() && board.parent().isValid()) {
        board = board.parent();
    }
    if (board.isValid()) {
        currentBoardName = board.siblingAtColumn(DeckListModelColumns::CARD_NAME).data(Qt::EditRole).toString();
    }

    if (isCardRow) {
        if (currentBoardName != DECK_ZONE_TOKENS) {
            // A right-click inside the selection acts on every selected card;
            // a right-click outside it acts on the clicked row only.
            const QModelIndexList selectedIndices = getSelectedCardNodeSourceIndices();
            const QModelIndex clickedIndex = sourceIndex.siblingAtColumn(DeckListModelColumns::CARD_AMOUNT);
            const QModelIndexList moveIndices =
                selectedIndices.contains(clickedIndex) ? selectedIndices : QModelIndexList{sourceIndex};
            addMoveToZoneMenu(&menu, moveIndices, currentBoardName);
            menu.addSeparator();
        }
    } else if (isCustomZoneRow) {
        const QString zoneName =
            sourceIndex.siblingAtColumn(DeckListModelColumns::CARD_NAME).data(Qt::EditRole).toString();

        QAction *renameAction = menu.addAction(tr("&Rename zone..."));
        connect(renameAction, &QAction::triggered, this, [this, zoneName] {
            // The unchanged name must not validate as a duplicate.
            const QString newName =
                DeckZoneDialog::promptForRename(this, zoneName, [this, zoneName](const QString &candidate) {
                    return candidate == zoneName ? QString() : deckStateManager->validateNewZoneName(candidate);
                });
            if (!newName.isEmpty() && newName != zoneName) {
                deckStateManager->renameCustomZone(zoneName, newName);
            }
        });

        QMenu *boardMenu = menu.addMenu(tr("Change &board"));
        addChangeBoardMenu(boardMenu, zoneName);

        QAction *deleteAction = menu.addAction(tr("&Delete zone"));
        const bool zoneHasCards = getModel()->hasChildren(sourceIndex);
        deleteAction->setEnabled(!zoneHasCards);
        if (zoneHasCards) {
            deleteAction->setToolTip(tr("Move or remove all cards first."));
            menu.setToolTipsVisible(true);
        }
        connect(deleteAction, &QAction::triggered, this, [this, zoneName] {
            const auto result =
                QMessageBox::warning(this, tr("Delete zone"), tr("Delete the zone \"%1\"?").arg(zoneName),
                                     QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
            if (result == QMessageBox::Yes) {
                deckStateManager->removeCustomZone(zoneName);
            }
        });
        menu.addSeparator();
    } else if (isBoardZoneRow) {
        const QString boardName =
            sourceIndex.siblingAtColumn(DeckListModelColumns::CARD_NAME).data(Qt::EditRole).toString();
        // Tokens cannot host custom zones, so only offer the action on real boards.
        const bool canHostCustomZones =
            boardName == DECK_ZONE_MAIN || boardName == DECK_ZONE_SIDE || boardName == DECK_ZONE_MAYBEBOARD;
        if (canHostCustomZones) {
            addNewZoneAction(&menu, boardName);
            menu.addSeparator();
        }
    } else if (!sourceIndex.isValid()) {
        addNewZoneAction(&menu);
        menu.addSeparator();
    }

    QAction *selectPrinting = menu.addAction(tr("Select Printing"));
    connect(selectPrinting, &QAction::triggered, deckEditor, &AbstractTabDeckEditor::showPrintingSelector);

    menu.exec(deckView->mapToGlobal(point));
}

/** @brief What identifies a card row once the model tree around it may be rebuilt. */
struct CardIdentity
{
    QString cardName;
    PrintingRef printing;
    QString currentZoneName;
};

/**
 * @brief Returns the zone a card row lives in: the nearest custom-zone ancestor,
 * else the nearest top-level zone (board zone or legacy zone).
 */
static QString zoneNameForCardIndex(const QModelIndex &index)
{
    for (QModelIndex ancestor = index.parent(); ancestor.isValid(); ancestor = ancestor.parent()) {
        if (ancestor.data(DeckRoles::IsCustomZoneRole).toBool() || !ancestor.parent().isValid()) {
            return ancestor.siblingAtColumn(DeckListModelColumns::CARD_NAME).data(Qt::EditRole).toString();
        }
    }
    return {};
}

/**
 * @brief Snapshots the identity of every card row in @a indices, skipping invalid
 * and non-card rows.
 */
static QList<CardIdentity> cardIdentitiesOf(const QModelIndexList &indices)
{
    QList<CardIdentity> identities;
    identities.reserve(indices.size());
    for (const QModelIndex &index : indices) {
        if (!index.isValid() || !index.data(DeckRoles::IsCardRole).toBool()) {
            continue;
        }
        identities.append(CardIdentity{
            .cardName = index.siblingAtColumn(DeckListModelColumns::CARD_NAME).data(Qt::EditRole).toString(),
            .printing =
                PrintingRef{
                    .setCode = index.siblingAtColumn(DeckListModelColumns::CARD_SET).data(Qt::DisplayRole).toString(),
                    .collectorNumber = index.siblingAtColumn(DeckListModelColumns::CARD_COLLECTOR_NUMBER)
                                           .data(Qt::DisplayRole)
                                           .toString(),
                    .providerId =
                        index.siblingAtColumn(DeckListModelColumns::CARD_PROVIDER_ID).data(Qt::DisplayRole).toString(),
                },
            .currentZoneName = zoneNameForCardIndex(index),
        });
    }
    return identities;
}

void DeckEditorDeckDockWidget::addMoveToZoneMenu(QMenu *menu,
                                                 const QModelIndexList &sourceCardIndices,
                                                 const QString &currentBoardName)
{
    const auto addMoveAction = [this, sourceCardIndices](QMenu *targetMenu, const QString &targetZoneName,
                                                         const QString &label) {
        QAction *action = targetMenu->addAction(label);
        const bool enabled = deckStateManager->canMoveCardsToZone(sourceCardIndices, targetZoneName);
        action->setEnabled(enabled);
        if (enabled) {
            connect(action, &QAction::triggered, this, [this, sourceCardIndices, targetZoneName] {
                deckStateManager->moveCardsToZone(sourceCardIndices, targetZoneName);
            });
        }
    };

    const auto tree = deckStateManager->getDeckListShared()->getTree();

    QMenu *moveMenu = menu->addMenu(tr("Move to &zone"));

    for (const QString &boardName : InnerDecklistNode::boardZoneNames()) {
        const QString boardLabel = InnerDecklistNode::visibleNameFromName(boardName);
        const auto customZones = tree->getCustomZones(boardName);

        // Boards with zones nest their children so no two menu entries share a
        // visible name: "Maindeck ▸ { Maindeck (whole board), Removal, … }".
        // An entry is enabled when at least one selected card would move.
        if (!customZones.isEmpty()) {
            QMenu *boardSubmenu = moveMenu->addMenu(boardLabel);
            addMoveAction(boardSubmenu, boardName, boardLabel);
            for (const auto *customZone : customZones) {
                addMoveAction(boardSubmenu, customZone->getName(), customZone->getName());
            }
        } else {
            addMoveAction(moveMenu, boardName, boardLabel);
        }
    }

    moveMenu->addSeparator();

    QAction *newZoneAction = moveMenu->addAction(tr("Create new zone and move &here..."));
    connect(newZoneAction, &QAction::triggered, this, [this, sourceCardIndices, currentBoardName] {
        // Resolve every card's identity before creating the zone:
        // createNewCustomZone rebuilds the model tree, so the captured indexes'
        // internal pointers are freed by the time they would be used.
        const QList<CardIdentity> identities = cardIdentitiesOf(sourceCardIndices);
        if (identities.isEmpty()) {
            return;
        }

        const QString zoneName = createNewCustomZone(currentBoardName);
        if (zoneName.isEmpty()) {
            return;
        }

        // Re-find the cards: the old indexes are no longer safe since rows were
        // rebuilt. Mirror DeckStateManager::decrementCard's re-find pattern.
        QModelIndexList refreshed;
        for (const CardIdentity &identity : identities) {
            const QModelIndex index =
                getModel()->findCard(identity.cardName, identity.currentZoneName, identity.printing);
            if (index.isValid()) {
                refreshed.append(index);
            }
        }

        deckStateManager->moveCardsToZone(refreshed, zoneName);
    });
}

void DeckEditorDeckDockWidget::addChangeBoardMenu(QMenu *menu, const QString &zoneName)
{
    const auto tree = deckStateManager->getDeckListShared()->getTree();
    for (const QString &boardName : InnerDecklistNode::boardZoneNames()) {
        QAction *action = menu->addAction(InnerDecklistNode::visibleNameFromName(boardName));

        // The board currently holding the zone is marked instead of offered.
        // Duplicate names cannot come up through the editor, so this doubles as
        // the uniqueness guard for imported decks.
        bool holdsTheZone = false;
        for (const auto *customZone : tree->getCustomZones(boardName)) {
            if (customZone->getName() == zoneName) {
                holdsTheZone = true;
                break;
            }
        }
        if (holdsTheZone) {
            action->setCheckable(true);
            action->setChecked(true);
            continue;
        }

        connect(action, &QAction::triggered, this,
                [this, zoneName, boardName] { deckStateManager->moveCustomZone(zoneName, boardName); });
    }
}

void DeckEditorDeckDockWidget::addNewZoneAction(QMenu *menu, const QString &initialBoardName)
{
    QAction *newZoneAction = menu->addAction(tr("Create &new zone..."));
    connect(newZoneAction, &QAction::triggered, this,
            [this, initialBoardName] { createNewCustomZone(initialBoardName); });
}

QString DeckEditorDeckDockWidget::createNewCustomZone(const QString &initialBoardName)
{
    QString boardName;
    const QString zoneName =
        DeckZoneDialog::promptForNewZone(this, initialBoardName, &boardName, [this](const QString &candidate) {
            return deckStateManager->validateNewZoneName(candidate);
        });
    if (!zoneName.isEmpty()) {
        deckStateManager->createCustomZone(boardName, zoneName);
    }
    return zoneName;
}

void DeckEditorDeckDockWidget::refreshShortcuts()
{
    ShortcutsSettings &shortcuts = SettingsCache::instance().shortcuts();
    aRemoveCard->setShortcuts(shortcuts.getShortcut("TabDeckEditor/aRemoveCard"));
    aIncrement->setShortcuts(shortcuts.getShortcut("TabDeckEditor/aIncrement"));
    aDecrement->setShortcuts(shortcuts.getShortcut("TabDeckEditor/aDecrement"));
}

void DeckEditorDeckDockWidget::retranslateUi()
{
    setWindowTitle(tr("Deck"));

    nameLabel->setText(tr("Deck &name:"));
    quickSettingsWidget->setToolTip(tr("Banner Card/Tags Visibility Settings"));
    showBannerCardCheckBox->setText(tr("Show banner card selection menu"));
    showTagsWidgetCheckBox->setText(tr("Show tags selection menu"));
    commentsLabel->setText(tr("&Comments:"));
    activeGroupCriteriaLabel->setText(tr("Group by:"));
    formatLabel->setText(tr("Format:"));
    syncFormatSelection();
    commanderBracketWidget->retranslateUi();

    hashLabel1->setText(tr("Hash:"));

    aIncrement->setText(tr("&Increment number"));
    aDecrement->setText(tr("&Decrement number"));
    aRemoveCard->setText(tr("&Remove row"));
    aSwapCard->setText(tr("Swap card to/from sideboard"));
}
