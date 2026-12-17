#pragma once

#include "BoardGame_Framework.h"
#include "SmartAI.h"
#include <array>
#include <memory>
#include <optional>
#include <queue>
#include <utility>
#include <vector>

class InfinityBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    // Neither player can ever be blocked (each keeps 3 marks on a 3x3 board and
    // always has an empty cell), so a game with no winner could run forever.
    // After this many total moves without a win the game is declared a draw.
    static constexpr int MAX_MOVES = 100;
    std::queue<std::pair<int, int>> movesX;
    std::queue<std::pair<int, int>> movesO;

public:
    InfinityBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

/**
 * @brief Smart AI for Infinity Tic-Tac-Toe.
 *
 * Only three marks per side are ever on the board, so the search tree stays
 * small and a deep search fits. The evaluation counts, for every line, how many
 * of my marks and the opponent's marks it holds and how many cells are still
 * empty: a line with two of mine and one empty cell is a threat worth winning on
 * now, and the same shape for the opponent must be answered.
 */
class InfinityAI : public bgf::SmartAI<char> {
protected:
    char opponent_of(char symbol) const override { return (symbol == 'X') ? 'O' : 'X'; }
    bool is_full(const bgf::Board<char>&) const override { return false; }  // never fills up
    int evaluate(const bgf::Board<char>& board, char me) const override;
    std::vector<bgf::Move<char>> order_moves(std::vector<bgf::Move<char>> moves) const override;

public:
    InfinityAI(std::string name, char symbol)
        : bgf::SmartAI<char>(std::move(name), symbol, 9, 400000) {}
};

class InfinityConsoleUI : public bgf::ConsoleUI<char> {
public:
    InfinityConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};