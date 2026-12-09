cmake_minimum_required(VERSION 3.16)
project(task5 LANGUAGES CXX)

# 使用 C++17；导出编译数据库，供 VS Code 查找头文件和检查代码。
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# 查找已安装的 OpenCV 4，获得头文件目录和库列表。
find_package(OpenCV 4 REQUIRED)

# 将本目录的 main.cpp 编译为 mouse_tracking 可执行程序。
add_executable(mouse_tracking main.cpp)

# 本练习使用 OpenCV 的头文件和库。
target_include_directories(mouse_tracking PRIVATE
    ${OpenCV_INCLUDE_DIRS}
)
target_link_libraries(mouse_tracking PRIVATE ${OpenCV_LIBS})
