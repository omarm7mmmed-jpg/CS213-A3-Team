#include "FiveByFive_Game.h"
#include <iostream>
#include <limits>

using namespace std;

FiveByFiveBoard::FiveByFiveBoard()
    : bgf::Board<char>(5, 5, BLANK) {
}

int FiveByFiveBoard::count_three_in_a_row(char s) const {
    int count = 0;

    // Horizontal
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c <= columns - 3; ++c) {
            if (board[r][c] == s && board[r][c + 1] == s && board[r][c + 2] == s) {
                ++count;
            }
        }
    }

    // Vertical
    for (int r = 0; r <= rows - 3; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == s && board[r + 1][c] == s && board[r + 2][c] == s) {
                ++count;
            }
        }
    }

    // Main diagonal (\)
    for (int r = 0; r <= rows - 3; ++r) {
        for (int c = 0; c <= columns - 3; ++c) {
            if (board[r][c] == s && board[r + 1][c + 1] == s && board[r + 2][c + 2] == s) {
                ++count;
            }
        }
    }

    // Anti-diagonal (/)
    for (int r = 0; r <= rows - 3; ++r) {
        for (int c = 2; c < columns; ++c) {
            if (board[r][c] == s && board[r + 1][c - 1] == s && board[r + 2][c - 2] == s) {
                ++count;
            }
        }
    }

    return count;
}

bool FiveByFiveBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK || n_moves >= 24) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;

    if (n_moves == 24) {
        cout << "\nFinal Score (3-in-a-row count) -> Player X: "
             << count_three_in_a_row('X') << " | Player O: "
             << count_three_in_a_row('O') << "\n";
    }

    return true;
}

bool FiveByFiveBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves < 24) return false;

    char sym = player.get_symbol();
    char opp = (sym == 'X') ? 'O' : 'X';
    return count_three_in_a_row(sym) > count_three_in_a_row(opp);
}

bool FiveByFiveBoard::is_draw(const bgf::Player<char>& player) const {
    if (n_moves < 24) return false;
    return count_three_in_a_row('X') == count_three_in_a_row('O');
}

unique_ptr<bgf::Board<char>> FiveByFiveBoard::clone() const {
    return make_unique<FiveByFiveBoard>(*this);
}

vector<bgf::Move<char>> FiveByFiveBoard::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;
    if (n_moves >= 24) return moves;

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

FiveByFiveConsoleUI::FiveByFiveConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

array<shared_ptr<bgf::Player<char>>, 2> FiveByFiveConsoleUI::setup_players() {
    auto create_player = [this](const string& label, char symbol) -> shared_ptr<bgf::Player<char>> {
        string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::RANDOM || type == bgf::PlayerType::AI) {
            return make_shared<bgf::RandomPlayer<char>>(name, symbol);
        }
        return make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

optional<bgf::Move<char>> FiveByFiveConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    cout << "\n" << player.get_name() << " (" << player.get_symbol()
         << "), enter x and y (0 to 4): ";

    while (!(cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Please enter two numbers between 0 and 4: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}