cockatrice_add_test(NAME settings_manager_test SOURCES settings_manager_test.cpp LIBS libcockatrice_settings)

cockatrice_add_test(NAME servers_settings_test SOURCES servers_settings_test.cpp LIBS libcockatrice_settings)

cockatrice_add_test(
  NAME
  settings_defaults_test
  SOURCES
  settings_defaults_test.cpp
  LIBS
  libcockatrice_settings
  DEFINITIONS
  SETTINGS_UNIT_TEST
)

cockatrice_add_test(NAME settings_migration_test SOURCES settings_migration_test.cpp LIBS libcockatrice_settings)

cockatrice_add_test(
  NAME
  shortcuts_settings_test
  SOURCES
  ${CMAKE_SOURCE_DIR}/cockatrice/src/client/settings/shortcuts_settings.cpp
  ${CMAKE_SOURCE_DIR}/cockatrice/src/game_graphics/player/menu/card_action_catalog.cpp
  ${VERSION_STRING_CPP}
  shortcuts_settings_test.cpp
  LIBS
  libcockatrice_card
  libcockatrice_utility
  INCLUDE_DIRS
  ${CMAKE_SOURCE_DIR}/cockatrice/src
)

cockatrice_add_test(
  NAME
  servatrice_settings_test
  SOURCES
  ${CMAKE_SOURCE_DIR}/servatrice/src/settingscache.cpp
  servatrice_settings_test.cpp
  INCLUDE_DIRS
  ${CMAKE_SOURCE_DIR}/servatrice/src
  LABELS
  server
)
