# parsers module: targets and tests of this module only.
# Example:
#   add_library(siem_parsers parser_example.c)
#   siem_add_test(test_parser_example tests/test_parser_example.c LIBS siem_parsers)


# Parsers module: targets and tests of this module only.

find_package(PkgConfig REQUIRED)
pkg_check_modules(CJSON REQUIRED IMPORTED_TARGET libcjson)

add_library(siem_parsers parser_agent_json.c parser_auth_log.c parser_access_log.c
  parser_tcpdump_syn.c parser_tcpdump_data.c)

target_include_directories(siem_parsers PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(siem_parsers PUBLIC
  PkgConfig::CJSON
)

siem_add_test(
  test_parser_agent_json
  tests/test_parser_agent_json.c
  LIBS siem_parsers
)

siem_add_test(
  test_parser_auth_log
  tests/test_parser_auth_log.c
  LIBS siem_parsers
)

siem_add_test(
  test_parser_access_log
  tests/test_parser_access_log.c
  LIBS siem_parsers
)

siem_add_test(
  test_parser_tcpdump_syn
  tests/test_parser_tcpdump_syn.c
  LIBS siem_parsers
)

siem_add_test(
  test_parser_tcpdump_data
  tests/test_parser_tcpdump_data.c
  LIBS siem_parsers
)