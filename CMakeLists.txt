cmake_minimum_required(VERSION 3.25)

project(HeatEqnSolver LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.5.4
    GIT_SHALLOW TRUE
    GIT_PROGRESS TRUE
)

FetchContent_MakeAvailable(Catch2)
include(CTest)

add_library(heat_solver 
    src/core/grid.cpp 
    src/core/field2d.cpp
    src/core/reset_fields.cpp
    src/core/initialise_rod.cpp 
    src/verifier/verifier.cpp 
    src/solver/explicit/time_step.cpp 
    src/writer/writer.cpp 
    src/driver/simulation.cpp 
    src/driver/cli.cpp 
    src/solver/implicit/tridiagonal.cpp 
    src/solver/implicit/backward_euler.cpp 
    src/solver/implicit/crank_nicolson.cpp 
    src/solver/scheme.cpp
    src/solver/explicit/time_step_2d.cpp
    src/verifier/verifier_2d.cpp)

target_include_directories(heat_solver PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

add_executable(Main src/main.cpp)
add_executable(Bench src/bench/bench.cpp)
add_executable(BenchLayout src/bench/bench_layout.cpp src/bench/step_out_of_place.cpp)
add_executable(unit_tests 
    tests/test_grid.cpp 
    tests/test_initialise_rod.cpp 
    tests/test_verifier.cpp 
    tests/test_solver.cpp 
    tests/test_writer.cpp 
    tests/test_simulation.cpp 
    tests/test_cli.cpp 
    tests/test_convergence.cpp 
    tests/test_tridiagonal.cpp 
    tests/test_backward_euler.cpp 
    tests/test_crank_nicolson.cpp
    tests/test_time_order.cpp
    tests/test_field2d.cpp
    tests/test_field2d_explicit.cpp
    tests/test_reset_fields.cpp
    tests/test_verifier_2d.cpp
    tests/test_convergence_2d.cpp)

foreach(target IN ITEMS heat_solver Main Bench BenchLayout unit_tests)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 $<$<CONFIG:Debug>:/WX>)
    else()
        target_compile_options(${target} PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion
            $<$<CONFIG:Debug>:-Werror>
            $<$<CONFIG:Debug>:-fsanitize=address>
            $<$<CONFIG:Debug>:-fno-omit-frame-pointer>
        )
    endif()
endforeach()

foreach(target IN ITEMS Main Bench BenchLayout unit_tests)
    if(NOT MSVC)
        target_link_options(${target} PRIVATE $<$<CONFIG:Debug>:-fsanitize=address>)
    endif()
endforeach()

target_link_libraries(Main PRIVATE heat_solver)
target_link_libraries(Bench PRIVATE heat_solver)
target_link_libraries(BenchLayout PRIVATE heat_solver)
target_link_libraries(unit_tests PRIVATE Catch2::Catch2WithMain heat_solver)

list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)

include(Catch)
catch_discover_tests(unit_tests)

