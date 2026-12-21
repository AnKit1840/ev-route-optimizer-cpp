cmake_minimum_required(VERSION 3.16)
project(ElectricVehicleRouteOptimizer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

file(GLOB_RECURSE CORE_SOURCES CONFIGURE_DEPENDS src/*.cpp)
list(REMOVE_ITEM CORE_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp")

add_library(ev_core ${CORE_SOURCES})
target_include_directories(ev_core PUBLIC include src)

add_executable(ev_cli src/main.cpp)
add_executable(ev_tests tests/tests.cpp)
add_executable(ev_benchmark benchmarks/benchmark.cpp)

foreach(target ev_core ev_cli ev_tests ev_benchmark)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 /WX /permissive-)
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)
  endif()
endforeach()

target_link_libraries(ev_cli PRIVATE ev_core)
target_link_libraries(ev_tests PRIVATE ev_core)
target_link_libraries(ev_benchmark PRIVATE ev_core)

target_include_directories(ev_tests PRIVATE tests)
target_include_directories(ev_benchmark PRIVATE tests)

enable_testing()
add_test(NAME ev_tests COMMAND ev_tests)
set_tests_properties(ev_tests PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
