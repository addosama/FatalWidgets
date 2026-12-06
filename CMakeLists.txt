cmake_minimum_required(VERSION 4.3)
project(futality)

set(CMAKE_CXX_STANDARD 20)

add_subdirectory(libs/freetype)
add_subdirectory(libs/imgui)

add_subdirectory(menu)
