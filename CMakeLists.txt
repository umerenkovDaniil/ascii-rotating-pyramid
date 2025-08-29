cmake_minimum_required(VERSION 3.0)
project(ascii-rotating-pyramid C)

set(CMAKE_C_STANDARD 11)

add_executable(ascii-rotating-pyramid main.c)

set(CPACK_PROJECT_NAME ${PROJECT_NAME})
set(CPACK_PROJECT_VERSION ${PROJECT_VERSION})
include(CPack)