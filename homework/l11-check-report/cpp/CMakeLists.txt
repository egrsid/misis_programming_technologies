cmake_minimum_required(VERSION 3.16)
project(lecture_homework LANGUAGES CXX)
add_executable(solution main.cpp)
target_compile_features(solution PRIVATE cxx_std_17)
