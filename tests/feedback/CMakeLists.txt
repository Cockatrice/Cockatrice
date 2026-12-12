# The feedback model and transport seams are deliberately free of the app (no
# SettingsCache, no MainWindow), so these targets compile their implementation
# files instead of linking the client. feedback_identity_test needs the real
# settings manager, which is why it links libcockatrice_settings.
cockatrice_add_test(
  NAME
  feedback_area_test
  SOURCES
  ${CMAKE_SOURCE_DIR}/cockatrice/src/client/feedback/feedback_area.cpp
  ${CMAKE_SOURCE_DIR}/cockatrice/src/client/features/feature_intro.cpp
  feedback_area_test.cpp
  INCLUDE_DIRS
  ${CMAKE_SOURCE_DIR}/cockatrice/src
)

cockatrice_add_test(
  NAME
  feedback_limit_test
  SOURCES
  ${CMAKE_SOURCE_DIR}/cockatrice/src/client/feedback/feedback_limit.cpp
  feedback_limit_test.cpp
  INCLUDE_DIRS
  ${CMAKE_SOURCE_DIR}/cockatrice/src
)

cockatrice_add_test(
  NAME
  feedback_report_test
  SOURCES
  ${CMAKE_SOURCE_DIR}/cockatrice/src/client/feedback/feedback_report.cpp
  feedback_report_test.cpp
  INCLUDE_DIRS
  ${CMAKE_SOURCE_DIR}/cockatrice/src
)

cockatrice_add_test(
  NAME
  feedback_identity_test
  SOURCES
  ${CMAKE_SOURCE_DIR}/cockatrice/src/client/feedback/feedback_identity.cpp
  feedback_identity_test.cpp
  LIBS
  libcockatrice_settings
  INCLUDE_DIRS
  ${CMAKE_SOURCE_DIR}/cockatrice/src
)

cockatrice_add_test(
  NAME
  sentry_dsn_test
  SOURCES
  ${CMAKE_SOURCE_DIR}/cockatrice/src/client/crash/sentry_dsn.cpp
  sentry_dsn_test.cpp
  INCLUDE_DIRS
  ${CMAKE_SOURCE_DIR}/cockatrice/src
)

cockatrice_add_test(
  NAME
  sentry_feedback_submitter_test
  SOURCES
  ${CMAKE_SOURCE_DIR}/cockatrice/src/client/feedback/sentry_feedback_submitter.cpp
  ${CMAKE_SOURCE_DIR}/cockatrice/src/client/feedback/feedback_submitter.cpp
  ${CMAKE_SOURCE_DIR}/cockatrice/src/client/crash/sentry_dsn.cpp
  ${CMAKE_SOURCE_DIR}/cockatrice/src/client/feedback/feedback_report.cpp
  sentry_feedback_submitter_test.cpp
  INCLUDE_DIRS
  ${CMAKE_SOURCE_DIR}/cockatrice/src
)
