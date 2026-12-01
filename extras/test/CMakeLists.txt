cmake_minimum_required(VERSION 3.10)
project(ArduinoLinqTests CXX)

if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 11)
endif()
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(tests tests.cpp)
target_include_directories(tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../src)

if(MSVC)
  target_compile_options(tests PRIVATE /W4 /EHsc /utf-8)
else()
  target_compile_options(tests PRIVATE -Wall -Wextra)
endif()

enable_testing()
add_test(NAME tests COMMAND tests)
