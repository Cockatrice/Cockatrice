# The catalog is plain data over game types, so this target compiles its implementation
# instead of linking the client executable.
cockatrice_add_test(
  NAME
  card_action_catalog_test
  SOURCES
  ${CMAKE_SOURCE_DIR}/cockatrice/src/game_graphics/player/action/card_action_catalog.cpp
  ${CMAKE_SOURCE_DIR}/cockatrice/src/game_graphics/player/action/card_action_context.cpp
  ${CMAKE_SOURCE_DIR}/cockatrice/src/game_graphics/player/action/card_action_ref.cpp
  card_action_catalog_test.cpp
  ${SETTINGS_SOURCES}
  LIBS
  libcockatrice_card
  libcockatrice_utility
  ${SETTINGS_LIBS}
  INCLUDE_DIRS
  ${CMAKE_SOURCE_DIR}/cockatrice/src/game_graphics/player/action
  ${SETTINGS_INCLUDE_DIRS}
)
