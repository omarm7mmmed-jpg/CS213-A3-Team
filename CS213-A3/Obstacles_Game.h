#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <utility>
#include <vector>

class ObstaclesBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr char OBSTACLE = '#';
    std::mt19937 rng{ std::random_device{}() };

    void add_random_obstacles();

public:
    ObstaclesBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

/**
 * @brief Smart AI for Obstacles Tic-Tac-Toe.
 *
 * This one deliberately does not search ahead. After every round the board drops
 * two random obstacles, so any line of play the AI imagined would be changed by
 * randomness it cannot predict. Instead it scores each empty cell with a
 * one-move look at the real board: it takes a square that wins immediately,
 * blocks a square where the opponent would win immediately, and otherwise
 * prefers squares that extend its own runs of 3 and 2 while cutting the
 * opponent's. Obstacles are treated as permanently dead cells.
 */
class ObstaclesAI : public bgf::Player<char> {
private:
    int score_cell(const bgf::Board<char>& board, int r, int c) const;
    bool wins_at(const bgf::Board<char>& board, int r, int c, char symbol) const;

public:
    ObstaclesAI(std::string name, char symbol)
        : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

    std::optional<bgf::Move<char>> choose_move() override;
};

class ObstaclesConsoleUI : public bgf::ConsoleUI<char> {
public:
    ObstaclesConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};