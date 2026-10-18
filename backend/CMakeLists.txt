# CONTRACT: shared file, change it only with everyone's agreement.
# Each module declares its own targets in its own CMakeLists.txt.
cmake_minimum_required(VERSION 3.16)
project(siem_purple C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
add_compile_options(-Wall -Wextra -Wpedantic)

option(SIEM_SANITIZE "Build with ASan and UBSan" ON)
option(SIEM_BUILD_TESTS "Build the Unity test suites" ON)

if(SIEM_SANITIZE)
  add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
  add_link_options(-fsanitize=address,undefined)
endif()

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)

if(SIEM_BUILD_TESTS)
  enable_testing()
  include(FetchContent)
  FetchContent_Declare(unity
    URL https://github.com/ThrowTheSwitch/Unity/archive/refs/tags/v2.6.0.tar.gz)
  FetchContent_MakeAvailable(unity)
endif()

# siem_add_test(<name> <sources...> [LIBS <libs...>])
# Declares one Unity test executable and registers it with ctest.
function(siem_add_test name)
  if(NOT SIEM_BUILD_TESTS)
    return()
  endif()
  cmake_parse_arguments(ARG "" "" "LIBS" ${ARGN})
  add_executable(${name} ${ARG_UNPARSED_ARGUMENTS})
  target_link_libraries(${name} PRIVATE unity ${ARG_LIBS})
  add_test(NAME ${name} COMMAND ${name})
endfunction()

add_subdirectory(third_party)
add_subdirectory(src/collectors)
add_subdirectory(src/parsers)
add_subdirectory(src/storage)
add_subdirectory(src/detection)
add_subdirectory(src/scorer)
add_subdirectory(src/api)
add_subdirectory(src/app)
add_subdirectory(tests)
