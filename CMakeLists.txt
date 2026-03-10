cmake_minimum_required(VERSION 3.10)

project(im-select-win11mspy)
set(CMAKE_CXX_STANDARD 17)
add_executable(im-select-win11mspy main.cpp)
target_link_libraries(im-select-win11mspy comsuppw.lib)
