cmake_minimum_required(VERSION 3.16)
project(Utility VERSION "${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}.${PROJECT_VERSION_PATCH}")

set(UTILITY_SOURCES
    libcockatrice/utility/cryptoutil.cpp
    libcockatrice/utility/expression.cpp
    libcockatrice/utility/levenshtein.cpp
    libcockatrice/utility/passwordhasher.cpp
    libcockatrice/utility/report_categories.cpp
    libcockatrice/utility/server_rate_limiter.cpp
    libcockatrice/utility/svg_recolor.cpp
    libcockatrice/utility/translation_loader.cpp
    libcockatrice/utility/user_data_backup.cpp
    libcockatrice/utility/warning_categories.cpp
)

set(UTILITY_HEADERS
    libcockatrice/utility/card_ref.h
    libcockatrice/utility/color.h
    libcockatrice/utility/cryptoutil.h
    libcockatrice/utility/debouncer.h
    libcockatrice/utility/expression.h
    libcockatrice/utility/game_role_info.h
    libcockatrice/utility/installer_close_protocol.h
    libcockatrice/utility/levenshtein.h
    libcockatrice/utility/local_server_name.h
    libcockatrice/utility/macros.h
    libcockatrice/utility/monotonic_clock.h
    libcockatrice/utility/passwordhasher.h
    libcockatrice/utility/playmat_params.h
    libcockatrice/utility/qt_utils.h
    libcockatrice/utility/raise_on_hover.h
    libcockatrice/utility/report_categories.h
    libcockatrice/utility/string_limits.h
    libcockatrice/utility/dice_limits.h
    libcockatrice/utility/counter_limits.h
    libcockatrice/utility/clamped_arithmetic.h
    libcockatrice/utility/zone_names.h
    libcockatrice/utility/days_years_between.h
    libcockatrice/utility/server_rate_limiter.h
    libcockatrice/utility/socket_frame_decoder.h
    libcockatrice/utility/svg_recolor.h
    libcockatrice/utility/translation_loader.h
    libcockatrice/utility/user_data_backup.h
    libcockatrice/utility/warning_categories.h
)

add_library(libcockatrice_utility STATIC ${UTILITY_SOURCES} ${UTILITY_HEADERS})

target_include_directories(libcockatrice_utility PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

find_package(OpenSSL REQUIRED)

target_link_libraries(libcockatrice_utility PUBLIC libcockatrice_rng OpenSSL::Crypto ${QT_CORE_MODULE})

# RaiseOnHover is a widget behaviour: it belongs beside QtUtils, but it needs the
# Qt Widgets headers to compile, and the rest of this library is deliberately
# Core-only so a headless build (servatrice, the oracle) never links widgets.
if(WITH_CLIENT)
  target_sources(libcockatrice_utility PRIVATE libcockatrice/utility/raise_on_hover.cpp)
  target_link_libraries(libcockatrice_utility PRIVATE ${COCKATRICE_QT_VERSION_NAME}::Widgets)
endif()

set(ORACLE_LIBS)

include_directories(${${COCKATRICE_QT_VERSION_NAME}Core_INCLUDE_DIRS})

target_precompile_headers(libcockatrice_utility PRIVATE "${CMAKE_SOURCE_DIR}/cmake/pch/qtcore_pch.h")
