/** @file intent_url_parser_state_test.cpp
 *  @brief The link-chain parser's lifecycle is an explicit machine, not a bool.
 *  @ingroup Tests
 */

#include "interface/intents/url_parser.h"

#include <gtest/gtest.h>

namespace
{
using State = IntentUrlParser::State;

TEST(IntentUrlParserStateTest, RunningAndIdleAlternate)
{
    EXPECT_TRUE(IntentUrlParser::canTransition(State::Idle, State::Running));
    EXPECT_TRUE(IntentUrlParser::canTransition(State::Running, State::Idle));
    EXPECT_FALSE(IntentUrlParser::canTransition(State::Idle, State::Idle));
    EXPECT_FALSE(IntentUrlParser::canTransition(State::Running, State::Running))
        << "a running chain cannot start a second one; the next chain waits in the queue";
}
} // namespace
