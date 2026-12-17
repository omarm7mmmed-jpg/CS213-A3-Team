#pragma once

#include "BoardGame_Framework.h"
#include "SmartAI.h"
#include <array>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

class NumericalBoard : public bgf::Board<int> {
private:
    static constexpr int BLANK = 0;
    std::set<int> used_numbers;

    bool check_line(int a, int b, int c) const;

public:
    NumericalBoard();

    bool update_board(const bgf::Move<int>& move) override;
    bool is_win(const bgf::Player<int>& player) const override;
    bool is_draw(const bgf::Player<int>& player) const override;

    std::unique_ptr<bgf::Board<int>> clone() const override;
    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
};

/**
 * @brief Smart AI for Numerical Tic-Tac-Toe.
 *
 * The board is tiny but the branching factor is large (every free number in
 * every free cell), so this is a depth-limited alpha-beta search whose
 * evaluation is tactical: for each of the 8 lines it asks how close the line is
 * to 15 and whether the number still needed can be played by me or by the
 * opponent. That makes it see "this line needs a 6 and only I have the 6".
 */
class NumericalAI : public bgf::SmartAI<int> {
protected:
    int opponent_of(int symbol) const override { return (symbol == 1) ? 2 : 1; }
    bool is_full(const bgf::Board<int>& board) const override {
        return board.get_n_moves() >= 9;
    }
    int evaluate(const bgf::Board<int>& board, int me) const override;
    std::vector<bgf::Move<int>> order_moves(std::vector<bgf::Move<int>> moves) const override;

public:
    NumericalAI(std::string name, int symbol)
        : bgf::SmartAI<int>(std::move(name), symbol, 9, 350000) {}
};

class NumericalConsoleUI : public bgf::ConsoleUI<int> {
public:
    NumericalConsoleUI();

    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override;
    std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;
};