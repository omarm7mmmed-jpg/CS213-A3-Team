cmake_minimum_required(VERSION 3.16)
project(CS213_A3_Team LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---------------------------------------------------------------------------
# The games themselves: rules, players and AI. Both targets compile these same
# files, unchanged, so the console and the window play exactly the same games.
# ---------------------------------------------------------------------------
set(GAME_SOURCES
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

# ---------------------------------------------------------------------------
# 1. Qt GUI application (needs Qt 6 Widgets).
#    Declared first on purpose: Qt Creator runs the first executable target it
#    finds, so Run starts the window. The target selector next to the Run
#    button switches between the two applications at any time.
# ---------------------------------------------------------------------------
find_package(Qt6 QUIET COMPONENTS Widgets)

if(Qt6_FOUND)
    set(CMAKE_AUTOMOC ON)

    add_executable(CS213_A3_Qt
            qt_main.cpp
            GameWindow.cpp
            GameWindow.h
            PlayerSetupDialog.cpp
            PlayerSetupDialog.h
            GameSession.cpp
            GameSession.h
            QtGameUI.h
            ${GAME_SOURCES})

    target_include_directories(CS213_A3_Qt PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(CS213_A3_Qt PRIVATE Qt6::Widgets)
else()
    message(WARNING
            "Qt 6 Widgets was not found, so the GUI target 'CS213_A3_Qt' is not built. "
            "The console target 'CS213_A3_Team' still builds. In Qt Creator, choose a kit "
            "whose Qt version is 6.x (Tools > Options > Kits), then run CMake again.")
endif()

# ---------------------------------------------------------------------------
# 2. Console application (the original target, unchanged).
# ---------------------------------------------------------------------------
add_executable(CS213_A3_Team main.cpp ${GAME_SOURCES})
