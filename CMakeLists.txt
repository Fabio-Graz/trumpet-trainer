cmake_minimum_required(VERSION 3.16)

project(trumpet-trainer
    VERSION 0.1.0
    DESCRIPTION "Trumpet Trainer - C++/gtkmm port"
    LANGUAGES CXX
)

# C++20 for designated initializers, std::optional, etc.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Export compile_commands.json for clangd / IDEs
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Default to Release if not specified
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# ---- Dependencies ----------------------------------------------------------

find_package(PkgConfig REQUIRED)
pkg_check_modules(GTKMM REQUIRED IMPORTED_TARGET gtkmm-4.0)
pkg_check_modules(SIGCPP REQUIRED IMPORTED_TARGET sigc++-3.0)

# nlohmann_json for config persistence (same JSON schema as the Python version)
find_package(nlohmann_json 3.11 REQUIRED)

# GoogleTest for unit tests (fetched if not found on the system)
include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.14.0
    GIT_SHALLOW    TRUE
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# ---- Core library (domain logic, no UI) ------------------------------------
# Keeping the domain logic in a separate library makes it easy to unit-test
# without linking gtkmm.

add_library(trumpet_core STATIC
    cpp/src/models/note.cpp
    cpp/src/models/trumpet_model.cpp
    cpp/src/models/exercise_model.cpp
    cpp/src/utils/config.cpp
    cpp/src/utils/i18n/translator.cpp
    cpp/src/utils/i18n/translation_manager.cpp
    cpp/src/controllers/main_controller.cpp
)

target_include_directories(trumpet_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/cpp/src
)

target_link_libraries(trumpet_core
    PUBLIC
        nlohmann_json::nlohmann_json
        PkgConfig::SIGCPP
)

target_compile_options(trumpet_core PRIVATE
    -Wall -Wextra -Wpedantic
)

# ---- Application executable ------------------------------------------------

add_executable(trumpet-trainer
    cpp/src/main.cpp
    cpp/src/views/staff_widget.cpp
    cpp/src/views/main_window.cpp
    cpp/src/views/settings_dialog.cpp
    cpp/src/views/reaction_chart_widget.cpp
    cpp/src/views/history_window.cpp
)

target_link_libraries(trumpet-trainer
    PRIVATE
        trumpet_core
        PkgConfig::GTKMM
)

target_compile_options(trumpet-trainer PRIVATE
    -Wall -Wextra -Wpedantic
)

# ---- Tests -----------------------------------------------------------------

enable_testing()

add_executable(trumpet_tests
    cpp/tests/test_note.cpp
    cpp/tests/test_trumpet_model.cpp
    cpp/tests/test_exercise_model.cpp
    cpp/tests/test_config.cpp
    cpp/tests/test_main_controller.cpp
    cpp/tests/test_translator.cpp
    cpp/tests/test_translation_manager.cpp
)

target_link_libraries(trumpet_tests
    PRIVATE
        trumpet_core
        GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(trumpet_tests)

# ---- Locale files ----------------------------------------------------------
# Copy the locale JSON files next to the executable so the Translator can
# find them at runtime. We prefer cpp/resources/locales/ if it exists,
# otherwise fall back to the Python source tree (src/utils/i18n/locales/).

set(LOCALES_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/cpp/resources/locales")
if(NOT EXISTS "${LOCALES_SOURCE_DIR}")
    set(LOCALES_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/src/utils/i18n/locales")
endif()

if(EXISTS "${LOCALES_SOURCE_DIR}")
    file(GLOB LOCALE_FILES "${LOCALES_SOURCE_DIR}/*.json")
    foreach(locale_file ${LOCALE_FILES})
        get_filename_component(locale_name "${locale_file}" NAME)
        configure_file(
            "${locale_file}"
            "${CMAKE_CURRENT_BINARY_DIR}/locales/${locale_name}"
            COPYONLY
        )
    endforeach()
    message(STATUS "Locales copied from: ${LOCALES_SOURCE_DIR}")
else()
    message(WARNING "No locales directory found — i18n will fall back to keys")
endif()
