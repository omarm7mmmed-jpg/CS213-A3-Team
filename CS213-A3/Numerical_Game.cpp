#include "Numerical_Game.h"
#include <iostream>
#include <algorithm>
#include <limits>

using namespace std;

NumericalBoard::NumericalBoard()
    : bgf::Board<int>(3, 3, BLANK) {
}

bool NumericalBoard::check_line(int a, int b, int c) const {
    return (a != BLANK && b != BLANK && c != BLANK && (a + b + c == 15));
}

bool NumericalBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int num = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }
    if (num < 1 || num > 9 || used_numbers.count(num)) {
        return false;
    }

    bool is_odd_turn = (n_moves % 2 == 0);
    if (is_odd_turn && num % 2 == 0) return false;
    if (!is_odd_turn && num % 2 != 0) return false;

    board[x][y] = num;
    used_numbers.insert(num);
    ++n_moves;
    return true;
}

bool NumericalBoard::is_win(const bgf::Player<int>& player) const {
    for (int i = 0; i < 3; ++i) {
        if (check_line(board[i][0], board[i][1], board[i][2]) ||
            check_line(board[0][i], board[1][i], board[2][i])) {
            return true;
        }
    }
    return check_line(board[0][0], board[1][1], board[2][2]) ||
           check_line(board[0][2], board[1][1], board[2][0]);
}

bool NumericalBoard::is_draw(const bgf::Player<int>& player) const {
    return n_moves == 9 && !is_win(player);
}

unique_ptr<bgf::Board<int>> NumericalBoard::clone() const {
    return make_unique<NumericalBoard>(*this);
}

vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int symbol) const {
    vector<bgf::Move<int>> moves;
    bool want_odd = (symbol % 2 != 0);

    for (int num = (want_odd ? 1 : 2); num <= 9; num += 2) {
        if (used_numbers.count(num)) continue;
        for (int i = 0; i < rows; ++i) {
            for (int j = 0; j < columns; ++j) {
                if (board[i][j] == BLANK) {
                    moves.emplace_back(i, j, num);
                }
            }
        }
    }
    return moves;
}

// ---------------------------------------------------------------------------
// Smart AI
// ---------------------------------------------------------------------------
namespace {

const int LINES[8][3][2] = {
    {{0,0},{0,1},{0,2}}, {{1,0},{1,1},{1,2}}, {{2,0},{2,1},{2,2}},
    {{0,0},{1,0},{2,0}}, {{0,1},{1,1},{2,1}}, {{0,2},{1,2},{2,2}},
    {{0,0},{1,1},{2,2}}, {{0,2},{1,1},{2,0}}
};

bool available_number(const bgf::Board<int>& board, int num) {
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            if (board.get_cell(i, j) == num) return false;
    return true;
}

} // namespace

int NumericalAI::evaluate(const bgf::Board<int>& board, int me) const {
    int score = 0;
    int my_parity = (me % 2 != 0) ? 1 : 0;   // 1 = odd numbers, 0 = even numbers

    for (const auto& line : LINES) {
        int sum = 0, empty = 0;
        for (const auto& cell : line) {
            int v = board.get_cell(cell[0], cell[1]);
            if (v == 0) ++empty;
            else sum += v;
        }
        if (empty == 0) continue;            // line already finished, no value left
        int needed = 15 - sum;
        if (needed <= 0) continue;           // overshot or exactly 15 elsewhere: dead line

        // Can the number this line still needs be played by me, or by them?
        bool i_can = false, they_can = false;
        if (empty == 1) {
            if (needed >= 1 && needed <= 9 && available_number(board, needed))
                ((needed % 2 != 0) == (my_parity == 1) ? i_can : they_can) = true;
        }
        else {
            for (int n = 1; n <= 9; ++n) {
                if (!available_number(board, n)) continue;
                if (empty == 2) {
                    int partner = needed - n;
                    if (partner >= 1 && partner <= 9 && partner != n && available_number(board, partner)) {
                        if (((n % 2 != 0) == (my_parity == 1))) i_can = true;
                        else they_can = true;
                    }
                }
                else if (n < needed) {
                    if (((n % 2 != 0) == (my_parity == 1))) i_can = true;
                    else they_can = true;
                }
            }
        }

        int weight = (empty == 1) ? 1000 : (empty == 2 ? 120 : 15);
        if (i_can && they_can) score += weight / 4;   // contested line: small edge
        else if (i_can) score += weight;              // only I can finish it
        else if (they_can) score -= (weight * 3) / 2; // must be blocked
    }
    return score;
}

std::vector<bgf::Move<int>> NumericalAI::order_moves(std::vector<bgf::Move<int>> moves) const {
    // Try the cells that sit on the most lines first (centre, then edges).
    auto cell_weight = [](int x, int y) {
        return (x == 1 && y == 1) ? 3 : ((x == 1 || y == 1) ? 2 : 1);
    };
    std::stable_sort(moves.begin(), moves.end(), [&](const bgf::Move<int>& a, const bgf::Move<int>& b) {
        return cell_weight(a.get_x(), a.get_y()) > cell_weight(b.get_x(), b.get_y());
    });
    return moves;
}

NumericalConsoleUI::NumericalConsoleUI()
    : bgf::ConsoleUI<int>(3) {
}

array<shared_ptr<bgf::Player<int>>, 2> NumericalConsoleUI::setup_players() {
    auto create_player = [this](const string& label, int symbol) -> shared_ptr<bgf::Player<int>> {
        string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::AI) {
            return make_shared<NumericalAI>(name, symbol);
        }
        if (type == bgf::PlayerType::RANDOM) {
            return make_shared<bgf::RandomPlayer<int>>(name, symbol);
        }
        return make_shared<bgf::Player<int>>(name, symbol, bgf::PlayerType::HUMAN);
    };

    return {
        create_player("Player 1 (Odd: 1,3,5,7,9)", 1),
        create_player("Player 2 (Even: 2,4,6,8)", 2)
    };
}

optional<bgf::Move<int>> NumericalConsoleUI::get_human_move(const bgf::Player<int>& player) {
    int x, y, num;
    string parity = (player.get_symbol() % 2 != 0) ? "ODD (1,3,5,7,9)" : "EVEN (2,4,6,8)";
    cout << "\n" << player.get_name() << " [" << parity
         << "], enter row (0-2), col (0-2), and number: ";

    while (!(cin >> x >> y >> num)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Please enter three numbers (row col num): ";
    }

    return bgf::Move<int>(x, y, num);
}

