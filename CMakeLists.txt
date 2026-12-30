cmake_minimum_required(VERSION 3.16)

project(codesize VERSION 1.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)

include_directories(3rdParty)

# Gather all source files
file(GLOB SOURCES *.cpp)

add_executable(codesize ${SOURCES})

enable_testing()
add_executable(codesize_test tests/test.cpp helpers.cpp user_ignored_files.cpp)
add_test(NAME codesize_test COMMAND codesize_test)

install(TARGETS codesize DESTINATION bin)