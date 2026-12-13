/**
 * @file dlg_feedback_report.h
 * @ingroup Dialogs
 */

#ifndef DLG_FEEDBACK_REPORT_H
#define DLG_FEEDBACK_REPORT_H

#include "../../../client/feedback/feedback_identity.h"
#include "../../../client/feedback/feedback_report.h"
#include "../../../client/feedback/feedback_submitter.h"

#include <QDialog>
#include <QString>
#include <libcockatrice/settings/feedback_settings.h>
#include <qtmetamacros.h>

class QCheckBox;
class QCloseEvent;
class QComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QStackedLayout;
class QToolButton;
class QWidget;

class FeedbackSubmitter;
struct FeedbackResult;

/**
 * @brief Help -> Send Feedback…: one anonymous report, or a saved copy.
 *
 * The form page holds the structured report (type, area, details, optional log
 * excerpt) plus the privacy line and the install id. A logged-in user can send
 * their confirmed username instead of the random install id. Send stays
 * disabled while a required field is missing or a submission is in flight. The
 * result page replaces it in
 * the same dialog: the Sentry event id, or the path of a locally saved report —
 * either the mock mode fallback or the save offered after a failed send, which
 * carries its own wording.
 *
 * The submitter is injected (created in main(), like CrashReporter). The dialog
 * never calls sentry-native; a failed send offers Save locally / Discard /
 * Cancel, mirroring DlgCrashReport.
 */
class DlgFeedbackReport : public QDialog
{
    Q_OBJECT
public:
    explicit DlgFeedbackReport(FeedbackSubmitter *submitter,
                               QWidget *parent = nullptr,
                               const QString &userName = QString());

    /// The redacted log excerpt a report would carry, or an empty string.
    static QString buildLogExcerpt();

protected:
    void changeEvent(QEvent *event) override;
    void reject() override;
    void closeEvent(QCloseEvent *event) override;

private:
    FeedbackSubmitter *submitter = nullptr;
    FeedbackSettings &settings;
    FeedbackIdentity identity;
    /// Empty when not logged in; the dialog then has no username choice.
    QString confirmedUserName;

    QStackedLayout *stack = nullptr;
    QWidget *formPage = nullptr;
    QWidget *resultPage = nullptr;

    QComboBox *typeCombo = nullptr;
    QComboBox *areaCombo = nullptr;
    QWidget *areaOtherRow = nullptr;
    QLineEdit *areaOtherEdit = nullptr;
    QLabel *areaOtherLabel = nullptr;
    QLabel *typeLabel = nullptr;
    QLabel *areaLabel = nullptr;
    QLabel *detailsLabel = nullptr;
    QPlainTextEdit *detailsEdit = nullptr;
    QCheckBox *includeLogCheck = nullptr;
    QToolButton *previewButton = nullptr;
    QPlainTextEdit *previewArea = nullptr;
    QLabel *privacyLabel = nullptr;
    QCheckBox *includeUserNameCheck = nullptr;
    QWidget *installIdRow = nullptr;
    QLabel *installIdLabel = nullptr;
    QPushButton *resetIdButton = nullptr;
    QLabel *resetStatusLabel = nullptr;
    QPushButton *sendButton = nullptr;
    QPushButton *cancelButton = nullptr;

    QLabel *resultLabel = nullptr;
    QLabel *eventIdHintLabel = nullptr;
    QLineEdit *eventIdEdit = nullptr;
    QPushButton *copyIdButton = nullptr;
    QPushButton *closeButton = nullptr;

    bool sending = false;
    FeedbackReport pendingReport;

    void buildUi();
    void retranslateUi();
    void refreshAreas();
    void refreshIdentity();
    void refreshForm();
    void actAreaChanged();
    void actDetailsChanged();
    void actIdentityChanged();
    void updatePreview();
    void updateSendButton();
    [[nodiscard]] QString selectedAreaId() const;
    [[nodiscard]] FeedbackType selectedType() const;
    [[nodiscard]] bool formIsValid() const;
    [[nodiscard]] FeedbackReport makeReport();
    void showResultPage(const FeedbackResult &result, bool savedAfterFailure = false);

private slots:
    void actSend();
    void actResetId();
    void actTogglePreview(bool checked);
    void actCopyEventId();
    void handleResult(const FeedbackResult &result);
};

#endif // DLG_FEEDBACK_REPORT_H
