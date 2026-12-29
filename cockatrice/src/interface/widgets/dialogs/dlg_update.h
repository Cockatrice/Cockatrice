/**
 * @file dlg_update.h
 * @ingroup ClientUpdateDialogs
 */
//! \todo Document this file.

#ifndef DLG_UPDATE_H
#define DLG_UPDATE_H

#include <QDialog>
#include <qtmetamacros.h>

class ClientUpdateWidget;
class QPushButton;
class Release;

class DlgUpdate : public QDialog
{
    Q_OBJECT
public:
    /**
     * @param parent Window that owns the dialog and receives the installer hand-off.
     * @param knownRelease A release the startup check already fetched; skips the second request.
     * @param knownCompatible Whether that release has an automatic download for this platform.
     */
    explicit DlgUpdate(QWidget *parent, Release *knownRelease = nullptr, bool knownCompatible = false);
    ~DlgUpdate() override;

    void done(int result) override;

#ifdef WITH_GUI_TEST
    void showReleaseForTest(bool needToUpdate, bool isCompatible);
    void showCheckingForTest();
#endif

signals:
    /** Outcome of a live check, for the window's update glyph. */
    void checkFinished(bool needToUpdate, bool isCompatible, Release *release);
    /** @p release's notes are on screen, so the window can clear its unread mark. */
    void notesShown(Release *release);
    /** The installer was handed off after a finished download. */
    void downloadCompleted();

private slots:
    /** Shrinks the dialog to its laid-out content; used by the terminal no-notes states. */
    void fitToContent();

private:
    ClientUpdateWidget *card;
    QPushButton *closeButton;
};

#endif // DLG_UPDATE_H
