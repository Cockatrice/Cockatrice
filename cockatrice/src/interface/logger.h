/**
 * @file logger.h
 * @ingroup Core
 */
//! \todo Document this file.

#ifndef LOGGER_H
#define LOGGER_H

#include <QFile>
#include <QList>
#include <QMutex>
#include <QObject>
#include <QString>
#include <QTextStream>
#include <qlogging.h>
#include <qprocessordetection.h>
#include <qtmetamacros.h>
#include <string>

#if defined(Q_PROCESSOR_X86_32)
#define BUILD_ARCHITECTURE "32-bit"
#elif defined(Q_PROCESSOR_X86_64)
#define BUILD_ARCHITECTURE "64-bit"
#elif defined(Q_PROCESSOR_ARM)
#define BUILD_ARCHITECTURE "ARM"
#else
#define BUILD_ARCHITECTURE "unknown"
#endif

class Logger : public QObject
{
    Q_OBJECT
public:
    static Logger &getInstance()
    {
        static Logger instance;
        return instance;
    }

    void logToFile(bool enabled);
    void log(QtMsgType type, const QMessageLogContext &ctx, const QString &message);
    QString getClientVersion();
    QString getClientOperatingSystem();
    QString getSystemArchitecture();
    QString getSystemLocale();
    /**
     * @brief Returns the install mode (portable or standard) as a log-ready line.
     *
     * Probes portable.dat beside the executable rather than asking SettingsCache,
     * because the logger is constructed before settings are available.
     */
    QString getClientInstallInfo();
    QList<QString> getLogBuffer()
    {
        return logBuffer;
    }
    void setPersistentLogPath(const QString &path);
    QList<QString> getPreviousSessionTail(int maxLines = 60) const;
    static QList<QString> extractPreviousSessionTail(const QString &filePath, int maxLines = 60);

private:
    Logger();
    ~Logger() override;
    // Singleton - Don't implement copy constructor and assign operator
    Logger(Logger const &);
    void operator=(Logger const &);

    bool logToFileEnabled;
    QTextStream fileStream;
    QFile fileHandle;
    QList<QString> logBuffer;
    mutable QMutex mutex;
    QString persistentLogPath;
    bool persistentLogEnabled;
    QTextStream persistentFileStream;
    QFile persistentFileHandle;

protected:
    void openLogfileSession();
    void closeLogfileSession();
    void openPersistentLog(const QString &path);
    void prunePersistentLog(const QString &path);
    void closePersistentLogSession();

protected slots:
    void internalLog(const QString &message);

signals:
    void logEntryAdded(const QString &message);
};

#endif
