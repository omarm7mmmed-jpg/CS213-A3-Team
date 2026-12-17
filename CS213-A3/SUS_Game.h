#pragma once

#include "BoardGame_Framework.h"
#include "SmartAI.h"
#include <array>
#include <memory>
#include <optional>
#include <vector>

class SUSBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    int scoreS = 0;
    int scoreU = 0;

    int count_sus_sequences() const;

public:
    SUSBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    // Without this, a game where U outscores S never ends: is_win(S) is false,
    // is_lose(S) is false and is_draw(S) is false, so the engine asks S for a
    // tenth move on a full board and loops forever.
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    // Scores are read by the console layer, which owns all printing.
    int get_score_s() const { return scoreS; }
    int get_score_u() const { return scoreU; }

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

/**
 * @brief Smart AI for the SUS game.
 *
 * The game is exactly nine moves long and each move fills one of the remaining
 * cells, so a complete search to the end of the game is cheap. The AI plays out
 * every possible continuation and scores the final S-U-S count, so it knows the
 * difference between completing a sequence itself and leaving a cell where the
 * opponent completes one.
 */
class SUSAI : public bgf::SmartAI<char> {
protected:
    char opponent_of(char symbol) const override { return (symbol == 'S') ? 'U' : 'S'; }
    bool is_full(const bgf::Board<char>& board) const override {
        return board.get_n_moves() >= 9;
    }
    int evaluate(const bgf::Board<char>& board, char me) const override;
    int root_tie_break(const bgf::Board<char>& board, char me) const override;

public:
    SUSAI(std::string name, char symbol)
        : bgf::SmartAI<char>(std::move(name), symbol, 9, 500000) {}
};

class SUSConsoleUI : public bgf::ConsoleUI<char> {
public:
    SUSConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};