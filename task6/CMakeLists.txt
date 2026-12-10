cmake_minimum_required(VERSION 3.16)
project(task6 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(OpenCV 4 REQUIRED)

# 和之前的作业一样，直接把各个 cpp 编译成一个可执行程序。
add_executable(armor_tracking
    main.cpp
    src/detector.cpp
    src/light.cpp
    src/armor.cpp
    src/pnp_solver.cpp
    src/tracker.cpp
)

target_include_directories(armor_tracking PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${OpenCV_INCLUDE_DIRS}
)
target_link_libraries(armor_tracking PRIVATE ${OpenCV_LIBS})
