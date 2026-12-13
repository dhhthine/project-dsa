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

# Main program (main.cpp + algorithm sources). Test files are added later as separate targets.
file(GLOB SRC_FILES CONFIGURE_DEPENDS src/*.cpp)
if(SRC_FILES)
  add_executable(topic10 ${SRC_FILES})
else()
  message(STATUS "No sources in src/ yet - nothing to build.")
endif()