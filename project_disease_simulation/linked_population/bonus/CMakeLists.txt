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
