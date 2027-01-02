# The Commander Spellbook response models, details builder and explainer are pure
# QtCore code, so the test compiles the feature sources directly instead of
# linking the client executable.
set(COMMANDER_SPELLBOOK_DIR ${CMAKE_SOURCE_DIR}/cockatrice/src/interface/widgets/tabs/api/commander_spellbook)

cockatrice_add_test(
  NAME
  commander_spellbook_test
  SOURCES
  ${COMMANDER_SPELLBOOK_DIR}/api_response/commander_spellbook_card_result.cpp
  ${COMMANDER_SPELLBOOK_DIR}/api_response/commander_spellbook_classified_card.cpp
  ${COMMANDER_SPELLBOOK_DIR}/api_response/commander_spellbook_classified_combo.cpp
  ${COMMANDER_SPELLBOOK_DIR}/api_response/commander_spellbook_estimate_bracket_result.cpp
  ${COMMANDER_SPELLBOOK_DIR}/api_response/commander_spellbook_variant_result.cpp
  ${COMMANDER_SPELLBOOK_DIR}/commander_spellbook_bracket_details.cpp
  ${COMMANDER_SPELLBOOK_DIR}/commander_spellbook_bracket_explainer.cpp
  commander_spellbook_bracket_details_test.cpp
  commander_spellbook_bracket_explainer_test.cpp
  commander_spellbook_response_test.cpp
  INCLUDE_DIRS
  ${COMMANDER_SPELLBOOK_DIR}
)
