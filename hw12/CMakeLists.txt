cmake_minimum_required(VERSION 3.20)
project(hw12 LANGUAGES CXX)

find_package(Eigen3 3.4 REQUIRED)

add_executable(hw12 hw12.cpp)
target_compile_features(hw12 PRIVATE cxx_std_23)
target_link_libraries(hw12 PUBLIC Eigen3::Eigen)
