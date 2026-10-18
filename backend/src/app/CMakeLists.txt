# app module: builds the siem executable and wires every module together.
find_package(Threads REQUIRED)

# Wiring logic, linked against the real modules by the executable and against
# fakes of the contracts by the tests.
add_library(siem_app_pipeline app_pipeline.c app_config.c app_run.c)
target_include_directories(siem_app_pipeline PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(siem_app_pipeline PUBLIC siem_api Threads::Threads)

add_executable(siem main.c)

siem_add_test(test_app_pipeline tests/test_app_pipeline.c tests/fakes.c LIBS siem_app_pipeline)
siem_add_test(test_app_config tests/test_app_config.c tests/fakes.c LIBS siem_app_pipeline)
siem_add_test(test_app_run tests/test_app_run.c tests/fakes.c LIBS siem_app_pipeline)
