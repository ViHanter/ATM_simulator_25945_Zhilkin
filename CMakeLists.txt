cmake_minimum_required(VERSION 3.20)

project(ATM_simulator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(PkgConfig REQUIRED)
pkg_check_modules(FTXUI REQUIRED IMPORTED_TARGET ftxui)
pkg_check_modules(LIBPQ REQUIRED IMPORTED_TARGET libpq)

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
target_link_libraries(atm PRIVATE PkgConfig::FTXUI PkgConfig::LIBPQ)

set_target_properties(atm PROPERTIES OUTPUT_NAME atm.out)
