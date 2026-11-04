# Module storage (domaine B. Coeur) : targets et tests de ce module.
find_package(SQLite3 REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(CJSON REQUIRED IMPORTED_TARGET libcjson)

add_library(siem_storage storage.c)
target_link_libraries(siem_storage PUBLIC SQLite::SQLite3 PkgConfig::CJSON)

siem_add_test(test_storage tests/test_storage.c LIBS siem_storage)
