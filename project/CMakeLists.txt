cmake_minimum_required(VERSION 3.16)
project(DiseaseSimulation LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(infect infect.cpp)

add_executable(interaction interaction.cpp)
target_link_libraries(interaction PRIVATE infect)

add_executable(population population.cpp)
target_link_libraries(population PRIVATE infect)

enable_testing()
add_test(NAME interaction_checks COMMAND interaction)
add_test(
    NAME population_checks
    COMMAND bash -c [=[printf '%s\n' 50 | "$1"]=] population-test "$<TARGET_FILE:population>"
)

add_executable(contain contain.cpp)
add_test(NAME contain_checks COMMAND contain)

option(BUILD_BONUS "Build the bonus exercises with OpenMP and Eigen" OFF)
if(BUILD_BONUS)
    find_package(OpenMP REQUIRED)
    find_package(Eigen3 REQUIRED)

    add_executable(settings_bonus settings_bonus.cpp)

    add_executable(parallel_bonus parallel_bonus.cpp)
    target_link_libraries(parallel_bonus PRIVATE infect OpenMP::OpenMP_CXX)

    add_executable(sir_bonus sir_bonus.cpp)
    target_link_libraries(sir_bonus PRIVATE Eigen3::Eigen)

    add_test(NAME settings_bonus_checks COMMAND settings_bonus)
    add_test(NAME parallel_bonus_checks COMMAND parallel_bonus)
    add_test(NAME sir_bonus_checks COMMAND sir_bonus)
endif()
