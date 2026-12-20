cmake_minimum_required(VERSION 3.24)
project(cpp_duktape_tests LANGUAGES C CXX)
set(CMAKE_C_STANDARD 99)
set(CMAKE_CXX_STANDARD 23)

add_executable(cpp_duktape_test
  test.cpp
  ${CMAKE_CURRENT_LIST_DIR}/../src/duktape_wrapper.c
  ${CMAKE_CURRENT_LIST_DIR}/../src/console_wrapper.c
  ${CMAKE_CURRENT_LIST_DIR}/../src/module_node_wrapper.c)
target_include_directories(cpp_duktape_test PRIVATE
  ${CMAKE_CURRENT_LIST_DIR}/../include
  ${CMAKE_CURRENT_LIST_DIR}/../vendor/vendor/include)

include(CTest)
add_test(NAME cpp_duktape_test COMMAND cpp_duktape_test)
set_tests_properties(cpp_duktape_test PROPERTIES
  WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
