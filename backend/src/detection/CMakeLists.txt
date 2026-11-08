# Module detection (domaine B. Coeur) : targets et tests de ce module.
find_package(PkgConfig REQUIRED)
pkg_check_modules(CJSON REQUIRED IMPORTED_TARGET libcjson)

add_library(siem_detection detection.c)
target_link_libraries(siem_detection PUBLIC PkgConfig::CJSON)

siem_add_test(test_detection tests/test_detection.c LIBS siem_detection)
