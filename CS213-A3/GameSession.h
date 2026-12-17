#pragma once

// A GameSession is one game in progress: a board, two players, and the
// bgf::GameEngine that runs the turns. The window only talks to this interface,
// so it never needs to know which of the two cell types (int or char) a game
// uses, or which AI class plays for it.

#include "BoardGame_Framework.h"
#include "QtGameUI.h"

#include <QString>

#include <array>
#include <functional>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

/** @brief The five games in the menu, in menu order. */
enum class GameId
{
    Numerical,
    Infinity,
    Obstacles,
    FourInARow,
    SUS
};

/** @brief Everything the window shows about a game before it starts. */
struct GameInfo
{
    GameId id = GameId::Numerical;
    QString title;    // menu button and window header
    QString oneLine;  // second line of the menu button
    QString role1;    // first side, e.g. "Player 1 (X)"
    QString role2;    // second side
    QString rules;    // short rules text in the new-game dialog
};

/** @brief The five games, in menu order. */
const std::vector<GameInfo>& allGames();

/** @brief Look one game up by id. Every GameId in allGames() has an entry. */
const GameInfo& gameInfo(GameId id);

class GameSession
{
public:
    virtual ~GameSession() = default;

    virtual const GameInfo& info() const = 0;

    virtual int rows() const = 0;
    virtual int cols() const = 0;

    /**
     * @brief Build the two players through the UI and start the game.
     * @return false if the players could not be created.
     */
    virtual bool begin() = 0;

    virtual bool finished() const = 0;
    virtual QString statusMessage() const = 0;

    /** @brief Is the side to move a human (so a click is expected)? */
    virtual bool currentIsHuman() const = 0;

    /** @brief e.g. "Ali (X)", for the status line. */
    virtual QString currentPlayerLabel() const = 0;

    /** @brief A live score line, or an empty string for games that have none. */
    virtual QString scoreText() const { return QString(); }

    /** @brief Does a move need a number as well as a cell (Numerical Tic-Tac-Toe)? */
    virtual bool needsNumber() const = 0;

    /** @brief The numbers the side to move may still place, in ascending order. */
    virtual std::vector<int> availableNumbers() const = 0;

    /** @brief Would a click on this cell be a legal move right now? */
    virtual bool isPlayable(int row, int col) const = 0;

    /**
     * @brief Play the human's move.
     * @param number Used only by Numerical Tic-Tac-Toe; ignored by the other games.
     * @return false if the board rejected the move.
     */
    virtual bool playHumanMove(int row, int col, int number) = 0;

    /**
     * @brief Let the side to move play automatically (Random computer or Smart AI).
     * @return false if nothing was played.
     */
    virtual bool playComputerMove() = 0;
};

/**
 * @brief GameSession for one board type: int for Numerical, char for the rest.
 *
 * This is where the framework does the work. Every move goes through
 * bgf::GameEngine::submit_move(), every automatic move through
 * bgf::GameEngine::step_ai(), and the board is redrawn through the UI interface.
 * The window's only job is to turn a click into playHumanMove() and to call
 * playComputerMove() when it is the computer's turn.
 */
template <typename T>
class QtSession : public GameSession
{
public:
    using PlayerArray = std::array<std::shared_ptr<bgf::Player<T>>, 2>;
    using ScoreFunction = std::function<QString(const bgf::Board<T>&)>;

    QtSession(GameInfo info,
              std::shared_ptr<bgf::Board<T>> board,
              std::shared_ptr<QtGameUI<T>> ui,
              bool columnDrop,
              ScoreFunction scoreFunction = ScoreFunction())
        : info_(std::move(info)),
          board_(std::move(board)),
          ui_(std::move(ui)),
          columnDrop_(columnDrop),
          scoreFunction_(std::move(scoreFunction))
    {
    }

    const GameInfo& info() const override { return info_; }

    int rows() const override { return board_->get_rows(); }
    int cols() const override { return board_->get_columns(); }

    bool begin() override
    {
        PlayerArray players = ui_->setup_players();
        if (!players[0] || !players[1]) {
            return false;
        }
        engine_ = std::make_unique<bgf::GameEngine<T>>(board_, players, ui_);
        announced_ = false;
        refresh();
        return true;
    }

    bool finished() const override
    {
        return engine_ && engine_->get_status() != bgf::GameStatus::IN_PROGRESS;
    }

    QString statusMessage() const override
    {
        return engine_ ? QString::fromStdString(engine_->get_status_message()) : QString();
    }

    bool currentIsHuman() const override
    {
        if (!engine_ || finished()) {
            return false;
        }
        return engine_->get_current_player().get_type() == bgf::PlayerType::HUMAN;
    }

    QString currentPlayerLabel() const override
    {
        if (!engine_) {
            return QString();
        }
        const bgf::Player<T>& player = engine_->get_current_player();
        const QString name = QString::fromStdString(player.get_name());
        if constexpr (std::is_same_v<T, int>) {
            // Numerical Tic-Tac-Toe: a player's "symbol" is only the parity marker
            // (1 for the odd numbers, 2 for the even ones), so it is not shown.
            return name;
        }
        return name + QStringLiteral(" (") + cellText<T>(player.get_symbol()) + QStringLiteral(")");
    }

    QString scoreText() const override
    {
        return scoreFunction_ ? scoreFunction_(*board_) : QString();
    }

    bool needsNumber() const override
    {
        return std::is_same_v<T, int>;
    }

    std::vector<int> availableNumbers() const override
    {
        std::vector<int> numbers;
        if constexpr (std::is_same_v<T, int>) {
            // The board only accepts odd numbers on even n_moves and even numbers
            // on odd n_moves, and each number can be used once.
            const bool wantOdd = (board_->get_n_moves() % 2 == 0);
            for (int number = wantOdd ? 1 : 2; number <= 9; number += 2) {
                bool alreadyOnBoard = false;
                for (int r = 0; r < board_->get_rows() && !alreadyOnBoard; ++r) {
                    for (int c = 0; c < board_->get_columns(); ++c) {
                        if (board_->get_cell(r, c) == number) {
                            alreadyOnBoard = true;
                            break;
                        }
                    }
                }
                if (!alreadyOnBoard) {
                    numbers.push_back(number);
                }
            }
        }
        return numbers;
    }

    bool isPlayable(int row, int col) const override
    {
        if (!engine_ || finished() || !currentIsHuman()) {
            return false;
        }
        if (row < 0 || col < 0 || row >= board_->get_rows() || col >= board_->get_columns()) {
            return false;
        }
        if (columnDrop_) {
            // Four-in-a-row: the whole column is a target and the piece falls to
            // the lowest empty cell, so the column is playable while its top cell
            // is empty.
            return isBlankCell<T>(board_->get_cell(0, col));
        }
        return isBlankCell<T>(board_->get_cell(row, col));
    }

    bool playHumanMove(int row, int col, int number) override
    {
        if (!engine_ || finished() || !currentIsHuman()) {
            return false;
        }

        T symbol{};
        if constexpr (std::is_same_v<T, int>) {
            if (number < 1 || number > 9) {
                return false;
            }
            symbol = static_cast<T>(number);
        }
        else {
            symbol = engine_->get_current_player().get_symbol();
        }

        const int x = columnDrop_ ? 0 : row;
        const bgf::Move<T> move(x, col, symbol);
        if (!engine_->submit_move(move)) {
            return false;
        }
        refresh();
        return true;
    }

    bool playComputerMove() override
    {
        if (!engine_ || finished()) {
            return false;
        }
        if (engine_->get_current_player().get_type() == bgf::PlayerType::HUMAN) {
            return false;
        }
        const bool moved = engine_->step_ai();
        refresh();
        return moved;
    }

private:
    /** @brief Redraw through the UI interface, and announce the result once. */
    void refresh()
    {
        if (!engine_) {
            return;
        }
        ui_->display_board_matrix(board_->get_display_matrix());
        if (finished() && !announced_) {
            announced_ = true;
            ui_->display_message(engine_->get_status_message());
        }
    }

    GameInfo info_;
    std::shared_ptr<bgf::Board<T>> board_;
    std::shared_ptr<QtGameUI<T>> ui_;
    std::unique_ptr<bgf::GameEngine<T>> engine_;
    bool columnDrop_ = false;
    bool announced_ = false;
    ScoreFunction scoreFunction_;
};

/**
 * @brief Build a fresh session for one game and one pair of players.
 *
 * This is the Qt equivalent of the play_*() functions in main.cpp: it picks the
 * board and the player classes for the chosen game, and points the UI at the
 * window that will draw it.
 *
 * @param sink Where the board and the messages are drawn; the game window.
 */
std::unique_ptr<GameSession> makeGameSession(GameId id,
                                             bgf::PlayerType type1,
                                             bgf::PlayerType type2,
                                             const QString& name1,
                                             const QString& name2,
                                             QtBoardSink* sink);
