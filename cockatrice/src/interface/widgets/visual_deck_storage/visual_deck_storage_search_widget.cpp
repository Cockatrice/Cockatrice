#include "visual_deck_storage_search_widget.h"

#include "../../../filters/syntax_help.h"
#include "../../theme_icon.h"

#include <QAction>
#include <QHBoxLayout>
#include <QIcon>
#include <QLineEdit>
#include <QStringLiteral>
#include <QTimer>
#include <libcockatrice/utility/qt_utils.h>

/**
 * @brief Constructs a search bar for filtering decks in the Visual Deck Storage.
 *
 * Provides a search bar that allows users to search decks by filename or search
 * expression, with a debounced timer to trigger the search after the user stops typing.
 *
 * @param parent The parent widget.
 */
VisualDeckStorageSearchWidget::VisualDeckStorageSearchWidget(QWidget *parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("searchWidget"));
    layout = QtUtils::makeLayout<QHBoxLayout>(this);
    setLayout(layout);

    searchBar = new QLineEdit(this);
    searchBar->setObjectName(QStringLiteral("deckSearchBar"));
    searchBar->setPlaceholderText(tr("Search by filename (or search expression)"));
    searchBar->setClearButtonEnabled(true);
    searchBar->addAction(loadThemedIcon(QStringLiteral("icons/search"), IconTint::quiet()), QLineEdit::LeadingPosition);

    auto help = searchBar->addAction(loadThemedIcon(QStringLiteral("icons/info"), IconTint::quiet()),
                                     QLineEdit::TrailingPosition);
    connect(help, &QAction::triggered, this, [this] { createDeckSearchSyntaxHelpWindow(searchBar); });

    layout->addWidget(searchBar);

    // Add a debounce timer for the search bar to limit frequent updates
    searchDebounceTimer = new QTimer(this);
    searchDebounceTimer->setSingleShot(true);
    connect(searchBar, &QLineEdit::textChanged, this, [this]() {
        searchDebounceTimer->start(300); // 300ms debounce
    });

    connect(searchDebounceTimer, &QTimer::timeout, this, [this] { emit searchTextChanged(searchBar->text()); });
}
