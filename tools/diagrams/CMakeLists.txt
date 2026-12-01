cmake_minimum_required(VERSION 3.10)
project(ArduinoLinqDiagrams CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(diagrams diagrams.cpp)
target_include_directories(diagrams PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../src)

if(MSVC)
  target_compile_options(diagrams PRIVATE /W4 /EHsc /utf-8)
  target_compile_definitions(diagrams PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
