cmake_minimum_required(VERSION 3.16)
project(chess CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Optimering slået til som standard, så søgningen i bestMove() er hurtig
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Kildefilerne er UTF-8 (danske bogstaver i statuslinjen)
if(MSVC)
    add_compile_options(/utf-8)
endif()

# Hent raylib 5.5 automatisk
include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 5.5
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(raylib)

# Selve spillet
add_executable(chess main.cpp board.cpp engine.cpp)
find_package(Threads REQUIRED)
target_link_libraries(chess raylib Threads::Threads)

# Perft-test af trækgeneratoren (kræver ikke raylib)
add_executable(perft perft.cpp board.cpp)
