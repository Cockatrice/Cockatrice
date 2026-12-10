#ifndef COCKATRICE_SESSION_AUTH_STATE_H
#define COCKATRICE_SESSION_AUTH_STATE_H

/**
 * @brief Where a server session stands in the login lifecycle.
 *
 * A session logs in once: `NotLoggedIn` is the only source state and no state
 * returns there. A forced password change keeps the session in
 * `PasswordChangePending` for the rest of its life; the client reconnects.
 */
enum class SessionAuthState
{
    NotLoggedIn,           ///< No identity yet, so only the pre-auth commands are served.
    LoggedInGuest,         ///< A user identity without an account row. Guests can play but own no decks or replays.
    LoggedIn,              ///< A registered account, signed in with its password.
    PasswordChangePending, ///< The credentials are right, but the password has to be replaced before anything else.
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
