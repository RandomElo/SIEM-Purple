#collectors module : targets and tests of this module only.
#Example:
#add_library(siem_collectors collector_example.c)
#siem_add_test(test_collector_example tests / test_collector_example.c LIBS siem_collectors)
#Collectors module : targets and tests of this module only.
# Collectors module: targets and tests of this module only.

find_package(Threads REQUIRED)

add_library(siem_collectors collector_agent_json.c)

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