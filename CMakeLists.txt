cmake_minimum_required(VERSION 3.31)
project(Hexagon)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

include(FetchContent)

FetchContent_Declare(
        fmt
        GIT_REPOSITORY  https://github.com/fmtlib/fmt
        GIT_TAG         11.0.2
)

FetchContent_MakeAvailable(fmt)


FetchContent_Declare(
        SFML
        GIT_REPOSITORY https://github.com/SFML/SFML.git
        GIT_TAG 3.0.1
        GIT_SHALLOW ON
        EXCLUDE_FROM_ALL
        SYSTEM
)
FetchContent_MakeAvailable(SFML)

add_executable(Hexagon main.cpp
        HexCell.cpp
        HexCell.h
        Board.cpp
        Board.h
        MenuButton.cpp
        MenuButton.h
        Game.cpp
        Game.h)
target_link_libraries(Hexagon
        PRIVATE
        SFML::Graphics
        SFML::Audio
        SFML::Window
        SFML::System
        fmt)
