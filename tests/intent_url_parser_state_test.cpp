/** @file intent_url_parser_state_test.cpp
 *  @brief The link-chain parser's lifecycle is an explicit state machine.
 *  @ingroup Tests
 */

#include "interface/intents/intent_url_parser_state.h"

#include <gtest/gtest.h>

namespace
{
using State = IntentUrlParserState;

TEST(IntentUrlParserStateTest, RunningAndIdleAlternate)
{
    EXPECT_TRUE(UrlParser::canTransition(State::Idle, State::Running));
    EXPECT_TRUE(UrlParser::canTransition(State::Running, State::Idle));
    EXPECT_FALSE(UrlParser::canTransition(State::Idle, State::Idle));
    EXPECT_FALSE(UrlParser::canTransition(State::Running, State::Running))
        << "a running chain cannot start a second one; the next chain waits in the queue";
}
} // namespace
