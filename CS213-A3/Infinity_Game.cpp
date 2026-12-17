#include "Infinity_Game.h"
#include <iostream>
#include <algorithm>
#include <limits>

using namespace std;

InfinityBoard::InfinityBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

bool InfinityBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    auto& current_queue = (sym == 'X') ? movesX : movesO;

    if (current_queue.size() == 3) {
        auto oldest = current_queue.front();
        current_queue.pop();
        board[oldest.first][oldest.second] = BLANK;
    }

    board[x][y] = sym;
    current_queue.push({x, y});
    ++n_moves;
    return true;
}

bool InfinityBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    for (int i = 0; i < 3; ++i) {
        if ((board[i][0] == s && board[i][1] == s && board[i][2] == s) ||
            (board[0][i] == s && board[1][i] == s && board[2][i] == s)) {
            return true;
        }
    }

    return (board[0][0] == s && board[1][1] == s && board[2][2] == s) ||
           (board[0][2] == s && board[1][1] == s && board[2][0] == s);
}

bool InfinityBoard::is_draw(const bgf::Player<char>& player) const {
    // The board can never fill up (at most 6 marks are on it), so the only
    // way to end a game nobody has won is the move limit set in the header.
    return n_moves >= MAX_MOVES && !is_win(player);
}

unique_ptr<bgf::Board<char>> InfinityBoard::clone() const {
    return make_unique<InfinityBoard>(*this);
}

vector<bgf::Move<char>> InfinityBoard::get_valid_moves(char symbol) const {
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

const int LINES[8][3][2] = {
    {{0,0},{0,1},{0,2}}, {{1,0},{1,1},{1,2}}, {{2,0},{2,1},{2,2}},
    {{0,0},{1,0},{2,0}}, {{0,1},{1,1},{2,1}}, {{0,2},{1,2},{2,2}},
    {{0,0},{1,1},{2,2}}, {{0,2},{1,1},{2,0}}
};

} // namespace

int InfinityAI::evaluate(const bgf::Board<char>& board, char me) const {
    char opp = (me == 'X') ? 'O' : 'X';
    int score = 0;

    for (const auto& line : LINES) {
        int mine = 0, theirs = 0;
        for (const auto& cell : line) {
            char v = board.get_cell(cell[0], cell[1]);
            if (v == me) ++mine;
            else if (v == opp) ++theirs;
        }
        if (mine > 0 && theirs > 0) continue;      // blocked line, worthless
        if (mine == 2) score += 120;               // one move from winning
        else if (mine == 1) score += 12;
        if (theirs == 2) score -= 150;             // must be blocked
        else if (theirs == 1) score -= 12;
    }

    // The centre belongs to four lines, so it is the most valuable square.
    char centre = board.get_cell(1, 1);
    if (centre == me) score += 20;
    else if (centre == opp) score -= 20;

    return score;
}

std::vector<bgf::Move<char>> InfinityAI::order_moves(std::vector<bgf::Move<char>> moves) const {
    auto weight = [](int x, int y) { return (x == 1 && y == 1) ? 3 : ((x == 1 || y == 1) ? 2 : 1); };
    std::stable_sort(moves.begin(), moves.end(), [&](const bgf::Move<char>& a, const bgf::Move<char>& b) {
        return weight(a.get_x(), a.get_y()) > weight(b.get_x(), b.get_y());
    });
    return moves;
}

InfinityConsoleUI::InfinityConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

array<shared_ptr<bgf::Player<char>>, 2> InfinityConsoleUI::setup_players() {
    auto create_player = [this](const string& label, char symbol) -> shared_ptr<bgf::Player<char>> {
        string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::AI) {
            return make_shared<InfinityAI>(name, symbol);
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

optional<bgf::Move<char>> InfinityConsoleUI::get_human_move(const bgf::Player<char>& player) {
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