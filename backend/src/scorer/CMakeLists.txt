# Module scorer (domaine B. Coeur) : targets et tests de ce module.
find_package(PkgConfig REQUIRED)
pkg_check_modules(CJSON REQUIRED IMPORTED_TARGET libcjson)

add_library(siem_scorer scorer.c)
target_link_libraries(siem_scorer PUBLIC PkgConfig::CJSON m)

siem_add_test(test_scorer tests/test_scorer.c LIBS siem_scorer)

