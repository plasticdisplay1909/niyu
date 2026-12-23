
cmake_minimum_required(VERSION 3.20)

project(NIYU
    VERSION 0.1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Main executable
add_executable(niyu
    src/main.cpp
    src/lexer/token.cpp
)

# Header directories
target_include_directories(niyu
    PRIVATE
    ${PROJECT_SOURCE_DIR}/include
)

