/**
 * @file feedback_report.h
 * @ingroup Core
 */

#ifndef FEEDBACK_REPORT_H
#define FEEDBACK_REPORT_H

#include <QDateTime>
#include <QJsonObject>
#include <QString>

/**
 * @brief What the user wants to tell us, as a structured field.
 */
enum class FeedbackType
{
    Bug,
    Confusion,
    Idea,
};

/**
 * @brief One feedback report, ready to be turned into a Sentry event.
 *
 * The payload is anonymous by default: no account, no email, no Sentry user
 * context. The install id is a random per-install token the user can reset in
 * the dialog. A logged-in user may instead choose to send their confirmed
 * username; it replaces the install id.
 */
struct FeedbackReport
{
    FeedbackType type = FeedbackType::Bug;
    //! \brief Stable area key from FeedbackArea::catalog() ("game", "other", ...).
    QString areaId;
    //! \brief Resolved at send time, so a catalog relabel does not need a settings change.
    QString areaLabel;
    //! \brief Only for the "other" area.
    QString areaFreeText;
    QString details;
    bool includeLog = false;
    //! \brief Redacted excerpt; empty when includeLog is false.
    QString logExcerpt;
    //! \brief Random per-install token, sent when userName is empty.
    QString installId;
    //! \brief Confirmed account name; when set it replaces installId in the payload.
    QString userName;
    QString clientVersion;
    QString locale;
    QString os;
    QString arch;

    //! \brief Stable Sentry tag value for \a type ("bug", "confusion", "idea").
    static QString typeTag(FeedbackType type);
    //! \brief Untranslated English label used in the event message, so grouping is stable.
    static QString typeName(FeedbackType type);

    /**
     * @brief The event object of the Sentry envelope.
     *
     * Pure: no network, no globals, so it is unit-testable. The free-text
     * details travel in `extra.details` only, never in `message`.
     *
     * @param eventId 32 lowercase hex characters; also stored as `event_id`.
     * @param transport `separate` when a dedicated feedback DSN is configured,
     *                  `shared` when the crash DSN carries the report.
     * @param release Sentry release string (the client version), may be empty.
     * @param timestamp Event timestamp.
     */
    [[nodiscard]] QJsonObject toSentryEventJson(const QString &eventId,
                                                const QString &transport,
                                                const QString &release,
                                                const QDateTime &timestamp) const;

    /**
     * @brief Everything the preview page shows, in the same wording the user
     * would recognise from the form. The full install id or username is shown;
     * only the form label truncates it.
     */
    [[nodiscard]] QString toPreviewText() const;

    /**
     * @brief Rewrite absolute home paths to `$HOME` / `%USERPROFILE%`.
     *
     * `/home/<user>/...`, `/Users/<user>/...` and `C:\Users\<user>\...` carry
     * the account name; the rest of the path stays readable. Applied to the log
     * excerpt only: the details are the user's own words.
     */
    static QString redactLocalPaths(const QString &text);
};

#endif // FEEDBACK_REPORT_H
