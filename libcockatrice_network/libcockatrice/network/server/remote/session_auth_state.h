#ifndef COCKATRICE_SESSION_AUTH_STATE_H
#define COCKATRICE_SESSION_AUTH_STATE_H

/**
 * @brief Where a server session stands in the login lifecycle.
 *
 * `AuthenticationResult` answers "how did the login attempt end" and mixes
 * success with refusal reasons. A session only ever keeps the success half of
 * that answer, and the different questions the old `authState` member was asked
 * are now separate:
 *
 * - "does this session have a user identity at all?" is true for everything but
 *   `NotLoggedIn`, because guests play the game too.
 * - "did these credentials name a registered account?" is true for `LoggedIn`
 *   and `PasswordChangePending` only; guests have no account to store decks or
 *   replay data under.
 * - "must this session change its password before anything else?" is true for
 *   `PasswordChangePending` only; the command dispatcher narrows it to ping and
 *   the change itself.
 *
 * A session logs in once: `NotLoggedIn` is the only source state, and no state
 * returns there. After a forced password change the session stays in
 * `PasswordChangePending` for the rest of its life; the client reconnects.
 */
enum class SessionAuthState
{
    NotLoggedIn,
    LoggedInGuest,
    LoggedIn,
    PasswordChangePending,
};

namespace SessionAuth
{
/**
 * @brief Whether a session may move from one login state to another.
 *
 * Exposed so the transition table can be tested without constructing a session.
 */
[[nodiscard]] constexpr bool canTransition(SessionAuthState from, SessionAuthState to)
{
    return from == SessionAuthState::NotLoggedIn && to != SessionAuthState::NotLoggedIn;
}
} // namespace SessionAuth

#endif // COCKATRICE_SESSION_AUTH_STATE_H
