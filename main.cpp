#include "BoardGame_Framework.h"
#include "Numerical_Game.h"
#include "Infinity_Game.h"
#include "Obstacles_Game.h"
#include "FourInARow_Game.h"
#include "SUS_Game.h"
#include <iostream>
#include <limits>
#include <memory>

using namespace std;

void play_numerical() {
    auto ui = make_shared<NumericalConsoleUI>();
    auto board = make_shared<NumericalBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<int> game(board, players, ui);
    game.run();
}

void play_infinity() {
    auto ui = make_shared<InfinityConsoleUI>();
    auto board = make_shared<InfinityBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_obstacles() {
    auto ui = make_shared<ObstaclesConsoleUI>();
    auto board = make_shared<ObstaclesBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_four_in_a_row() {
    auto ui = make_shared<FourInARowConsoleUI>();
    auto board = make_shared<FourInARowBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_sus() {
    auto ui = make_shared<SUSConsoleUI>();
    auto board = make_shared<SUSBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();

    // The score is board state; printing it is the console layer's job.
    if (board->get_n_moves() == 9) {
        ui->display_message("Final Score -> Player S: " + to_string(board->get_score_s()) +
                            " | Player U: " + to_string(board->get_score_u()));
    }
}

int main() {
    while (true) {
        cout << "\n==============================\n"
             << "   FCAI Board Games Menu\n"
             << "==============================\n"
             << "1. Numerical Tic-Tac-Toe (#9)\n"
             << "2. Infinity Tic-Tac-Toe (#11)\n"
             << "3. Obstacles Tic-Tac-Toe (#10)\n"
             << "4. Four-in-a-row (#2)\n"
             << "5. SUS Game (#1)\n"
             << "0. Exit\n"
             << "Choose a game: ";

        int choice;
        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid input. Please enter a number.\n";
            continue;
        }

        if (choice == 0) {
            cout << "Goodbye!\n";
            break;
        }

        switch (choice) {
            case 1:
                play_numerical();
                break;
            case 2:
                play_infinity();
                break;
            case 3:
                play_obstacles();
                break;
            case 4:
                play_four_in_a_row();
                break;
            case 5:
                play_sus();
                break;
            default:
                cout << "Invalid choice. Try again.\n";
                break;
        }
    }
    return 0;
}