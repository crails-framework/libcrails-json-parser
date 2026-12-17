# Standalone build of the libcrails-json-parser tests from the monorepo sources:
#   cmake -S libcrails-json-parser/tests -B build && cmake --build build && ctest --test-dir build -V
cmake_minimum_required(VERSION 3.16)
project(crails-json-parser-tests CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Boost REQUIRED COMPONENTS program_options)
find_package(Threads REQUIRED)

set(root ${CMAKE_CURRENT_SOURCE_DIR}/../..)
file(GLOB_RECURSE framework_sources
  ${root}/libcrails/libcrails/crails/*.cpp
  ${root}/libcrails-logger/libcrails-logger/crails/*.cpp
  ${root}/libcrails-readfile/libcrails-readfile/crails/*.cpp
  ${root}/libcrails-renderer/libcrails-renderer/crails/*.cpp
  ${root}/libcrails-semantics/libcrails-semantics/crails/*.cpp
  ${root}/libdatatree/libdatatree/crails/std/*.cpp)

file(GLOB library_directories ${root}/lib*/lib*)

add_executable(json_parser_test
  parser/driver.cpp
  ${root}/libcrails-json-parser/libcrails-json-parser/crails/request_parsers/json_parser.cpp
  ${framework_sources})
target_include_directories(json_parser_test PRIVATE ${library_directories})
target_link_libraries(json_parser_test Boost::program_options Threads::Threads)

enable_testing()
add_test(NAME json_parser COMMAND json_parser_test)
