#include "dlg_load_deck_from_clipboard.h"

#include "../../../client/settings/cache_settings.h"
#include "../../../client/settings/shortcuts_settings.h"
#include "../../deck_loader/card_node_function.h"
#include "../../deck_loader/deck_loader.h"

#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QDialogButtonBox>
#include <QFlags>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QMessageBox>
#include <QMimeData>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTextStream>
#include <QTimer>
#include <QVBoxLayout>
#include <QtDebug>
#include <functional>
#include <libcockatrice/card/import/card_name_normalizer.h>
#include <qnamespace.h>

class QWidget;

/**
 * Creates the main layout and connects the signals that are common to all versions of this window
 */
AbstractDlgDeckTextEdit::AbstractDlgDeckTextEdit(QWidget *parent) : QDialog(parent)
{
    setObjectName("dlgDeckTextEdit");

    contentsEdit = new QPlainTextEdit;
    contentsEdit->setObjectName("contentsEdit");

    refreshButton = new QPushButton(tr("&Refresh"));
    connect(refreshButton, &QPushButton::clicked, this, &AbstractDlgDeckTextEdit::actRefresh);

    auto *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttonBox->setObjectName("buttonBox");
    buttonBox->addButton(refreshButton, QDialogButtonBox::ActionRole);
    connect(buttonBox, &QDialogButtonBox::accepted, this, &AbstractDlgDeckTextEdit::actOK);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &AbstractDlgDeckTextEdit::reject);

    loadSetNameAndNumberCheckBox = new QCheckBox(tr("Parse Set Name and Number (if available)"));
    loadSetNameAndNumberCheckBox->setChecked(true);

    auto *buttonLayout = new QHBoxLayout;
    buttonLayout->addWidget(loadSetNameAndNumberCheckBox);
    buttonLayout->addWidget(buttonBox);

    auto *mainLayout = new QVBoxLayout;
    mainLayout->addWidget(contentsEdit);
    mainLayout->addLayout(buttonLayout);

    setLayout(mainLayout);

    resize(500, 500);

    connect(&SettingsCache::instance().shortcuts(), &ShortcutsSettings::shortCutChanged, this,
            &AbstractDlgDeckTextEdit::refreshShortcuts);
    refreshShortcuts();
}

void AbstractDlgDeckTextEdit::refreshShortcuts()
{
    refreshButton->setShortcut(
        SettingsCache::instance().shortcuts().getSingleShortcut("DlgLoadDeckFromClipboard/refreshButton"));
}

/**
 * Replaces the contents of the contentsEdit with the given text.
 * @param text The text
 */
void AbstractDlgDeckTextEdit::setText(const QString &text)
{
    contentsEdit->setPlainText(text);
}

/**
 * Tries to load the current contents of the contentsEdit into the deckList
 *
 * @param deckList The deckList to load the deck into
 * @return Whether the loading was successful
 */
bool AbstractDlgDeckTextEdit::loadIntoDeck(DeckList &deckList) const
{
    QString buffer = contentsEdit->toPlainText();

    if (buffer.contains("<cockatrice_deck version=\"1\">")) {
        return deckList.loadFromString_Native(buffer);
    }

    QTextStream stream(&buffer);

    if (deckList.loadFromStream_Plain(stream, true, CardNameNormalizer())) {
        if (loadSetNameAndNumberCheckBox->isChecked()) {
            deckList.forEachCard(CardNodeFunction::ResolveProviderId());
        } else {
            deckList.forEachCard(CardNodeFunction::ClearPrintingData());
        }
        return true;
    }

    return false;
}

void AbstractDlgDeckTextEdit::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Return && event->modifiers() & Qt::ControlModifier) {
        event->accept();
        actOK();
        return;
    }
    QDialog::keyPressEvent(event);
}

/**
 * Creates the dialog window for the "Load deck from clipboard" action
 *
 * @param parent The parent widget
 */
DlgLoadDeckFromClipboard::DlgLoadDeckFromClipboard(QWidget *parent) : AbstractDlgDeckTextEdit(parent)
{
    setWindowTitle(tr("Load deck from clipboard"));

    // Defer the initial clipboard read until the event loop is running and the dialog is shown.
    // On Wayland the clipboard offer is only delivered to a focused surface, and reading it
    // synchronously during construction can crash inside Qt.
    QTimer::singleShot(0, this, &DlgLoadDeckFromClipboard::actRefresh);
}

void DlgLoadDeckFromClipboard::actRefresh()
{
    QClipboard *clipboard = QApplication::clipboard();
    if (clipboard == nullptr) {
        qWarning() << "DlgLoadDeckFromClipboard: no clipboard available";
        setText({});
        return;
    }

    const QMimeData *mimeData = clipboard->mimeData();
    if (mimeData == nullptr || !mimeData->hasText()) {
        qWarning() << "DlgLoadDeckFromClipboard: clipboard has no text data"
                   << (mimeData ? mimeData->formats() : QStringList());
        setText({});
        return;
    }

    setText(mimeData->text());
}

void DlgLoadDeckFromClipboard::actOK()
{
    if (loadIntoDeck(deckList)) {
        accept();
    } else {
        QMessageBox::critical(this, tr("Error"), tr("Invalid deck list."));
    }
}

/**
 * Creates the dialog window for the "Edit deck in clipboard" action
 *
 * @param _deckList The existing deck in the deck editor.
 * @param _annotated Whether to add annotations to the text that is loaded from the deck
 * @param parent The parent widget
 */
DlgEditDeckInClipboard::DlgEditDeckInClipboard(const DeckList &_deckList, bool _annotated, QWidget *parent)
    : AbstractDlgDeckTextEdit(parent), deckList(_deckList), annotated(_annotated)
{
    setWindowTitle(tr("Edit deck in clipboard"));

    DlgEditDeckInClipboard::actRefresh();
}

/**
 * Loads the contents of the DeckList into a String. Always loads it with addSetNameAndNumber=true
 * @param deckList The deck to load
 * @param addComments Whether to add annotations
 * @return A QString
 */
static QString deckListToString(const DeckList &deckList, bool addComments)
{
    QString buffer;
    QTextStream stream(&buffer);
    DeckLoader::saveToStream_Plain(stream, deckList, addComments);
    return buffer;
}

void DlgEditDeckInClipboard::actRefresh()
{
    setText(deckListToString(deckList, annotated));
}

void DlgEditDeckInClipboard::actOK()
{
    if (loadIntoDeck(deckList)) {
        accept();
    } else {
        QMessageBox::critical(this, tr("Error"), tr("Invalid deck list."));
    }
}