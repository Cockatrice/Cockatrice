#include "feedback_submitter.h"

#include <QMetaType>

void FeedbackSubmitter::registerResultType()
{
    static const bool registered = [] {
        qRegisterMetaType<FeedbackResult>("FeedbackResult");
        return true;
    }();
    Q_UNUSED(registered);
}
