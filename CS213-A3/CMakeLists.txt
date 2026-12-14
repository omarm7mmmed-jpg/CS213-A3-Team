cmake_minimum_required(VERSION 4.1)
project(untitled25)

set(CMAKE_CXX_STANDARD 20)

add_executable(untitled25 main.cpp
        Numerical_Game.cpp
        Numerical_Game.h
        Infinity_Game.cpp
        Infinity_Game.h
        Obstacles_Game.cpp
        Obstacles_Game.h
        FourInARow_Game.cpp
        FourInARow_Game.h
        SUS_Game.cpp
        SUS_Game.h)