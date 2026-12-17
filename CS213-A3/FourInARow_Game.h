#pragma once

#include "BoardGame_Framework.h"
#include "SmartAI.h"
#include <array>
#include <memory>
#include <optional>
#include <vector>

class FourInARowBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';

public:
    FourInARowBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

/**
 * @brief Smart AI for Four-in-a-row: alpha-beta search, 6 plies deep.
 *
 * The board is 6x7 with only 7 moves per turn, so a real search is affordable.
 * The evaluation scores every window of four cells: my four-in-a-row is huge,
 * an open three is strong, an open two is a nudge. It therefore builds its own
 * threats while blocking the opponent's, which is what a human player does.
 */
class FourInARowAI : public bgf::SmartAI<char> {
protected:
    char opponent_of(char symbol) const override { return (symbol == 'X') ? 'O' : 'X'; }
    bool is_full(const bgf::Board<char>& board) const override {
        return board.get_n_moves() >= board.get_rows() * board.get_columns();
    }
    int evaluate(const bgf::Board<char>& board, char me) const override;
    std::vector<bgf::Move<char>> order_moves(std::vector<bgf::Move<char>> moves) const override;

public:
    FourInARowAI(std::string name, char symbol)
        : bgf::SmartAI<char>(std::move(name), symbol, 6, 600000) {}
};

class FourInARowConsoleUI : public bgf::ConsoleUI<char> {
public:
    FourInARowConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};