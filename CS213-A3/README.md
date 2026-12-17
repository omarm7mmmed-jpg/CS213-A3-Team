# CS213 - Assignment 3: Board Games Collection

An Object-Oriented C++ console application implementing five board games built on top of `BoardGame_Framework.h` with a unified main menu.

## Included Games

### 1. Numerical Tic-Tac-Toe (#9)
* **Board:** $3 \times 3$ grid where **Player 1** uses odd numbers (`1, 3, 5, 7, 9`) and **Player 2** uses even numbers (`2, 4, 6, 8`).
* **Rules:** Each number can be used only once per game. Players take turns placing an available number into an empty cell.
* **Win/Draw Condition:** The first player to form a horizontal, vertical, or diagonal line of three numbers summing to **15** wins. If all 9 cells are filled with no line summing to 15, the game ends in a draw.

### 2. Infinity Tic-Tac-Toe (#11)
* **Board:** $3 \times 3$ grid where players alternate placing `'X'` and `'O'`.
* **Rules:** Each player can have at most **3 active marks** on the board at any time. Starting from a player's 4th move, their oldest mark is automatically removed (FIFO order) as the new mark is placed.
* **Win/Draw Condition:** The first player to align 3 of their marks horizontally, vertically, or diagonally wins. Because the board can never fill up, a game with no winner ends in a draw after **100 moves** in total (`InfinityBoard::MAX_MOVES`).

### 3. Obstacles Tic-Tac-Toe (#10)
* **Board:** $6 \times 6$ grid where players alternate placing `'X'` and `'O'`.
* **Rules:** After every round (both players have moved once), **2 random obstacles** (`'#'`) are dropped onto empty cells.
* **Win/Draw Condition:** The first player to line up **4** of their marks horizontally, vertically, or diagonally wins. If the board fills with no line of 4, the game ends in a draw.

### 4. Four-in-a-row (#2)
* **Board:** $6$ rows $\times$ $7$ columns.
* **Rules:** On a turn the player picks a column, and the piece falls to the lowest empty row of that column. A full column rejects the move.
* **Win/Draw Condition:** The first player to line up **4** of their marks horizontally, vertically, or diagonally wins. If all 42 cells are filled with no line of 4, the game ends in a draw.

### 5. SUS Game (#1)
* **Board:** $3 \times 3$ grid where **Player S** places `'S'` and **Player U** places `'U'`.
* **Rules:** Every completed `S-U-S` sequence (in a row, a column, or a diagonal) scores **1 point** for the player who placed the symbol that completed it.
* **Win/Draw Condition:** The board is always played out to 9 moves; the higher score wins, and equal scores are a draw. The final score is printed by the console layer when the game ends.

## Smart AI

Every game in the menu has a real AI opponent, chosen per game on merit:

| Game | How the AI plays |
| --- | --- |
| Four-in-a-row | Alpha-beta search, 6 plies deep, over a "window of four" evaluation |
| Numerical Tic-Tac-Toe | Alpha-beta search, 9 plies deep, with a line-total evaluation |
| Infinity Tic-Tac-Toe | Alpha-beta search, 9 plies deep, with a threat-per-line evaluation |
| SUS | Full-depth alpha-beta search to the end of the game (9 moves) |
| Obstacles Tic-Tac-Toe | No search: obstacles are random, so it scores each empty cell with a one-move tactical check |

All five share `bgf::SmartAI` (`SmartAI.h`), so each one always plays a legal
move, always returns a move when one exists, and always terminates: the search
is depth-limited and also stops at a fixed node budget.

## Project Structure
* `BoardGame_Framework.h` — Core generic board game framework (`Board`, `Player`, `RandomPlayer`, `UI`, `ConsoleUI`, `GameEngine`).
* `SmartAI.h` — Shared depth-limited alpha-beta engine (`bgf::SmartAI`) that every game's AI builds on: it searches over `clone()` / `update_board()` / `get_valid_moves()`, keeps a node budget, and only ever returns a move from the board's own legal move list.
* `Numerical_Game.h` / `Numerical_Game.cpp` — Board logic, console UI and `NumericalAI` for Numerical Tic-Tac-Toe.
* `Infinity_Game.h` / `Infinity_Game.cpp` — Board logic (using a FIFO queue), console UI and `InfinityAI` for Infinity Tic-Tac-Toe.
* `Obstacles_Game.h` / `Obstacles_Game.cpp` — Board logic (random obstacles), console UI and `ObstaclesAI` for Obstacles Tic-Tac-Toe.
* `FourInARow_Game.h` / `FourInARow_Game.cpp` — Board logic (gravity drops), console UI and `FourInARowAI` for Four-in-a-row.
* `SUS_Game.h` / `SUS_Game.cpp` — Board logic (sequence scoring), console UI and `SUSAI` for the SUS Game.
* `FiveByFive_Game.h` / `FiveByFive_Game.cpp` — An extra 5x5 game kept in the repository; it is **not** in the menu and **not** in the CMake target.
* `main.cpp` — Unified console menu to select one of the five games and the player modes (Human / Random Computer / Smart AI, for either side).
* `CMakeLists.txt` — CMake build configuration for the `CS213_A3_Team` executable.

## How to Build & Run
1. Open the project folder in **CLion** (or any C++20 compiler supporting CMake).
2. Build and run the executable target `CS213_A3_Team`.
3. Choose a game from the menu (`1` Numerical, `2` Infinity, `3` Obstacles, `4` Four-in-a-row, `5` SUS, `0` to Exit).
4. For each player, choose the type: `1` Human, `2` Random Computer, `3` Smart AI.
