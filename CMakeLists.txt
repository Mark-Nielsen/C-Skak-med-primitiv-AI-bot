cmake_minimum_required(VERSION 3.16)
project(chess CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Optimering slået til som standard, så søgningen i bestMove() er hurtig
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Perft-test af trækgeneratoren (kræver ikke raylib)
add_executable(perft perft.cpp board.cpp)
