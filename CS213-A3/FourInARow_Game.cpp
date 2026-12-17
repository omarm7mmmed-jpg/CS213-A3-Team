#include "FourInARow_Game.h"
#include <iostream>
#include <algorithm>
#include <cstdlib>
#include <limits>

using namespace std;

FourInARowBoard::FourInARowBoard()
    : bgf::Board<char>(6, 7, BLANK) {
}

bool FourInARowBoard::update_board(const bgf::Move<char>& move) {
    int col = move.get_y();
    char sym = move.get_symbol();

    if (col < 0 || col >= columns) {
        return false;
    }

    // Find the lowest empty row in the chosen column
    for (int r = rows - 1; r >= 0; --r) {
        if (board[r][col] == BLANK) {
            board[r][col] = sym;
            ++n_moves;
            return true;
        }
    }

    // Column is full
    return false;
}

bool FourInARowBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    // Horizontal
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c <= columns - 4; ++c) {
            if (board[r][c] == s && board[r][c + 1] == s &&
                board[r][c + 2] == s && board[r][c + 3] == s) {
                return true;
            }
        }
    }

    // Vertical
    for (int r = 0; r <= rows - 4; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == s && board[r + 1][c] == s &&
                board[r + 2][c] == s && board[r + 3][c] == s) {
                return true;
            }
        }
    }

    // Main diagonal (\)
    for (int r = 0; r <= rows - 4; ++r) {
        for (int c = 0; c <= columns - 4; ++c) {
            if (board[r][c] == s && board[r + 1][c + 1] == s &&
                board[r + 2][c + 2] == s && board[r + 3][c + 3] == s) {
                return true;
            }
        }
    }

    // Anti-diagonal (/)
    for (int r = 0; r <= rows - 4; ++r) {
        for (int c = 3; c < columns; ++c) {
            if (board[r][c] == s && board[r + 1][c - 1] == s &&
                board[r + 2][c - 2] == s && board[r + 3][c - 3] == s) {
                return true;
            }
        }
    }

    return false;
}

bool FourInARowBoard::is_draw(const bgf::Player<char>& player) const {
    return (n_moves == rows * columns) && !is_win(player);
}

unique_ptr<bgf::Board<char>> FourInARowBoard::clone() const {
    return make_unique<FourInARowBoard>(*this);
}

vector<bgf::Move<char>> FourInARowBoard::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;
    for (int c = 0; c < columns; ++c) {
        if (board[0][c] == BLANK) {
            moves.emplace_back(0, c, symbol);
        }
    }
    return moves;
}

// ---------------------------------------------------------------------------
// Smart AI
// ---------------------------------------------------------------------------
namespace {

// Every window of four cells is scored from `me`'s point of view. A window
// that mixes both symbols is dead and worth nothing.
int score_window(char a, char b, char c, char d, char me) {
    char opp = (me == 'X') ? 'O' : 'X';
    int mine = 0, theirs = 0;
    for (char cell : {a, b, c, d}) {
        if (cell == me) ++mine;
        else if (cell == opp) ++theirs;
    }
    if (mine > 0 && theirs > 0) return 0;
    if (mine == 4) return 100000;
    if (theirs == 4) return -100000;
    if (mine == 3) return 60;      // open three: one move from winning
    if (theirs == 3) return -80;   // block theirs before my own plans
    if (mine == 2) return 8;
    if (theirs == 2) return -8;
    return 0;
}

} // namespace

int FourInARowAI::evaluate(const bgf::Board<char>& board, char me) const {
    const int rows = board.get_rows();
    const int cols = board.get_columns();
    int score = 0;

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c + 3 < cols; ++c)
            score += score_window(board.get_cell(r, c), board.get_cell(r, c + 1),
                                  board.get_cell(r, c + 2), board.get_cell(r, c + 3), me);
    }
    for (int r = 0; r + 3 < rows; ++r) {
        for (int c = 0; c < cols; ++c)
            score += score_window(board.get_cell(r, c), board.get_cell(r + 1, c),
                                  board.get_cell(r + 2, c), board.get_cell(r + 3, c), me);
    }
    for (int r = 0; r + 3 < rows; ++r) {
        for (int c = 0; c + 3 < cols; ++c)
            score += score_window(board.get_cell(r, c), board.get_cell(r + 1, c + 1),
                                  board.get_cell(r + 2, c + 2), board.get_cell(r + 3, c + 3), me);
    }
    for (int r = 0; r + 3 < rows; ++r) {
        for (int c = 3; c < cols; ++c)
            score += score_window(board.get_cell(r, c), board.get_cell(r + 1, c - 1),
                                  board.get_cell(r + 2, c - 2), board.get_cell(r + 3, c - 3), me);
    }

    // A piece in the middle column belongs to more windows, so prefer it.
    static const int centre_bonus[7] = { 0, 1, 2, 3, 2, 1, 0 };
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols && c < 7; ++c) {
            if (board.get_cell(r, c) == me) score += centre_bonus[c];
            else if (board.get_cell(r, c) != ' ') score -= centre_bonus[c];
        }
    }
    return score;
}

std::vector<bgf::Move<char>> FourInARowAI::order_moves(std::vector<bgf::Move<char>> moves) const {
    // Centre-first ordering: good moves are tried first, so alpha-beta prunes sooner.
    std::stable_sort(moves.begin(), moves.end(), [](const bgf::Move<char>& a, const bgf::Move<char>& b) {
        return std::abs(a.get_y() - 3) < std::abs(b.get_y() - 3);
    });
    return moves;
}

FourInARowConsoleUI::FourInARowConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

array<shared_ptr<bgf::Player<char>>, 2> FourInARowConsoleUI::setup_players() {
    auto create_player = [this](const string& label, char symbol) -> shared_ptr<bgf::Player<char>> {
        string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::AI) {
            return make_shared<FourInARowAI>(name, symbol);
        }
        if (type == bgf::PlayerType::RANDOM) {
            return make_shared<bgf::RandomPlayer<char>>(name, symbol);
        }
        return make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

optional<bgf::Move<char>> FourInARowConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int col;
    cout << "\n" << player.get_name() << " (" << player.get_symbol()
         << "), enter column (0 to 6): ";

    while (!(cin >> col) || col < 0 || col > 6) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Please enter a column between 0 and 6: ";
    }

    return bgf::Move<char>(0, col, player.get_symbol());
}