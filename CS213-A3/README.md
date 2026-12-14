# CS213 - Assignment 3: Board Games Collection

An Object-Oriented C++ console application implementing two Tic-Tac-Toe variants built on top of `BoardGame_Framework.h` with a unified main menu.

## Included Games

### 1. Numerical Tic-Tac-Toe (#9)
* **Board:** $3 \times 3$ grid where **Player 1** uses odd numbers (`1, 3, 5, 7, 9`) and **Player 2** uses even numbers (`2, 4, 6, 8`).
* **Rules:** Each number can be used only once per game. Players take turns placing an available number into an empty cell.
* **Win/Draw Condition:** The first player to form a horizontal, vertical, or diagonal line of three numbers summing to **15** wins. If all 9 cells are filled with no line summing to 15, the game ends in a draw.

### 2. Infinity Tic-Tac-Toe (#11)
* **Board:** $3 \times 3$ grid where players alternate placing `'X'` and `'O'`.
* **Rules:** Each player can have at most **3 active marks** on the board at any time. Starting from a player's 4th move, their oldest mark is automatically removed (FIFO order) as the new mark is placed.
* **Win Condition:** The first player to align 3 of their marks horizontally, vertically, or diagonally wins.

## Project Structure
* `BoardGame_Framework.h` — Core generic board game framework (unmodified).
* `Numerical_Game.h` / `Numerical_Game.cpp` — Board logic and console UI for Numerical Tic-Tac-Toe.
* `Infinity_Game.h` / `Infinity_Game.cpp` — Board logic (using a FIFO queue) and console UI for Infinity Tic-Tac-Toe.
* `main.cpp` — Unified console menu to select between games and player modes (Human vs. Human / Human vs. Random Computer).
* `CMakeLists.txt` — CMake build configuration.

## How to Build & Run
1. Open the project folder in **CLion** (or any C++17+ compiler supporting CMake).
2. Build and run the executable target (`main.cpp`).
3. Choose a game from the menu (`1` for Numerical, `2` for Infinity, `0` to Exit).
