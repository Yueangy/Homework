cmake_minimum_required(VERSION 3.28)
project(Task_1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(OpenCV REQUIRED)

function(add_opencv_executable target)
add_executable(${target} ${ARGN})
target_include_directories(${target} PRIVATE ${OpenCV_INCLUDE_DIRS})
target_link_libraries(${target} PRIVATE ${OpenCV_LIBS})
endfunction()

add_opencv_executable(part1_coin_extraction src/part1_coin_extraction.cpp)
add_opencv_executable (part2_contour_area src/part2_contour_area.cpp)