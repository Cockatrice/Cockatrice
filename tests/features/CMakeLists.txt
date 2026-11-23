# The catalog, the planner and the settings actions are deliberately free of the app,
# so these targets compile their implementation files directly instead of linking it.
cockatrice_add_test(
  NAME
  feature_intro_planner_test
  SOURCES
  ${CMAKE_SOURCE_DIR}/cockatrice/src/client/features/feature_intro.cpp
  ${CMAKE_SOURCE_DIR}/cockatrice/src/client/features/feature_intro_planner.cpp
  feature_intro_planner_test.cpp
  LIBS
  libcockatrice_settings
  INCLUDE_DIRS
  ${CMAKE_SOURCE_DIR}/cockatrice/src/client/features
)

cockatrice_add_test(
  NAME
  feature_intro_catalog_test
  SOURCES
  ${CMAKE_SOURCE_DIR}/cockatrice/src/client/features/feature_intro.cpp
  feature_intro_catalog_test.cpp
  INCLUDE_DIRS
  ${CMAKE_SOURCE_DIR}/cockatrice/src/client/features
)

cockatrice_add_test(
  NAME
  feature_intro_actions_test
  SOURCES
  ${CMAKE_SOURCE_DIR}/cockatrice/src/client/features/feature_intro_actions.cpp
  feature_intro_actions_test.cpp
  LIBS
  libcockatrice_settings
  INCLUDE_DIRS
  ${CMAKE_SOURCE_DIR}/cockatrice/src/client/features
)
