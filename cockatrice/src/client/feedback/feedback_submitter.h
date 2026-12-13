/**
 * @file feedback_submitter.h
 * @ingroup Core
 */

#ifndef FEEDBACK_SUBMITTER_H
#define FEEDBACK_SUBMITTER_H

#include "feedback_report.h"

#include <QObject>
#include <QString>
#include <qtmetamacros.h>

/**
 * @brief Outcome of one feedback submission.
 */
struct FeedbackResult
{
    enum class Status
    {
        Sent,         //!< The envelope was accepted by the feedback project.
        SavedLocally, //!< Written to a local file instead (mock mode / save fallback).
        Failed,       //!< Nothing left the app and nothing was written.
    };

    Status status = Status::Failed;
    //! \brief Sent: the Sentry event id, so the user can quote it.
    QString eventId;
    //! \brief SavedLocally: the file's absolute path.
    QString path;
    //! \brief Failed: a short, log-safe description.
    QString error;
};

/**
 * @brief Transport seam for one feedback report.
 *
 * Implementations never touch the crash-report SDK: `sentry-native` supports one
 * DSN per process, so feedback posts its own envelope. The dialog owns neither
 * the transport nor its lifetime; it is created in main() and injected, like the
 * CrashReporter.
 */
class FeedbackSubmitter : public QObject
{
    Q_OBJECT
public:
    explicit FeedbackSubmitter(QObject *parent = nullptr) : QObject(parent)
    {
    }
    ~FeedbackSubmitter() override = default;

    //! \brief Hands \a report to the transport. Exactly one finished() follows.
    virtual void submit(const FeedbackReport &report) = 0;

    //! \brief Registers FeedbackResult for signal/slot use; idempotent.
    static void registerResultType();

signals:
    void finished(FeedbackResult result);
};

Q_DECLARE_METATYPE(FeedbackResult)

#endif // FEEDBACK_SUBMITTER_H
