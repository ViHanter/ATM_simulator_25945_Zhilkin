add_executable(atm_tests
    atm_tests.cpp
    ${PROJECT_SOURCE_DIR}/src/atm.cpp
    ${PROJECT_SOURCE_DIR}/src/account.cpp
    ${PROJECT_SOURCE_DIR}/src/card.cpp
    ${PROJECT_SOURCE_DIR}/src/cash_storage.cpp
    ${PROJECT_SOURCE_DIR}/src/db.cpp
)

target_include_directories(atm_tests PRIVATE ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(atm_tests PRIVATE ${ATM_LIBPQ_LIB})

add_test(NAME atm_tests COMMAND atm_tests)
