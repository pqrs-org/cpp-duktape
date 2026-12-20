cmake_minimum_required(VERSION 3.24)
project(cpp_duktape_example LANGUAGES C CXX)
set(CMAKE_C_STANDARD 99)
set(CMAKE_CXX_STANDARD 23)

add_executable(example
  main.cpp
  ${CMAKE_CURRENT_LIST_DIR}/../src/duktape_wrapper.c
  ${CMAKE_CURRENT_LIST_DIR}/../src/console_wrapper.c
  ${CMAKE_CURRENT_LIST_DIR}/../src/module_node_wrapper.c)
target_include_directories(example PRIVATE
  ${CMAKE_CURRENT_LIST_DIR}/../include
  ${CMAKE_CURRENT_LIST_DIR}/../vendor/vendor/include)
