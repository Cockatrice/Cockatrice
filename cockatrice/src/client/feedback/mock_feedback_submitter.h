/**
 * @file mock_feedback_submitter.h
 * @ingroup Core
 */

#ifndef MOCK_FEEDBACK_SUBMITTER_H
#define MOCK_FEEDBACK_SUBMITTER_H

#include "feedback_submitter.h"

#include <QJsonObject>
#include <QString>

/**
 * @brief Writes the report as JSON to a directory instead of sending it.
 *
 * Used when neither a feedback nor a crash DSN is configured, so the whole
 * dialog can be exercised offline. Nothing ever leaves the machine.
 */
class MockFeedbackSubmitter : public FeedbackSubmitter
{
    Q_OBJECT
public:
    //! \brief Writes reports under \a outputDir instead of posting them.
    //! \param outputDir empty means the system temp dir.
    explicit MockFeedbackSubmitter(const QString &outputDir = QString(), QObject *parent = nullptr);

    void submit(const FeedbackReport &report) override;

    /**
     * @brief Write @a report to `<outputDir>/feedback-report-<stamp>.json`.
     * @return the absolute path, or an empty string when the file could not be written.
     */
    static QString writeReport(const FeedbackReport &report, const QString &outputDir = QString());

    //! \brief The JSON body written by writeReport(), also used by the
    //! Save-locally fallback.
    static QJsonObject reportJson(const FeedbackReport &report);

private:
    QString outputDir;
};

#endif // MOCK_FEEDBACK_SUBMITTER_H
