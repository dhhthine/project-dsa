cmake_minimum_required(VERSION 3.16)
project(topic10 CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

if(NOT MSVC)
  add_compile_options(-O2 -Wall)
endif()

include_directories(include)
enable_testing()

# Everything in src/ except main.cpp is the "core" library, shared by the program and the tests.
file(GLOB CORE_SOURCES CONFIGURE_DEPENDS src/*.cpp)
list(FILTER CORE_SOURCES EXCLUDE REGEX ".*[/\\\\]main\\.cpp$")
if(CORE_SOURCES)
  add_library(core STATIC ${CORE_SOURCES})
endif()

# Main program: needs src/main.cpp (added with the CLI task).
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp)
  add_executable(topic10 src/main.cpp)
  if(TARGET core)
    target_link_libraries(topic10 core)
  endif()
else()
  message(STATUS "src/main.cpp not found yet - skipping the topic10 executable.")
endif()

# Tests: every tests/test_*.cpp becomes its own executable named after the file, run by `ctest`.
file(GLOB TEST_SOURCES CONFIGURE_DEPENDS tests/test_*.cpp)
foreach(test_src ${TEST_SOURCES})
  get_filename_component(test_name ${test_src} NAME_WE)
  add_executable(${test_name} ${test_src})
  if(TARGET core)
    target_link_libraries(${test_name} core)
  endif()
  add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()