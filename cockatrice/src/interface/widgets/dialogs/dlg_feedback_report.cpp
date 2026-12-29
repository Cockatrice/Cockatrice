#include "dlg_feedback_report.h"

#include "../../../client/crash/crash_reporter.h"
#include "../../../client/feedback/feedback_area.h"
#include "../../../client/feedback/mock_feedback_submitter.h"
#include "../../../client/settings/cache_settings.h"
#include "../../logger.h"

#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QCloseEvent>
#include <QComboBox>
#include <QCoreApplication>
#include <QEvent>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSizePolicy>
#include <QStackedLayout>
#include <QSysInfo>
#include <QTextCursor>
#include <QVBoxLayout>
#include <QVariant>
#include <algorithm>
#include <libcockatrice/utility/qt_utils.h>

namespace
{
constexpr int DetailsMaxLength = 4000;
constexpr int AreaFreeTextMaxLength = 60;
constexpr int LogExcerptLines = 40;

QString translatedTypeLabel(FeedbackType type)
{
    switch (type) {
        case FeedbackType::Confusion:
            return QCoreApplication::translate("DlgFeedbackReport", "Something is confusing");
        case FeedbackType::Idea:
            return QCoreApplication::translate("DlgFeedbackReport", "I have an idea");
        case FeedbackType::Bug:
        default:
            return QCoreApplication::translate("DlgFeedbackReport", "Something is broken");
    }
}
} // namespace

DlgFeedbackReport::DlgFeedbackReport(FeedbackSubmitter *_submitter, QWidget *parent, const QString &userName)
    : QDialog(parent), submitter(_submitter), settings(SettingsCache::instance().feedback()), identity(settings),
      confirmedUserName(userName)
{
    setObjectName(QStringLiteral("feedbackDialog"));
    buildUi();
    retranslateUi();

    connect(submitter, &FeedbackSubmitter::finished, this, &DlgFeedbackReport::handleResult);

    // Generating the id here means the label already shows what a report would
    // carry; an empty label would look like a missing field.
    identity.id();
    refreshIdentity();
    updateSendButton();
}

void DlgFeedbackReport::buildUi()
{
    formPage = new QWidget(this);
    formPage->setObjectName(QStringLiteral("feedbackFormPage"));

    typeCombo = new QComboBox(formPage);
    typeCombo->setObjectName(QStringLiteral("feedbackTypeCombo"));
    typeCombo->addItem(QString(), QVariant::fromValue(FeedbackType::Bug));
    typeCombo->addItem(QString(), QVariant::fromValue(FeedbackType::Confusion));
    typeCombo->addItem(QString(), QVariant::fromValue(FeedbackType::Idea));

    areaCombo = new QComboBox(formPage);
    areaCombo->setObjectName(QStringLiteral("feedbackAreaCombo"));
    // Index 0 is the empty prompt, so Send cannot be enabled without a choice.
    areaCombo->addItem(QString(), QString());

    areaOtherEdit = new QLineEdit(formPage);
    areaOtherEdit->setObjectName(QStringLiteral("feedbackAreaOtherEdit"));
    areaOtherEdit->setMaxLength(AreaFreeTextMaxLength);
    areaOtherLabel = new QLabel(formPage);

    detailsEdit = new QPlainTextEdit(formPage);
    detailsEdit->setObjectName(QStringLiteral("feedbackDetailsEdit"));
    detailsEdit->setTabChangesFocus(true);
    detailsEdit->setMaximumHeight(130);

    includeLogCheck = new QCheckBox(formPage);
    includeLogCheck->setObjectName(QStringLiteral("feedbackIncludeLogCheck"));
    // Off by default: the note on its own is enough, and the log excerpt is the
    // part a user is least likely to have read before sending.
    includeLogCheck->setChecked(false);

    previewArea = new QPlainTextEdit(formPage);
    previewArea->setObjectName(QStringLiteral("feedbackPreviewArea"));
    previewArea->setReadOnly(true);
    previewArea->setTabChangesFocus(true);
    previewArea->setMinimumHeight(140);

    privacyLabel = new QLabel(formPage);
    privacyLabel->setObjectName(QStringLiteral("feedbackPrivacyLabel"));
    privacyLabel->setWordWrap(true);

    includeUserNameCheck = new QCheckBox(formPage);
    includeUserNameCheck->setObjectName(QStringLiteral("feedbackIncludeUserNameCheck"));

    installIdLabel = new QLabel(formPage);
    installIdLabel->setObjectName(QStringLiteral("feedbackInstallIdLabel"));
    // Keep the label's height when the username option hides it, so the privacy
    // line above stays put as the choice toggles.
    QSizePolicy installIdPolicy = installIdLabel->sizePolicy();
    installIdPolicy.setRetainSizeWhenHidden(true);
    installIdLabel->setSizePolicy(installIdPolicy);

    sendButton = new QPushButton(formPage);
    sendButton->setObjectName(QStringLiteral("feedbackSendButton"));
    sendButton->setDefault(true);
    cancelButton = new QPushButton(formPage);
    cancelButton->setObjectName(QStringLiteral("feedbackCancelButton"));
    cancelButton->setAutoDefault(false);

    // Reset lives in the footer, away from the report fields: it is rare, and a
    // prominent button beside the id only invites clicking it for fun.
    resetIdButton = new QPushButton(formPage);
    resetIdButton->setObjectName(QStringLiteral("feedbackResetIdButton"));
    resetIdButton->setAutoDefault(false);
    resetStatusLabel = new QLabel(formPage);
    resetStatusLabel->setObjectName(QStringLiteral("feedbackResetStatusLabel"));

    auto *buttonLayout = new QHBoxLayout;
    buttonLayout->addWidget(resetIdButton);
    buttonLayout->addWidget(resetStatusLabel);
    buttonLayout->addStretch();
    buttonLayout->addWidget(cancelButton);
    buttonLayout->addWidget(sendButton);

    typeLabel = new QLabel(formPage);
    areaLabel = new QLabel(formPage);
    detailsLabel = new QLabel(formPage);
    previewLabel = new QLabel(formPage);

    areaOtherLabel->setVisible(false);
    areaOtherEdit->setVisible(false);

    auto *formGrid = QtUtils::makeLayout<QGridLayout>();
    formGrid->setHorizontalSpacing(12);
    formGrid->setVerticalSpacing(8);
    formGrid->setColumnStretch(1, 1);
    formGrid->addWidget(typeLabel, 0, 0);
    formGrid->addWidget(typeCombo, 0, 1);
    formGrid->addWidget(areaLabel, 1, 0);
    formGrid->addWidget(areaCombo, 1, 1);
    formGrid->addWidget(areaOtherLabel, 2, 0);
    formGrid->addWidget(areaOtherEdit, 2, 1);
    formGrid->addWidget(detailsLabel, 3, 0, Qt::AlignTop);
    formGrid->addWidget(detailsEdit, 3, 1);
    formGrid->addWidget(includeLogCheck, 4, 1);
    formGrid->addWidget(previewLabel, 5, 0, Qt::AlignTop);
    formGrid->addWidget(previewArea, 5, 1);
    formGrid->setRowStretch(5, 1);

    auto *formLayoutOuter = QtUtils::makeLayout<QVBoxLayout>(formPage, 10, 12);
    formLayoutOuter->addLayout(formGrid, 1);
    formLayoutOuter->addWidget(privacyLabel);
    formLayoutOuter->addWidget(includeUserNameCheck);
    formLayoutOuter->addWidget(installIdLabel);
    formLayoutOuter->addLayout(buttonLayout);

    resultPage = new QWidget(this);
    resultPage->setObjectName(QStringLiteral("feedbackResultPage"));
    resultLabel = new QLabel(resultPage);
    resultLabel->setObjectName(QStringLiteral("feedbackResultLabel"));
    resultLabel->setWordWrap(true);
    eventIdEdit = new QLineEdit(resultPage);
    eventIdEdit->setObjectName(QStringLiteral("feedbackEventIdEdit"));
    eventIdEdit->setReadOnly(true);
    copyIdButton = new QPushButton(resultPage);
    copyIdButton->setObjectName(QStringLiteral("feedbackCopyIdButton"));
    copyIdButton->setAutoDefault(false);
    eventIdHintLabel = new QLabel(resultPage);
    eventIdHintLabel->setObjectName(QStringLiteral("feedbackEventIdHintLabel"));
    eventIdHintLabel->setWordWrap(true);
    closeButton = new QPushButton(resultPage);
    closeButton->setObjectName(QStringLiteral("feedbackCloseButton"));
    closeButton->setDefault(true);

    auto *eventIdLayout = new QHBoxLayout;
    eventIdLayout->addWidget(eventIdEdit);
    eventIdLayout->addWidget(copyIdButton);

    auto *resultLayout = new QVBoxLayout(resultPage);
    resultLayout->addWidget(resultLabel);
    resultLayout->addLayout(eventIdLayout);
    resultLayout->addWidget(eventIdHintLabel);
    resultLayout->addStretch();
    resultLayout->addWidget(closeButton, 0, Qt::AlignRight);

    stack = new QStackedLayout(this);
    stack->addWidget(formPage);
    stack->addWidget(resultPage);
    setLayout(stack);

    connect(sendButton, &QPushButton::clicked, this, &DlgFeedbackReport::actSend);
    connect(cancelButton, &QPushButton::clicked, this, &DlgFeedbackReport::reject);
    connect(resetIdButton, &QPushButton::clicked, this, &DlgFeedbackReport::actResetId);
    connect(includeUserNameCheck, &QCheckBox::toggled, this, &DlgFeedbackReport::actIdentityChanged);
    connect(copyIdButton, &QPushButton::clicked, this, &DlgFeedbackReport::actCopyEventId);
    connect(closeButton, &QPushButton::clicked, this, &DlgFeedbackReport::accept);

    connect(typeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &DlgFeedbackReport::refreshForm);
    connect(areaCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &DlgFeedbackReport::actAreaChanged);
    connect(areaOtherEdit, &QLineEdit::textChanged, this, &DlgFeedbackReport::refreshForm);
    connect(detailsEdit, &QPlainTextEdit::textChanged, this, &DlgFeedbackReport::actDetailsChanged);
    connect(includeLogCheck, &QCheckBox::toggled, this, &DlgFeedbackReport::refreshForm);

    resize(680, 740);
    refreshAreas();
    updatePreview();
}

void DlgFeedbackReport::refreshAreas()
{
    const QString current = selectedAreaId();
    const QSignalBlocker blocker(areaCombo);
    areaCombo->clear();
    areaCombo->addItem(QString(), QString());
    for (const FeedbackArea &area : FeedbackArea::catalog()) {
        areaCombo->addItem(area.label, area.id);
    }
    const int restored = areaCombo->findData(current);
    if (restored >= 0) {
        areaCombo->setCurrentIndex(restored);
    }
}

void DlgFeedbackReport::retranslateUi()
{
    setWindowTitle(tr("Send feedback"));

    typeCombo->setItemText(0, translatedTypeLabel(FeedbackType::Bug));
    typeCombo->setItemText(1, translatedTypeLabel(FeedbackType::Confusion));
    typeCombo->setItemText(2, translatedTypeLabel(FeedbackType::Idea));
    areaCombo->setItemText(0, tr("Choose an area…"));
    // Relabel the catalog entries without disturbing their ids.
    for (int i = 1; i < areaCombo->count(); ++i) {
        const QString id = areaCombo->itemData(i).toString();
        for (const FeedbackArea &area : FeedbackArea::catalog()) {
            if (area.id == id) {
                areaCombo->setItemText(i, area.label);
                break;
            }
        }
    }
    areaOtherLabel->setText(tr("Which area?"));
    areaOtherEdit->setPlaceholderText(tr("Name it in a few words"));
    detailsEdit->setPlaceholderText(tr("What happened? What did you expect?"));

    detailsLabel->setText(tr("Details"));
    typeLabel->setText(tr("Type"));
    areaLabel->setText(tr("Area"));

    includeLogCheck->setText(tr("Include recent log lines"));
    privacyLabel->setText(
        tr("Anonymous: no account or email is sent. A random ID for this install lets us spot repeated reports."));
    previewLabel->setText(tr("Preview"));
    resetIdButton->setText(tr("Reset install ID"));
    sendButton->setText(tr("Send"));
    cancelButton->setText(tr("Cancel"));
    refreshIdentity();

    resultLabel->setText(tr("Thanks — report sent."));
    eventIdHintLabel->setText(tr("Quote this ID if you also post on GitHub or Discord."));
    copyIdButton->setText(tr("Copy ID"));
    closeButton->setText(tr("Close"));
}

void DlgFeedbackReport::refreshIdentity()
{
    installIdLabel->setText(tr("Install ID: %1").arg(identity.display()));
    const bool loggedIn = !confirmedUserName.isEmpty();
    includeUserNameCheck->setVisible(loggedIn);
    includeUserNameCheck->setText(tr("Send my username (%1) instead of the random ID").arg(confirmedUserName));
    installIdLabel->setVisible(!loggedIn || !includeUserNameCheck->isChecked());
}

QString DlgFeedbackReport::selectedAreaId() const
{
    return areaCombo->currentData().toString();
}

FeedbackType DlgFeedbackReport::selectedType() const
{
    return typeCombo->currentData().value<FeedbackType>();
}

bool DlgFeedbackReport::formIsValid() const
{
    if (sending) {
        return false;
    }
    if (detailsEdit->toPlainText().trimmed().isEmpty()) {
        return false;
    }
    const QString areaId = selectedAreaId();
    if (areaId.isEmpty()) {
        return false;
    }
    if (areaId == QLatin1String("other") && areaOtherEdit->text().trimmed().isEmpty()) {
        return false;
    }
    return true;
}

void DlgFeedbackReport::updateSendButton()
{
    sendButton->setEnabled(formIsValid());
}

void DlgFeedbackReport::refreshForm()
{
    updatePreview();
    updateSendButton();
}

void DlgFeedbackReport::actAreaChanged()
{
    const bool other = selectedAreaId() == QLatin1String("other");
    areaOtherLabel->setVisible(other);
    areaOtherEdit->setVisible(other);
    if (!other) {
        areaOtherEdit->clear();
    }
    refreshForm();
}

void DlgFeedbackReport::actIdentityChanged()
{
    refreshIdentity();
    refreshForm();
}

void DlgFeedbackReport::actDetailsChanged()
{
    // QPlainTextEdit has no maxLength: trim pasted text to the documented cap.
    if (detailsEdit->toPlainText().size() > DetailsMaxLength) {
        QTextCursor cursor = detailsEdit->textCursor();
        const int position = cursor.position();
        detailsEdit->setPlainText(detailsEdit->toPlainText().left(DetailsMaxLength));
        cursor.setPosition(std::min(position, DetailsMaxLength));
        detailsEdit->setTextCursor(cursor);
    }
    refreshForm();
}

FeedbackReport DlgFeedbackReport::makeReport()
{
    FeedbackReport report;
    report.type = selectedType();
    report.areaId = selectedAreaId();
    for (const FeedbackArea &area : FeedbackArea::catalog()) {
        if (area.id == report.areaId) {
            report.areaLabel = area.label;
            break;
        }
    }
    if (report.areaId == QLatin1String("other")) {
        report.areaFreeText = areaOtherEdit->text().trimmed();
    }
    report.details = detailsEdit->toPlainText().trimmed();
    report.includeLog = includeLogCheck->isChecked();
    report.logExcerpt = report.includeLog ? buildLogExcerpt() : QString();
    if (!confirmedUserName.isEmpty() && includeUserNameCheck->isChecked()) {
        report.userName = confirmedUserName;
    } else {
        report.installId = identity.id();
    }
    Logger &logger = Logger::getInstance();
    // Logger returns display strings ("Client Version: 3.2.0"); the tags want the value only.
    report.clientVersion = logger.getClientVersion();
    report.clientVersion.remove(QStringLiteral("Client Version: "));
    report.locale = QLocale().name();
    report.os = QSysInfo::prettyProductName();
    report.arch = QSysInfo::buildCpuArchitecture();
    return report;
}

void DlgFeedbackReport::updatePreview()
{
    previewArea->setPlainText(makeReport().toPreviewText());
}

void DlgFeedbackReport::actResetId()
{
    const QMessageBox::StandardButton choice =
        QMessageBox::question(this, tr("Reset install ID"),
                              tr("Generate a new random ID for this install?\n\nReports already sent under the old ID "
                                 "can no longer be linked to this install."),
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (choice != QMessageBox::Yes) {
        return;
    }
    identity.reset();
    refreshIdentity();
    updatePreview();
    resetStatusLabel->setText(tr("Install ID reset."));
}

void DlgFeedbackReport::actSend()
{
    if (!formIsValid()) {
        return;
    }
    pendingReport = makeReport();
    sending = true;
    sendButton->setEnabled(false);
    cancelButton->setEnabled(false);
    submitter->submit(pendingReport);
}

void DlgFeedbackReport::handleResult(const FeedbackResult &result)
{
    // A result that arrives when this dialog is not waiting is stale.
    if (!sending) {
        return;
    }
    sending = false;
    cancelButton->setEnabled(true);
    if (result.status == FeedbackResult::Status::Failed) {
        QMessageBox failureBox(QMessageBox::Warning, tr("Send feedback"),
                               tr("Sending the feedback failed. Save the report locally instead?"),
                               QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, this);
        failureBox.setDefaultButton(QMessageBox::Save);
        failureBox.setEscapeButton(QMessageBox::Cancel);
        const QMessageBox::StandardButton choice = static_cast<QMessageBox::StandardButton>(failureBox.exec());
        if (choice == QMessageBox::Save) {
            const QString savedPath = MockFeedbackSubmitter::writeReport(pendingReport);
            if (savedPath.isEmpty()) {
                QMessageBox::warning(this, tr("Send feedback"), tr("Could not save the feedback locally."));
                updateSendButton();
                return;
            }
            FeedbackResult saved;
            saved.status = FeedbackResult::Status::SavedLocally;
            saved.path = savedPath;
            showResultPage(saved, true);
            return;
        }
        if (choice == QMessageBox::Discard) {
            reject();
            return;
        }
        updateSendButton();
        return;
    }
    showResultPage(result);
}

void DlgFeedbackReport::showResultPage(const FeedbackResult &result, bool savedAfterFailure)
{
    if (result.status == FeedbackResult::Status::SavedLocally) {
        resultLabel->setText(
            savedAfterFailure
                ? tr("The report could not be sent, so it was saved locally to:\n%1").arg(result.path)
                : tr("No feedback project is configured, so the report was saved locally to:\n%1").arg(result.path));
        eventIdEdit->setVisible(false);
        eventIdHintLabel->setVisible(false);
        copyIdButton->setVisible(false);
    } else {
        resultLabel->setText(tr("Thanks — report sent."));
        eventIdEdit->setVisible(true);
        eventIdEdit->setText(result.eventId);
        eventIdEdit->setCursorPosition(0);
        eventIdHintLabel->setVisible(true);
        copyIdButton->setVisible(true);
    }
    stack->setCurrentWidget(resultPage);
}

void DlgFeedbackReport::actCopyEventId()
{
    QApplication::clipboard()->setText(eventIdEdit->text());
    copyIdButton->setText(tr("Copied"));
}

void DlgFeedbackReport::reject()
{
    if (sending) {
        return;
    }
    QDialog::reject();
}

void DlgFeedbackReport::closeEvent(QCloseEvent *event)
{
    if (sending) {
        event->ignore();
        return;
    }
    QDialog::closeEvent(event);
}

void DlgFeedbackReport::changeEvent(QEvent *event)
{
    if (event->type() == QEvent::LanguageChange) {
        retranslateUi();
        updatePreview();
    }
    QDialog::changeEvent(event);
}

QString DlgFeedbackReport::buildLogExcerpt()
{
    // Feedback is normally about this session, unlike the crash dialog, where
    // the previous run is the crashed process. Keep both: the current buffer
    // first, then the previous session's tail under a plain separator. Each
    // section is capped on its own so neither starves the other.
    const auto redactedTail = [](const QList<QString> &lines) {
        QStringList tail;
        const int start = lines.size() > LogExcerptLines ? lines.size() - LogExcerptLines : 0;
        tail.reserve(LogExcerptLines);
        for (int i = start; i < lines.size(); ++i) {
            tail.append(FeedbackReport::redactLocalPaths(
                CrashReporter::redactCockatriceUrls(CrashReporter::sanitizeLogLine(lines.at(i)))));
        }
        return tail;
    };

    Logger &logger = Logger::getInstance();
    QStringList excerpt = redactedTail(logger.getLogBuffer());
    const QStringList previous = redactedTail(logger.getPreviousSessionTail());
    if (!previous.isEmpty()) {
        // The separator is ours, not log text: it skips the redactors.
        excerpt.append(QStringLiteral("--- previous session ---"));
        excerpt.append(previous);
    }
    return excerpt.join(QStringLiteral("\n"));
}
