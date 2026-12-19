cmake_minimum_required(VERSION 3.28)
project(Task_3 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(OpenCV REQUIRED)

function(add_opencv_executable target)
add_executable(${target} ${ARGN})
target_include_directories(${target} PRIVATE ${OpenCV_INCLUDE_DIRS} ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(${target} PRIVATE ${OpenCV_LIBS})
endfunction()

#动态库
add_library(armor_detector_impl SHARED src/armor_detector_impl.cpp)
target_compile_options(armor_detector_impl PRIVATE -O3)
target_include_directories(armor_detector_impl PRIVATE ${OpenCV_INCLUDE_DIRS} ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(armor_detector_impl PRIVATE ${OpenCV_LIBS})

#演示程序
add_opencv_executable(armor_detector src/armor_detector.cpp)
target_link_libraries(armor_detector PRIVATE armor_detector_impl)