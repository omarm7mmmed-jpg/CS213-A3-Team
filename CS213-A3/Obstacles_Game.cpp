#include "Obstacles_Game.h"
#include <iostream>
#include <limits>

using namespace std;

ObstaclesBoard::ObstaclesBoard()
    : bgf::Board<char>(6, 6, BLANK) {
}

void ObstaclesBoard::add_random_obstacles() {
    vector<pair<int, int>> empty_cells;
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                empty_cells.push_back({i, j});
            }
        }
    }

    for (int k = 0; k < 2 && !empty_cells.empty(); ++k) {
        uniform_int_distribution<int> dist(0, static_cast<int>(empty_cells.size()) - 1);
        int idx = dist(rng);
        board[empty_cells[idx].first][empty_cells[idx].second] = OBSTACLE;
        empty_cells.erase(empty_cells.begin() + idx);
    }
}

bool ObstaclesBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;

    // After every round (both players played), add 2 random obstacles
    if (n_moves % 2 == 0) {
        add_random_obstacles();
    }

    return true;
}

bool ObstaclesBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    // Check horizontal (4 in a row)
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c <= columns - 4; ++c) {
            if (board[r][c] == s && board[r][c + 1] == s &&
                board[r][c + 2] == s && board[r][c + 3] == s) {
                return true;
            }
        }
    }

    // Check vertical (4 in a column)
    for (int r = 0; r <= rows - 4; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == s && board[r + 1][c] == s &&
                board[r + 2][c] == s && board[r + 3][c] == s) {
                return true;
            }
        }
    }

    // Check main diagonal (\)
    for (int r = 0; r <= rows - 4; ++r) {
        for (int c = 0; c <= columns - 4; ++c) {
            if (board[r][c] == s && board[r + 1][c + 1] == s &&
                board[r + 2][c + 2] == s && board[r + 3][c + 3] == s) {
                return true;
            }
        }
    }

    // Check anti-diagonal (/)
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

bool ObstaclesBoard::is_draw(const bgf::Player<char>& player) const {
    if (is_win(player)) return false;

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                return false;
            }
        }
    }
    return true;
}

unique_ptr<bgf::Board<char>> ObstaclesBoard::clone() const {
    return make_unique<ObstaclesBoard>(*this);
}

vector<bgf::Move<char>> ObstaclesBoard::get_valid_moves(char symbol) const {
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

ObstaclesConsoleUI::ObstaclesConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

array<shared_ptr<bgf::Player<char>>, 2> ObstaclesConsoleUI::setup_players() {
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

optional<bgf::Move<char>> ObstaclesConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    cout << "\n" << player.get_name() << " (" << player.get_symbol()
         << "), enter x and y (0 to 5): ";

    while (!(cin >> x >> y) || x < 0 || x > 5 || y < 0 || y > 5) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Please enter two numbers between 0 and 5: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}