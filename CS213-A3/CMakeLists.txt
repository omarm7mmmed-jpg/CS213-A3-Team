cmake_minimum_required(VERSION 3.16)
project(CS213_A3_Team)

set(CMAKE_CXX_STANDARD 20)

add_executable(CS213_A3_Team main.cpp
        SmartAI.h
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
