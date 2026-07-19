cmake_minimum_required(VERSION 3.14)
project(FAST-SP VERSION 1.0.0 LANGUAGES CXX)

# C++17 标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 编译选项
if(MSVC)
    add_compile_options(/W3 /utf-8)
else()
    add_compile_options(-Wall -Wextra -O2)
endif()

# 头文件目录
include_directories(${CMAKE_SOURCE_DIR}/include)

# 源文件
set(SOURCES src/main.cpp)

# 可执行文件
add_executable(fast_sp ${SOURCES})

# 输出目录设置
set_target_properties(fast_sp PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

# 安装规则
install(TARGETS fast_sp DESTINATION bin)
install(DIRECTORY include/ DESTINATION include)
