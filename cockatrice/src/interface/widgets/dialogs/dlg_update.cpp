#include "dlg_update.h"

#include "../update/client_update_widget.h"

#include <QPoint>
#include <QPushButton>
#include <QSize>
#include <QVBoxLayout>
#include <libcockatrice/utility/qt_utils.h>

namespace
{
/// The notes-sized frame the dialog opens at. A running check drops it so the wait is a compact
/// card; the card's releaseShown() puts it back before the notes are shown.
constexpr QSize UPDATE_DIALOG_MINIMUM_SIZE{460, 340};
constexpr QSize UPDATE_DIALOG_PREFERRED_SIZE{560, 520};
} // namespace

DlgUpdate::~DlgUpdate() = default;

DlgUpdate::DlgUpdate(QWidget *parent, Release *knownRelease, bool knownCompatible) : QDialog(parent)
{
    setObjectName("updateDialog");
    setWindowTitle(tr("Cockatrice Update"));
    setMinimumSize(UPDATE_DIALOG_MINIMUM_SIZE);
    resize(UPDATE_DIALOG_PREFERRED_SIZE);

    card = new ClientUpdateWidget(this);
    closeButton = new QPushButton(tr("Close"), this);
    closeButton->setObjectName("updateCloseButton");
    card->setDialogCloseButton(closeButton);
    connect(closeButton, &QPushButton::clicked, this, &DlgUpdate::reject);

    auto *layout = QtUtils::makeLayout<QVBoxLayout>(this, 12, 4);
    layout->addWidget(card);

    connect(card, &ClientUpdateWidget::checkFinished, this, &DlgUpdate::checkFinished);
    connect(card, &ClientUpdateWidget::notesShown, this, &DlgUpdate::notesShown);
    connect(card, &ClientUpdateWidget::downloadCompleted, this, &DlgUpdate::downloadCompleted);
    // The installer hand-off ends this dialog, exactly as it closed before the extraction.
    connect(card, &ClientUpdateWidget::downloadCompleted, this, &DlgUpdate::close);
    connect(card, &ClientUpdateWidget::checkStarted, this, [this] {
        // With the notes view hidden the layout has no item left to take the spare height and
        // spreads it into even gaps between the remaining rows. Drop the notes-sized frame for
        // the wait so the check is a compact card; releaseShown() restores it.
        setMinimumHeight(0);
        this->layout()->activate();
        resize(width(), sizeHint().height());
    });
    connect(card, &ClientUpdateWidget::releaseShown, this, [this] {
        const bool wasVisible = isVisible();
        const QPoint oldCenter = wasVisible ? frameGeometry().center() : QPoint();
        setMinimumSize(UPDATE_DIALOG_MINIMUM_SIZE);
        resize(UPDATE_DIALOG_PREFERRED_SIZE);
        if (wasVisible) {
            // Keep the dialog centered where it was instead of growing down from the top-left.
            move(pos() + oldCenter - frameGeometry().center());
        }
    });
    connect(card, &ClientUpdateWidget::contentShrunk, this, &DlgUpdate::fitToContent);
    connect(card, &ClientUpdateWidget::downloadingChanged, this, [this](bool downloading) {
        if (downloading) {
            // Pin the height while the progress bar takes the notes' space so the dialog cannot grow.
            setMinimumHeight(height());
            setMaximumHeight(height());
        } else {
            setMaximumHeight(QWIDGETSIZE_MAX);
            setMinimumSize(UPDATE_DIALOG_MINIMUM_SIZE);
        }
        this->layout()->activate();
    });

    if (knownRelease != nullptr) {
        // The startup check already fetched this release; a second request would only make the
        // dialog wait.
        card->showRelease(knownRelease, true, knownCompatible);
    } else {
        card->beginCheck();
    }
}

void DlgUpdate::done(int result)
{
    // Leaving the dialog abandons the partial download.
    card->cancelDownload();
    QDialog::done(result);
}

void DlgUpdate::fitToContent()
{
    // The notes-sized height floor would otherwise keep the empty area the notes view left behind.
    setMinimumHeight(0);
    layout()->activate();
    resize(width(), sizeHint().height());
    setMinimumHeight(height());
}

#ifdef WITH_GUI_TEST
void DlgUpdate::showReleaseForTest(bool needToUpdate, bool isCompatible)
{
    card->showReleaseForTest(needToUpdate, isCompatible);
}

void DlgUpdate::showCheckingForTest()
{
    card->showCheckingForTest();
}
#endif
