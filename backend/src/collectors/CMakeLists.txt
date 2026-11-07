#collectors module : targets and tests of this module only.
#Example:
#add_library(siem_collectors collector_example.c)
#siem_add_test(test_collector_example tests / test_collector_example.c LIBS siem_collectors)
#Collectors module : targets and tests of this module only.
# Collectors module: targets and tests of this module only.

find_package(Threads REQUIRED)

add_library(siem_collectors collector.c collector_tail.c collector_agent_json.c
  collector_auth_log.c collector_access_log.c collector_network_log.c)

target_include_directories(siem_collectors PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(siem_collectors PUBLIC
  siem_parsers
  Threads::Threads
)

siem_add_test(
  test_collector_agent_json
  tests/test_collector_agent_json.c
  LIBS siem_collectors
)

siem_add_test(
  test_collector_auth_log
  tests/test_collector_auth_log.c
  LIBS siem_collectors
)

siem_add_test(
  test_collector_access_log
  tests/test_collector_access_log.c
  LIBS siem_collectors
)

siem_add_test(
  test_collector_tail
  tests/test_collector_tail.c
  LIBS siem_collectors
)

siem_add_test(
  test_collector_network_log
  tests/test_collector_network_log.c
  LIBS siem_collectors
)
