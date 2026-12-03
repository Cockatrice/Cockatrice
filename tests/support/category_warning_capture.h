/**
 * @file category_warning_capture.h
 * @brief Captures the warnings one Qt logging category emits inside a test.
 * @ingroup Tests
 */

#ifndef CATEGORY_WARNING_CAPTURE_H
#define CATEGORY_WARNING_CAPTURE_H

#include <QDebug>
#include <QMessageLogContext>
#include <QString>
#include <QStringList>
#include <cstdio>
#include <cstring>

/**
 * @brief Collects the warnings one logging category emits while this object is alive.
 *
 * The handler is process-global and Qt does not nest handlers, so only one capture can be
 * installed at a time; GTest running one case at a time is what makes that safe.
 */
class CategoryWarningCapture
{
public:
    explicit CategoryWarningCapture(const char *_category) : category(_category)
    {
        previousHandler = qInstallMessageHandler(captureMessage);
        s_active = this;
    }

    ~CategoryWarningCapture()
    {
        qInstallMessageHandler(previousHandler);
        s_active = nullptr;
    }

    CategoryWarningCapture(const CategoryWarningCapture &) = delete;
    CategoryWarningCapture &operator=(const CategoryWarningCapture &) = delete;

    const QStringList &warnings() const
    {
        return capturedWarnings;
    }

private:
    static void captureMessage(QtMsgType type, const QMessageLogContext &context, const QString &message)
    {
        if (s_active != nullptr && type == QtWarningMsg && context.category != nullptr &&
            std::strcmp(s_active->category, context.category) == 0) {
            s_active->capturedWarnings.append(message);
        }

        // Forward everything else, so a failure elsewhere in the test is still visible.
        if (previousHandler != nullptr) {
            previousHandler(type, context, message);
            return;
        }
        std::fprintf(stderr, "%s\n", qPrintable(qFormatLogMessage(type, context, message)));
    }

    const char *category;
    QStringList capturedWarnings;

    static inline CategoryWarningCapture *s_active = nullptr;
    static inline QtMessageHandler previousHandler = nullptr;
};

#endif
