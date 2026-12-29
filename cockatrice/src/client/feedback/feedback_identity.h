/**
 * @file feedback_identity.h
 * @ingroup Core
 */

#ifndef FEEDBACK_IDENTITY_H
#define FEEDBACK_IDENTITY_H

#include <QString>

class FeedbackSettings;

/**
 * @brief The random per-install identifier sent as `feedback.install_id`.
 *
 * Generated once on first use and persisted in `feedback.ini`. It lets us see
 * that two reports came from the same install without knowing who that is; the
 * user can regenerate it from the dialog at any time.
 */
class FeedbackIdentity
{
public:
    explicit FeedbackIdentity(FeedbackSettings &settings);

    //! \brief The install id, generating and persisting one on first use.
    QString id();

    //! \brief Regenerates the id. The rate-limit history is deliberately kept,
    //! so a reset is not a way around the limits.
    void reset();

    //! \brief First eight characters of the id for the dialog label; empty
    //! before one exists.
    [[nodiscard]] QString display() const;

private:
    FeedbackSettings &settings;
};

#endif // FEEDBACK_IDENTITY_H
