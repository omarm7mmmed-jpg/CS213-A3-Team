#include "Word_Game.h"
#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>

using namespace std;

WordBoard::WordBoard()
    : bgf::Board<char>(3, 3, BLANK) {
    load_dictionary();
}

void WordBoard::load_dictionary() {
    ifstream file("dic.txt");
    if (!file.is_open()) {
        file.open("../dic.txt");
    }

    string word;
    while (file >> word) {
        if (word.size() == 3) {
            for (char& ch : word) {
                ch = static_cast<char>(toupper(static_cast<unsigned char>(ch)));
            }
            dictionary.insert(word);
        }
    }
}

bool WordBoard::is_valid_word(const string& word) const {
    if (word.find(BLANK) != string::npos) return false;
    return dictionary.count(word) > 0;
}

bool WordBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = static_cast<char>(toupper(static_cast<unsigned char>(move.get_symbol())));

    if (!in_bounds(x, y) || board[x][y] != BLANK || !isalpha(static_cast<unsigned char>(sym))) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool WordBoard::is_win(const bgf::Player<char>& player) const {
    // Check rows and columns
    for (int i = 0; i < 3; ++i) {
        string row_word = { board[i][0], board[i][1], board[i][2] };
        string col_word = { board[0][i], board[1][i], board[2][i] };
        if (is_valid_word(row_word) || is_valid_word(col_word)) {
            return true;
        }
    }

    // Check diagonals
    string diag1 = { board[0][0], board[1][1], board[2][2] };
    string diag2 = { board[0][2], board[1][1], board[2][0] };
    return is_valid_word(diag1) || is_valid_word(diag2);
}

bool WordBoard::is_draw(const bgf::Player<char>& player) const {
    return (n_moves == 9) && !is_win(player);
}

unique_ptr<bgf::Board<char>> WordBoard::clone() const {
    return make_unique<WordBoard>(*this);
}

vector<bgf::Move<char>> WordBoard::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                for (char c = 'A'; c <= 'Z'; ++c) {
                    moves.emplace_back(i, j, c);
                }
            }
        }
    }
    return moves;
}

WordConsoleUI::WordConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

array<shared_ptr<bgf::Player<char>>, 2> WordConsoleUI::setup_players() {
    auto create_player = [this](const string& label, char symbol) -> shared_ptr<bgf::Player<char>> {
        string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::RANDOM || type == bgf::PlayerType::AI) {
            return make_shared<bgf::RandomPlayer<char>>(name, symbol);
        }
        return make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    };

    return {
        create_player("Player 1", '1'),
        create_player("Player 2", '2')
    };
}

optional<bgf::Move<char>> WordConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    char letter;
    cout << "\n" << player.get_name()
         << ", enter x, y (0 to 2) and a letter (A-Z): ";

    while (!(cin >> x >> y >> letter) || x < 0 || x > 2 || y < 0 || y > 2 ||
           !isalpha(static_cast<unsigned char>(letter))) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Enter x (0-2), y (0-2), and a valid letter: ";
    }

    letter = static_cast<char>(toupper(static_cast<unsigned char>(letter)));
    return bgf::Move<char>(x, y, letter);
}