#pragma once

// QtGameUI<T> is the Qt counterpart of the project's ConsoleUI<T>: it implements
// bgf::UI<T> so a game can be played in a window without touching a single line of
// the game rules, the players or the AI.
//
// bgf::UI<T> asks for four things:
//   display_message(text)        -> show a line of text to the player
//   display_board_matrix(matrix) -> draw the board
//   setup_players()              -> build the two players
//   get_human_move(player)       -> ask a human for a move
//
// The first three are a direct fit for a window. The fourth is not: a Qt window
// never blocks waiting for a click, it reacts to one. BoardGame_Framework.h
// already covers that case ("Supports both Console loops (run) and GUI button
// clicks (submit_move + step_ai)"), so the window hands the clicked cell to
// bgf::GameEngine::submit_move() and get_human_move() is never used.

#include "BoardGame_Framework.h"

#include <QString>

#include <array>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

/**
 * @brief The display side of a Qt game window.
 *
 * QtGameUI<T> converts the board to plain text and hands it to whatever widget
 * implements this interface, so the UI adapter stays free of QWidget details and
 * needs no Q_OBJECT (which keeps it usable as a template).
 */
class QtBoardSink
{
public:
    virtual ~QtBoardSink() = default;

    /** @brief Show `cells[row][col]`; an empty string means an empty square. */
    virtual void showBoard(const std::vector<std::vector<QString>>& cells) = 0;

    /** @brief Append one line of text to the game's message area. */
    virtual void showMessage(const QString& text) = 0;
};

/**
 * @brief Is this cell empty on the board?
 *
 * Character boards use ' ' for an empty square (that is what every game in this
 * project passes as BLANK); the numerical board uses 0.
 */
template <typename T>
constexpr bool isBlankCell(T value)
{
    return value == T{};
}

template <>
constexpr bool isBlankCell<char>(char value)
{
    return value == ' ';
}

/**
 * @brief The text a grid square shows for one board cell; empty for a blank cell.
 */
template <typename T>
QString cellText(const T& value);

template <>
inline QString cellText<char>(const char& value)
{
    if (isBlankCell<char>(value)) {
        return QString();
    }
    // QString::fromLatin1 is used instead of a QChar constructor so this compiles
    // unchanged on every Qt 6 release.
    const char buffer[2] = { value, '\0' };
    return QString::fromLatin1(buffer, 1);
}

template <>
inline QString cellText<int>(const int& value)
{
    if (isBlankCell<int>(value)) {
        return QString();
    }
    return QString::number(value);
}

template <typename T>
class QtGameUI : public bgf::UI<T>
{
public:
    using PlayerArray = std::array<std::shared_ptr<bgf::Player<T>>, 2>;
    using PlayerFactory = std::function<PlayerArray()>;

    explicit QtGameUI(QtBoardSink* sink = nullptr)
        : sink(sink)
    {
    }

    void setSink(QtBoardSink* newSink) { sink = newSink; }

    /**
     * @brief Who the two players are, decided before the game starts.
     *
     * The console asks for this with prompts inside setup_players(); a window
     * asks first, in a small dialog, and stores the answer here.
     */
    void setPlayerFactory(PlayerFactory factory) { makePlayers = std::move(factory); }

    // --- bgf::UI<T> -----------------------------------------------------------

    void display_message(const std::string& message) override
    {
        if (sink) {
            sink->showMessage(QString::fromStdString(message));
        }
    }

    void display_board_matrix(const std::vector<std::vector<T>>& matrix) const override
    {
        std::vector<std::vector<QString>> cells;
        cells.reserve(matrix.size());
        for (const std::vector<T>& row : matrix) {
            std::vector<QString> converted;
            converted.reserve(row.size());
            for (const T& cell : row) {
                converted.push_back(cellText<T>(cell));
            }
            cells.push_back(std::move(converted));
        }
        if (sink) {
            sink->showBoard(cells);
        }
    }

    PlayerArray setup_players() override
    {
        if (makePlayers) {
            return makePlayers();
        }
        return PlayerArray{};
    }

    std::optional<bgf::Move<T>> get_human_move(const bgf::Player<T>& player) override
    {
        // Never called by the window: a click goes straight to
        // bgf::GameEngine::submit_move(), which is the framework's own GUI path.
        // Returning "no move" is the honest answer instead of reading stdin from
        // a windowed app.
        (void)player;
        return std::nullopt;
    }

private:
    QtBoardSink* sink = nullptr;
    PlayerFactory makePlayers;
};
