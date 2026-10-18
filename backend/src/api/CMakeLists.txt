# api module: targets and tests of this module only.
find_package(PkgConfig REQUIRED)
pkg_check_modules(CJSON REQUIRED IMPORTED_TARGET libcjson)

find_package(Threads REQUIRED)

add_library(siem_api api_json.c api_handlers.c api_server.c)
target_include_directories(siem_api PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(siem_api PUBLIC PkgConfig::CJSON mongoose Threads::Threads)

siem_add_test(test_api_json tests/test_api_json.c LIBS siem_api)
siem_add_test(test_api_handlers tests/test_api_handlers.c tests/fake_storage.c LIBS siem_api)
siem_add_test(test_api_server tests/test_api_server.c tests/fake_storage.c LIBS siem_api)
