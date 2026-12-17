#include "GameSession.h"

#include "Numerical_Game.h"
#include "Infinity_Game.h"
#include "Obstacles_Game.h"
#include "FourInARow_Game.h"
#include "SUS_Game.h"

#include <memory>
#include <string>
#include <vector>

namespace {

/**
 * @brief Create one player of the requested kind.
 *
 * The console asks for the name and the type with prompts, then picks the class
 * with the same three branches. `makeAI` supplies the game's own AI class, so
 * every game keeps using the opponent it was written with.
 */
template <typename T, typename MakeAI>
std::shared_ptr<bgf::Player<T>> makePlayer(const QString& name,
                                           T symbol,
                                           bgf::PlayerType type,
                                           MakeAI makeAI)
{
    const std::string playerName = name.toStdString();
    switch (type) {
    case bgf::PlayerType::AI:
        return makeAI(playerName, symbol);
    case bgf::PlayerType::RANDOM:
        return std::make_shared<bgf::RandomPlayer<T>>(playerName, symbol);
    case bgf::PlayerType::HUMAN:
    default:
        return std::make_shared<bgf::Player<T>>(playerName, symbol, bgf::PlayerType::HUMAN);
    }
}

std::shared_ptr<bgf::Player<char>> makeFourInARowAI(const std::string& name, char symbol)
{
    return std::make_shared<FourInARowAI>(name, symbol);
}

std::shared_ptr<bgf::Player<char>> makeInfinityAI(const std::string& name, char symbol)
{
    return std::make_shared<InfinityAI>(name, symbol);
}

std::shared_ptr<bgf::Player<char>> makeObstaclesAI(const std::string& name, char symbol)
{
    return std::make_shared<ObstaclesAI>(name, symbol);
}

std::shared_ptr<bgf::Player<char>> makeSUSAI(const std::string& name, char symbol)
{
    return std::make_shared<SUSAI>(name, symbol);
}

std::shared_ptr<bgf::Player<int>> makeNumericalAI(const std::string& name, int symbol)
{
    return std::make_shared<NumericalAI>(name, symbol);
}

/** @brief The SUS score, which the console prints at the end of the game. */
QString susScore(const bgf::Board<char>& board)
{
    const SUSBoard* sus = dynamic_cast<const SUSBoard*>(&board);
    if (!sus) {
        return QString();
    }
    return QStringLiteral("S %1 : %2 U").arg(sus->get_score_s()).arg(sus->get_score_u());
}

} // namespace

const std::vector<GameInfo>& allGames()
{
    static const std::vector<GameInfo> games = {
        { GameId::Numerical,
          QStringLiteral("Numerical Tic-Tac-Toe"),
          QStringLiteral("3 x 3 - odd and even numbers, make a line that adds to 15"),
          QStringLiteral("Player 1 (odd numbers)"),
          QStringLiteral("Player 2 (even numbers)"),
          QStringLiteral("Player 1 places the odd numbers 1, 3, 5, 7 and 9, player 2 the even numbers "
                         "2, 4, 6 and 8, each number once. Pick a number, then click an empty square. "
                         "The first line of three that adds up to 15 wins.") },
        { GameId::Infinity,
          QStringLiteral("Infinity Tic-Tac-Toe"),
          QStringLiteral("3 x 3 - each side keeps only its 3 newest marks"),
          QStringLiteral("Player 1 (X)"),
          QStringLiteral("Player 2 (O)"),
          QStringLiteral("Players take turns on a 3 x 3 board. Each side may have only three marks on "
                         "the board: from the fourth move on, that side's oldest mark is removed when a "
                         "new one is placed. Line up three to win.") },
        { GameId::Obstacles,
          QStringLiteral("Obstacles Tic-Tac-Toe"),
          QStringLiteral("6 x 6 - four in a row, and two random blocks after each round"),
          QStringLiteral("Player 1 (X)"),
          QStringLiteral("Player 2 (O)"),
          QStringLiteral("Players take turns on a 6 x 6 board. After every full round two random "
                         "squares are blocked for good. Line up four of your marks in a row, a column "
                         "or a diagonal to win.") },
        { GameId::FourInARow,
          QStringLiteral("Four-in-a-row"),
          QStringLiteral("6 x 7 - drop a piece in a column, four in a row wins"),
          QStringLiteral("Player 1 (X)"),
          QStringLiteral("Player 2 (O)"),
          QStringLiteral("Click a column and your piece falls to the lowest empty square of that "
                         "column. Line up four of your marks in a row, a column or a diagonal to win.") },
        { GameId::SUS,
          QStringLiteral("SUS Game"),
          QStringLiteral("3 x 3 - build S-U-S sequences and score a point for each"),
          QStringLiteral("Player 1 (S)"),
          QStringLiteral("Player 2 (U)"),
          QStringLiteral("Player 1 places S and player 2 places U, until the 3 x 3 board is full. "
                         "Every completed S-U-S line, in a row, a column or a diagonal, scores a point "
                         "for whoever placed the letter that completed it. Most points wins.") }
    };
    return games;
}

const GameInfo& gameInfo(GameId id)
{
    const std::vector<GameInfo>& games = allGames();
    for (const GameInfo& info : games) {
        if (info.id == id) {
            return info;
        }
    }
    return games.front();
}

std::unique_ptr<GameSession> makeGameSession(GameId id,
                                             bgf::PlayerType type1,
                                             bgf::PlayerType type2,
                                             const QString& name1,
                                             const QString& name2,
                                             QtBoardSink* sink)
{
    const GameInfo& info = gameInfo(id);

    switch (id) {
    case GameId::Numerical: {
        auto ui = std::make_shared<QtGameUI<int>>(sink);
        ui->setPlayerFactory([name1, name2, type1, type2]() -> QtGameUI<int>::PlayerArray {
            return { makePlayer<int>(name1, 1, type1, makeNumericalAI),
                     makePlayer<int>(name2, 2, type2, makeNumericalAI) };
        });
        // 3 x 3 board: a click picks a square, not a column.
        return std::make_unique<QtSession<int>>(info,
                                                std::make_shared<NumericalBoard>(),
                                                ui,
                                                false);
    }
    case GameId::Infinity: {
        auto ui = std::make_shared<QtGameUI<char>>(sink);
        ui->setPlayerFactory([name1, name2, type1, type2]() -> QtGameUI<char>::PlayerArray {
            return { makePlayer<char>(name1, 'X', type1, makeInfinityAI),
                     makePlayer<char>(name2, 'O', type2, makeInfinityAI) };
        });
        return std::make_unique<QtSession<char>>(info,
                                                 std::make_shared<InfinityBoard>(),
                                                 ui,
                                                 false);
    }
    case GameId::Obstacles: {
        auto ui = std::make_shared<QtGameUI<char>>(sink);
        ui->setPlayerFactory([name1, name2, type1, type2]() -> QtGameUI<char>::PlayerArray {
            return { makePlayer<char>(name1, 'X', type1, makeObstaclesAI),
                     makePlayer<char>(name2, 'O', type2, makeObstaclesAI) };
        });
        return std::make_unique<QtSession<char>>(info,
                                                 std::make_shared<ObstaclesBoard>(),
                                                 ui,
                                                 false);
    }
    case GameId::FourInARow: {
        auto ui = std::make_shared<QtGameUI<char>>(sink);
        ui->setPlayerFactory([name1, name2, type1, type2]() -> QtGameUI<char>::PlayerArray {
            return { makePlayer<char>(name1, 'X', type1, makeFourInARowAI),
                     makePlayer<char>(name2, 'O', type2, makeFourInARowAI) };
        });
        // 6 x 7 board: a click picks a column and the piece falls.
        return std::make_unique<QtSession<char>>(info,
                                                 std::make_shared<FourInARowBoard>(),
                                                 ui,
                                                 true);
    }
    case GameId::SUS: {
        auto ui = std::make_shared<QtGameUI<char>>(sink);
        ui->setPlayerFactory([name1, name2, type1, type2]() -> QtGameUI<char>::PlayerArray {
            return { makePlayer<char>(name1, 'S', type1, makeSUSAI),
                     makePlayer<char>(name2, 'U', type2, makeSUSAI) };
        });
        return std::make_unique<QtSession<char>>(info,
                                                 std::make_shared<SUSBoard>(),
                                                 ui,
                                                 false,
                                                 susScore);
    }
    }

    return nullptr;
}
