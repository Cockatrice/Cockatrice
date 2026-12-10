#ifndef COCKATRICE_INTENT_URL_PARSER_STATE_H
#define COCKATRICE_INTENT_URL_PARSER_STATE_H

/**
 * @brief Whether the head of the share-link queue is executing.
 *
 * Every chain end passes through `Idle` before `startNextChain()` picks the
 * next one, so `Idle` means "nothing executing now" and, once the parser
 * settles, "queue empty" as well. `Running` always has a head chain.
 */
enum class IntentUrlParserState
{
    Idle,
    Running,
};

namespace UrlParser
{
/**
 * @brief Whether the parser may move from one state to another.
 *
 * Kept beside the enum so the transition table can be tested without a window.
 */
[[nodiscard]] constexpr bool canTransition(IntentUrlParserState from, IntentUrlParserState to)
{
    switch (from) {
        case IntentUrlParserState::Idle:
            return to == IntentUrlParserState::Running;
        case IntentUrlParserState::Running:
            return to == IntentUrlParserState::Idle;
    }
    return false;
}
} // namespace UrlParser

#endif // COCKATRICE_INTENT_URL_PARSER_STATE_H
