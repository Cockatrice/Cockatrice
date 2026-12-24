# The catalog is plain data over game types, so this target compiles its implementation
# instead of linking the client executable.
cockatrice_add_test(
  NAME
  card_action_catalog_test
  SOURCES
  ${CMAKE_SOURCE_DIR}/cockatrice/src/game_graphics/player/menu/card_action_catalog.cpp
  card_action_catalog_test.cpp
  ${VERSION_STRING_CPP}
  LIBS
  libcockatrice_card
  libcockatrice_utility
  INCLUDE_DIRS
  ${CMAKE_SOURCE_DIR}/cockatrice/src/game_graphics/player/menu
)
