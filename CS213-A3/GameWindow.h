#pragma once

// The window: a start menu for the five games, and a page that draws the board
// as a grid of clickable squares. All game logic stays in the framework and in
// the game classes; this file only turns clicks into moves and moves into pixels.

#include "GameSession.h"
#include "QtGameUI.h"

#include <QWidget>

#include <memory>
#include <vector>

class QComboBox;
class QGridLayout;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QStackedWidget;

class GameWindow : public QWidget, public QtBoardSink
{
    Q_OBJECT

public:
    explicit GameWindow(QWidget* parent = nullptr);

    // --- QtBoardSink: called by QtGameUI<T> when the framework redraws --------
    void showBoard(const std::vector<std::vector<QString>>& cells) override;
    void showMessage(const QString& text) override;

private:
    void buildMenuPage();
    void buildGamePage();

    void startGame(GameId id);   // ask who plays, then start
    void beginSession(GameId id,
                      bgf::PlayerType type1,
                      bgf::PlayerType type2,
                      const QString& name1,
                      const QString& name2);
    void restartCurrentGame();
    void backToMenu();

    void buildGrid(int rows, int cols);
    void clearGrid();
    void fitWindowToBoard();
    void updateBoard(const std::vector<std::vector<QString>>& cells);

    void onCellClicked(int row, int col);
    void advanceTurns();
    void runComputerTurn();
    void refreshStatus();

    QStackedWidget* pages = nullptr;
    QWidget* menuPage = nullptr;
    QWidget* gamePage = nullptr;

    QLabel* gameTitle = nullptr;
    QLabel* statusLabel = nullptr;
    QLabel* scoreLabel = nullptr;
    QLabel* numberLabel = nullptr;
    QComboBox* numberBox = nullptr;
    QPlainTextEdit* log = nullptr;
    QWidget* boardHost = nullptr;
    QGridLayout* boardGrid = nullptr;

    std::vector<QPushButton*> cellButtons;
    int gridRows = 0;
    int gridCols = 0;
    int cellSize = 84;

    std::unique_ptr<GameSession> session;
    bool computerThinking = false;

    // Kept so "Restart" starts the same game with the same two players.
    GameId lastGame = GameId::Numerical;
    bgf::PlayerType lastType1 = bgf::PlayerType::HUMAN;
    bgf::PlayerType lastType2 = bgf::PlayerType::AI;
    QString lastName1;
    QString lastName2;
};
