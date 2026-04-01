cmake_minimum_required(VERSION 3.20)
project(bench-qpainter LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(bench-qpainter main.cpp)
target_link_libraries(bench-qpainter PRIVATE Qt6::Widgets)
target_compile_definitions(bench-qpainter PRIVATE
    MDREAD_SOURCE_DIR="${CMAKE_SOURCE_DIR}/.."
)
