#include "SUS_Game.h"
#include <iostream>
#include <limits>

using namespace std;

SUSBoard::SUSBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

int SUSBoard::count_sus_sequences() const {
    int count = 0;

    // Check rows and columns
    for (int i = 0; i < 3; ++i) {
        if (board[i][0] == 'S' && board[i][1] == 'U' && board[i][2] == 'S') {
            ++count;
        }
        if (board[0][i] == 'S' && board[1][i] == 'U' && board[2][i] == 'S') {
            ++count;
        }
    }

    // Check diagonals
    if (board[0][0] == 'S' && board[1][1] == 'U' && board[2][2] == 'S') {
        ++count;
    }
    if (board[0][2] == 'S' && board[1][1] == 'U' && board[2][0] == 'S') {
        ++count;
    }

    return count;
}

bool SUSBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    int before = count_sus_sequences();
    board[x][y] = sym;
    ++n_moves;
    int after = count_sus_sequences();

    int gained = after - before;
    if (gained > 0) {
        if (sym == 'S') scoreS += gained;
        else if (sym == 'U') scoreU += gained;
    }

    if (n_moves == 9) {
        cout << "\nFinal Score -> Player S: " << scoreS << " | Player U: " << scoreU << "\n";
    }

    return true;
}

bool SUSBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves < 9) return false;

    char sym = player.get_symbol();
    if (sym == 'S') return scoreS > scoreU;
    if (sym == 'U') return scoreU > scoreS;
    return false;
}

bool SUSBoard::is_draw(const bgf::Player<char>& player) const {
    return (n_moves == 9) && (scoreS == scoreU);
}

unique_ptr<bgf::Board<char>> SUSBoard::clone() const {
    return make_unique<SUSBoard>(*this);
}

vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

SUSConsoleUI::SUSConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

array<shared_ptr<bgf::Player<char>>, 2> SUSConsoleUI::setup_players() {
    auto create_player = [this](const string& label, char symbol) -> shared_ptr<bgf::Player<char>> {
        string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::RANDOM || type == bgf::PlayerType::AI) {
            return make_shared<bgf::RandomPlayer<char>>(name, symbol);
        }
        return make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    };

    return {
        create_player("Player S", 'S'),
        create_player("Player U", 'U')
    };
}

optional<bgf::Move<char>> SUSConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    cout << "\n" << player.get_name() << " (" << player.get_symbol()
         << "), enter x and y (0 to 2): ";

    while (!(cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}