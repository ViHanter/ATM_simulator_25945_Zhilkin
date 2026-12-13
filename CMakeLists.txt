cmake_minimum_required(VERSION 3.20)

project(ATM_simulator LANGUAGES CXX)

enable_testing()

if (MINGW)
    get_filename_component(_mingw_bin "${CMAKE_CXX_COMPILER}" DIRECTORY)
    get_filename_component(_mingw_prefix "${_mingw_bin}" DIRECTORY)
    list(APPEND CMAKE_PREFIX_PATH "${_mingw_prefix}")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(PkgConfig QUIET)

if (WIN32)
    find_package(ftxui CONFIG REQUIRED)
    find_package(PostgreSQL REQUIRED)
    set(ATM_FTXUI_LIBS ftxui::component ftxui::dom ftxui::screen)
    set(ATM_LIBPQ_LIB PostgreSQL::PostgreSQL)
else()
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(FTXUI REQUIRED IMPORTED_TARGET ftxui)
    pkg_check_modules(LIBPQ REQUIRED IMPORTED_TARGET libpq)
    set(ATM_FTXUI_LIBS PkgConfig::FTXUI)
    set(ATM_LIBPQ_LIB PkgConfig::LIBPQ)
endif()

add_executable(atm
    src/window/main_screen.cpp
    src/window/screens.cpp
    src/atm.cpp
    src/account.cpp
    src/card.cpp
    src/cash_storage.cpp
    src/db.cpp
)

target_include_directories(atm PRIVATE src)
target_link_libraries(atm PRIVATE ${ATM_FTXUI_LIBS} ${ATM_LIBPQ_LIB})

set_target_properties(atm PROPERTIES OUTPUT_NAME atm.out)

add_subdirectory(tests)
