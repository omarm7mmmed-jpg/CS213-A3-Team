# Opening this project in Qt Creator

Two programs are built from the same folder:

| Target | What it is |
| --- | --- |
| `CS213_A3_Qt` | The new windowed version. This is the one you want. |
| `CS213_A3_Team` | The original console version, unchanged. |

## Before you start

You need a **Qt 6** kit. Open Qt Creator and check the list of kits:
`Tools > Options > Kits` (on macOS: `Qt Creator > Preferences > Kits`), tab **Kits**.
Each entry shows a Qt version. If every kit says Qt 5, install Qt 6 with the Qt
Online Installer and add its "Desktop" kit, because this GUI is written for Qt 6.

## Step by step

1. **Put the files in the project folder.** Unzip the project, then copy the nine
   files listed at the end of this note into the same folder as `main.cpp` and
   `BoardGame_Framework.h` (the folder that also holds the old `CMakeLists.txt`,
   which you replace with the new one).

2. **Open the project.** In Qt Creator: `File > Open File or Project...`, go into
   that folder and pick **`CMakeLists.txt`**. Not the folder, not a `.cpp` file:
   the CMakeLists.txt.

3. **Configure the project.** Qt Creator shows a "Configure Project" page with a
   list of kits. Tick the kit whose Qt version is 6.x and click
   **Configure Project**. It runs CMake for a few seconds.

4. **Choose the windowed program.** In the bottom-left corner of the window there
   is a small button that shows the current program name and a picture of a
   screen, next to the green triangle (the Run button). Click that button and pick
   **`CS213_A3_Qt`**.
   (Same thing from the menu: `Projects` on the left edge > **Run** > *Run
   configuration* > `CS213_A3_Qt`.)

5. **Run it.** Press **Ctrl+R** (macOS: **Cmd+R**), or click the green triangle.

The first build takes a minute or two. After that, Run is quick.

## What you should see

A window titled **FCAI Board Games** with five buttons, one per game, and a Quit
button at the bottom.

Click a game, and a small dialog asks for each side: a name and a menu with
**Human**, **Random computer** or **Smart AI**. Player 1 is Human and Player 2 is
Smart AI by default, so you can click **Start game** straight away and play.

Then the board appears as a grid of squares. Click a square to play your move,
and the computer answers a moment later. The line under the board says whose turn
it is, and the box at the bottom shows the messages the game produces.

* **Four-in-a-row:** click anywhere in a column and the piece drops to the lowest
  free square of that column.
* **Numerical Tic-Tac-Toe:** pick a number in the *Number to place* menu first,
  then click an empty square. Blue numbers are player 1's odd numbers, red are
  player 2's even ones.
* **SUS:** the score line under the board updates as S-U-S lines are completed.

**Restart** (top right) starts the same game again with the same two players.
**Menu** (top left) goes back to the list of games.

## If something looks wrong

* **The Run button starts a black console window instead of the game window.**
  The target is still `CS213_A3_Team`. Repeat step 4 and pick `CS213_A3_Qt`.
* **CMake says "Qt 6 Widgets was not found".** The selected kit is not a Qt 6 kit.
  Go back to `Tools > Options > Kits`, install or add a Qt 6 desktop kit, then
  `Build > Run CMake` and configure again. The console program still builds and
  runs in that state; only the windowed one is skipped.
* **The build fails.** Read the red line at the bottom of the **Compile Output**
  pane (bottom of the window, next to *Issues*). The usual cause is a kit that is
  not Qt 6, or a file from the list below that was not copied into the folder.
* **A game with two computers plays itself.** That is intended: choose Smart AI
  for both sides and the window plays the whole game on its own.

## Files

New files (copy all of them in):

    QtGameUI.h            the UI class that implements the framework's UI interface
    GameSession.h         one game in progress, for both board types
    GameSession.cpp       which board and which players each game uses
    GameWindow.h          the window
    GameWindow.cpp        the window
    PlayerSetupDialog.h   the "who plays" dialog
    PlayerSetupDialog.cpp
    qt_main.cpp           main() of the windowed program

Changed file (replace the old one):

    CMakeLists.txt        now builds both targets

Untouched: `main.cpp`, `BoardGame_Framework.h`, `SmartAI.h`, and every
`*_Game.h` / `*_Game.cpp`. The games and the AI are exactly as they were.
