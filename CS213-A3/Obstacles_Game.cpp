#include "Obstacles_Game.h"
#include <iostream>
#include <cstdlib>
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

// ---------------------------------------------------------------------------
// Smart AI
// ---------------------------------------------------------------------------
namespace {

constexpr char EMPTY_CELL = ' ';
constexpr char BLOCK = '#';

} // namespace

bool ObstaclesAI::wins_at(const bgf::Board<char>& board, int r, int c, char symbol) const {
    static const int dirs[4][2] = { {0,1}, {1,0}, {1,1}, {1,-1} };

    for (const auto& d : dirs) {
        for (int start = -3; start <= 0; ++start) {
            int count = 0;
            bool ok = true;
            for (int k = 0; k < 4; ++k) {
                int rr = r + (start + k) * d[0];
                int cc = c + (start + k) * d[1];
                if (rr == r && cc == c) { ++count; continue; }
                if (!board.in_bounds(rr, cc) || board.get_cell(rr, cc) != symbol) { ok = false; break; }
            }
            if (ok && count == 1) return true;
        }
    }
    return false;
}

int ObstaclesAI::score_cell(const bgf::Board<char>& board, int r, int c) const {
    char me = this->symbol;
    char opp = (me == 'X') ? 'O' : 'X';
    static const int dirs[4][2] = { {0,1}, {1,0}, {1,1}, {1,-1} };

    int score = 0;

    for (const auto& d : dirs) {
        for (int start = -3; start <= 0; ++start) {
            int mine = 0, theirs = 0;
            bool usable = true;
            for (int k = 0; k < 4; ++k) {
                int rr = r + (start + k) * d[0];
                int cc = c + (start + k) * d[1];
                if (!board.in_bounds(rr, cc)) { usable = false; break; }
                if (rr == r && cc == c) continue;          // pretend my mark is there
                char v = board.get_cell(rr, cc);
                if (v == BLOCK) { usable = false; break; } // an obstacle kills the window
                if (v == me) ++mine;
                else if (v == opp) ++theirs;
            }
            if (!usable || (mine > 0 && theirs > 0)) continue;

            if (theirs == 0) {
                if (mine == 3) score += 500;   // this move makes four: win
                else if (mine == 2) score += 45;
                else if (mine == 1) score += 6;
                else score += 2;
            }
            else if (mine == 0) {
                if (theirs == 3) score += 400; // blocks their four
                else if (theirs == 2) score += 40;
                else if (theirs == 1) score += 4;
            }
        }
    }

    // Stay near the middle: central squares belong to more lines and are less
    // exposed to being cut off by an obstacle on the edge.
    const int mid = 2;
    score += 4 - (std::abs(r - mid) + std::abs(c - mid));
    return score;
}

std::optional<bgf::Move<char>> ObstaclesAI::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::vector<bgf::Move<char>> moves = board->get_valid_moves(this->symbol);
    if (moves.empty()) return std::nullopt;

    char opp = (this->symbol == 'X') ? 'O' : 'X';

    // 1. Win now if that is possible.
    for (const auto& m : moves)
        if (wins_at(*board, m.get_x(), m.get_y(), this->symbol)) return m;

    // 2. Otherwise block a square where the opponent would win next turn.
    for (const auto& m : moves)
        if (wins_at(*board, m.get_x(), m.get_y(), opp)) return m;

    // 3. Otherwise play the best positional square.
    std::optional<bgf::Move<char>> best = moves.front();
    int best_score = -1000000;
    for (const auto& m : moves) {
        int value = score_cell(*board, m.get_x(), m.get_y());
        if (value > best_score) {
            best_score = value;
            best = m;
        }
    }
    return best;
}

ObstaclesConsoleUI::ObstaclesConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

array<shared_ptr<bgf::Player<char>>, 2> ObstaclesConsoleUI::setup_players() {
    auto create_player = [this](const string& label, char symbol) -> shared_ptr<bgf::Player<char>> {
        string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::AI) {
            return make_shared<ObstaclesAI>(name, symbol);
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