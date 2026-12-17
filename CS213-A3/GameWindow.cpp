#include "GameWindow.h"

#include "PlayerSetupDialog.h"

#include <QApplication>
#include <QComboBox>
#include <QCursor>
#include <QDialog>
#include <QFont>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLayoutItem>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStackedWidget>
#include <QTimer>
#include <QVBoxLayout>

GameWindow::GameWindow(QWidget* parent)
    : QWidget(parent)
{
    setWindowTitle(QStringLiteral("FCAI Board Games"));

    pages = new QStackedWidget(this);

    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->addWidget(pages);

    buildMenuPage();
    buildGamePage();

    pages->setCurrentWidget(menuPage);
    resize(620, 760);
}

// ---------------------------------------------------------------------------
// Start menu
// ---------------------------------------------------------------------------

void GameWindow::buildMenuPage()
{
    menuPage = new QWidget(pages);

    auto* layout = new QVBoxLayout(menuPage);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(10);

    auto* title = new QLabel(QStringLiteral("FCAI Board Games"), menuPage);
    QFont titleFont = title->font();
    titleFont.setPointSize(titleFont.pointSize() + 12);
    titleFont.setBold(true);
    title->setFont(titleFont);
    layout->addWidget(title);

    auto* subtitle = new QLabel(QStringLiteral("Pick a game. Next you choose who plays each side."),
                                menuPage);
    subtitle->setWordWrap(true);
    layout->addWidget(subtitle);
    layout->addSpacing(10);

    for (const GameInfo& info : allGames()) {
        auto* button = new QPushButton(info.title + QStringLiteral("\n") + info.oneLine, menuPage);
        button->setMinimumHeight(58);
        button->setCursor(Qt::PointingHandCursor);
        const GameId id = info.id;
        connect(button, &QPushButton::clicked, this, [this, id]() { startGame(id); });
        layout->addWidget(button);
    }

    layout->addStretch(1);

    auto* quitButton = new QPushButton(QStringLiteral("Quit"), menuPage);
    connect(quitButton, &QPushButton::clicked, this, []() { QApplication::quit(); });
    layout->addWidget(quitButton);

    pages->addWidget(menuPage);
}

// ---------------------------------------------------------------------------
// Game page
// ---------------------------------------------------------------------------

void GameWindow::buildGamePage()
{
    gamePage = new QWidget(pages);

    auto* layout = new QVBoxLayout(gamePage);
    layout->setContentsMargins(16, 12, 16, 12);
    layout->setSpacing(8);

    auto* header = new QHBoxLayout();
    auto* menuButton = new QPushButton(QStringLiteral("Menu"), gamePage);
    auto* restartButton = new QPushButton(QStringLiteral("Restart"), gamePage);
    gameTitle = new QLabel(QString(), gamePage);
    QFont titleFont = gameTitle->font();
    titleFont.setBold(true);
    titleFont.setPointSize(titleFont.pointSize() + 2);
    gameTitle->setFont(titleFont);

    header->addWidget(menuButton);
    header->addSpacing(8);
    header->addWidget(gameTitle, 1);
    header->addWidget(restartButton);
    layout->addLayout(header);

    connect(menuButton, &QPushButton::clicked, this, &GameWindow::backToMenu);
    connect(restartButton, &QPushButton::clicked, this, &GameWindow::restartCurrentGame);

    boardHost = new QWidget(gamePage);
    boardGrid = new QGridLayout(boardHost);
    boardGrid->setContentsMargins(0, 0, 0, 0);
    boardGrid->setSpacing(4);

    auto* boardRow = new QHBoxLayout();
    boardRow->addStretch(1);
    boardRow->addWidget(boardHost);
    boardRow->addStretch(1);
    layout->addLayout(boardRow);

    auto* numberRow = new QHBoxLayout();
    numberLabel = new QLabel(QStringLiteral("Number to place:"), gamePage);
    numberBox = new QComboBox(gamePage);
    numberRow->addStretch(1);
    numberRow->addWidget(numberLabel);
    numberRow->addWidget(numberBox);
    numberRow->addStretch(1);
    layout->addLayout(numberRow);

    statusLabel = new QLabel(QString(), gamePage);
    statusLabel->setWordWrap(true);
    QFont statusFont = statusLabel->font();
    statusFont.setBold(true);
    statusLabel->setFont(statusFont);
    layout->addWidget(statusLabel);

    scoreLabel = new QLabel(QString(), gamePage);
    layout->addWidget(scoreLabel);

    // Everything above stays grouped under the board; the message area sits at
    // the bottom of the window whatever the size of the board.
    layout->addStretch(1);

    log = new QPlainTextEdit(gamePage);
    log->setReadOnly(true);
    log->setMaximumBlockCount(200);
    log->setMaximumHeight(96);
    log->setPlaceholderText(QStringLiteral("Messages from the game appear here."));
    layout->addWidget(log);

    pages->addWidget(gamePage);
}

// ---------------------------------------------------------------------------
// Starting and restarting a game
// ---------------------------------------------------------------------------

void GameWindow::startGame(GameId id)
{
    const GameInfo& info = gameInfo(id);

    PlayerSetupDialog dialog(info, this);
    dialog.setDefaults(id == GameId::Numerical ? QStringLiteral("Odd") : QStringLiteral("Player 1"),
                       id == GameId::Numerical ? QStringLiteral("Even") : QStringLiteral("Player 2"),
                       bgf::PlayerType::HUMAN,
                       bgf::PlayerType::AI);

    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    beginSession(id, dialog.type1(), dialog.type2(), dialog.name1(), dialog.name2());
}

void GameWindow::restartCurrentGame()
{
    beginSession(lastGame, lastType1, lastType2, lastName1, lastName2);
}

void GameWindow::beginSession(GameId id,
                              bgf::PlayerType type1,
                              bgf::PlayerType type2,
                              const QString& name1,
                              const QString& name2)
{
    computerThinking = false;
    session = makeGameSession(id, type1, type2, name1, name2, this);
    if (!session) {
        return;
    }

    lastGame = id;
    lastType1 = type1;
    lastType2 = type2;
    lastName1 = name1;
    lastName2 = name2;

    gameTitle->setText(gameInfo(id).title);
    statusLabel->clear();
    scoreLabel->clear();
    log->clear();

    buildGrid(session->rows(), session->cols());
    fitWindowToBoard();

    const bool needsNumber = session->needsNumber();
    numberLabel->setVisible(needsNumber);
    numberBox->setVisible(needsNumber);
    numberBox->clear();

    pages->setCurrentWidget(gamePage);

    if (!session->begin()) {
        statusLabel->setText(QStringLiteral("The game could not start: no players were created."));
        return;
    }

    refreshStatus();
    advanceTurns();
}

void GameWindow::backToMenu()
{
    session.reset();
    computerThinking = false;
    pages->setCurrentWidget(menuPage);
}

// ---------------------------------------------------------------------------
// The grid of squares
// ---------------------------------------------------------------------------

void GameWindow::buildGrid(int rows, int cols)
{
    if (rows == gridRows && cols == gridCols && !cellButtons.empty()) {
        return;
    }

    clearGrid();
    gridRows = rows;
    gridCols = cols;

    cellSize = 84;
    if (cols >= 7) {
        cellSize = 54;
    }
    else if (rows >= 6) {
        cellSize = 62;
    }

    QFont cellFont = font();
    cellFont.setPointSize(cellSize / 3);
    cellFont.setBold(true);

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            auto* button = new QPushButton(boardHost);
            button->setFixedSize(cellSize, cellSize);
            button->setFocusPolicy(Qt::NoFocus);
            button->setCursor(Qt::PointingHandCursor);
            button->setFont(cellFont);
            button->setStyleSheet(QStringLiteral(
                "QPushButton { background: #f7f7f7; border: 1px solid #c8c8c8; border-radius: 6px; }"
                "QPushButton:hover { background: #eef3ff; }"));
            connect(button, &QPushButton::clicked, this, [this, r, c]() { onCellClicked(r, c); });
            boardGrid->addWidget(button, r, c);
            cellButtons.push_back(button);
        }
    }
}

void GameWindow::clearGrid()
{
    cellButtons.clear();
    while (QLayoutItem* item = boardGrid->takeAt(0)) {
        QWidget* widget = item->widget();
        if (widget) {
            // Delete now rather than later: a widget taken out of a layout is
            // still a visible child of boardHost until it is destroyed.
            delete widget;
        }
        delete item;
    }
    gridRows = 0;
    gridCols = 0;
}

void GameWindow::fitWindowToBoard()
{
    // One window size that suits the board being played: a 3 x 3 board does not
    // need the same room as a 6 x 7 one. The layout's minimum size still wins if
    // this asks for something too small.
    const int width = qMax(560, gridCols * cellSize + 80);
    const int height = gridRows * cellSize + 250;
    resize(width, height);
}

void GameWindow::showBoard(const std::vector<std::vector<QString>>& cells)
{
    updateBoard(cells);
}

void GameWindow::updateBoard(const std::vector<std::vector<QString>>& cells)
{
    if (cells.empty()) {
        return;
    }

    const int rows = static_cast<int>(cells.size());
    const int cols = static_cast<int>(cells[0].size());
    if (rows != gridRows || cols != gridCols) {
        buildGrid(rows, cols);
    }
    if (static_cast<int>(cellButtons.size()) < rows * cols) {
        return;
    }

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            QPushButton* button = cellButtons[static_cast<std::size_t>(r) * cols + c];
            const QString text = (c < static_cast<int>(cells[r].size())) ? cells[r][c] : QString();
            button->setText(text);

            QString colour = QStringLiteral("#222222");
            if (text == QStringLiteral("X") || text == QStringLiteral("S")) {
                colour = QStringLiteral("#1a56c4");
            }
            else if (text == QStringLiteral("O") || text == QStringLiteral("U")) {
                colour = QStringLiteral("#c62828");
            }
            else if (text == QStringLiteral("#")) {
                colour = QStringLiteral("#555555");
            }
            else if (!text.isEmpty()) {
                // Numerical Tic-Tac-Toe: odd numbers belong to player 1, even to player 2.
                bool isNumber = false;
                const int value = text.toInt(&isNumber);
                if (isNumber) {
                    colour = (value % 2 != 0) ? QStringLiteral("#1a56c4")
                                              : QStringLiteral("#c62828");
                }
            }

            const QString background = text.isEmpty() ? QStringLiteral("#f7f7f7")
                                                      : QStringLiteral("#ffffff");
            button->setStyleSheet(
                QStringLiteral("QPushButton { background: %1; border: 1px solid #c8c8c8;"
                               " border-radius: 6px; color: %2; }"
                               "QPushButton:hover { background: #eef3ff; }")
                    .arg(background, colour));
        }
    }
}

// ---------------------------------------------------------------------------
// Playing a turn
// ---------------------------------------------------------------------------

void GameWindow::onCellClicked(int row, int col)
{
    if (!session || computerThinking) {
        return;
    }

    if (!session->isPlayable(row, col)) {
        if (session->finished()) {
            return;
        }
        if (!session->currentIsHuman()) {
            statusLabel->setText(QStringLiteral("Wait for the computer to finish its move."));
        }
        else {
            statusLabel->setText(QStringLiteral("That square cannot be played. Pick another one."));
        }
        return;
    }

    int number = 0;
    if (session->needsNumber()) {
        if (numberBox->count() == 0) {
            statusLabel->setText(QStringLiteral("There is no number left to place."));
            return;
        }
        number = numberBox->currentData().toInt();
        if (number <= 0) {
            number = numberBox->currentText().toInt();
        }
    }

    if (!session->playHumanMove(row, col, number)) {
        statusLabel->setText(QStringLiteral("The board did not accept that move. Try another square."));
        return;
    }

    refreshStatus();
    advanceTurns();
}

void GameWindow::advanceTurns()
{
    if (!session) {
        return;
    }

    if (session->finished()) {
        computerThinking = false;
        refreshStatus();
        return;
    }

    if (!session->currentIsHuman()) {
        computerThinking = true;
        statusLabel->setText(session->currentPlayerLabel() + QStringLiteral(" is thinking..."));
        // Let the window repaint the move that was just played before the
        // computer starts searching.
        QTimer::singleShot(30, this, &GameWindow::runComputerTurn);
        return;
    }

    computerThinking = false;
    refreshStatus();
}

void GameWindow::runComputerTurn()
{
    if (!session) {
        computerThinking = false;
        return;
    }
    if (session->finished() || session->currentIsHuman()) {
        computerThinking = false;
        refreshStatus();
        return;
    }

    QApplication::setOverrideCursor(Qt::WaitCursor);
    const bool moved = session->playComputerMove();
    QApplication::restoreOverrideCursor();

    if (!moved) {
        computerThinking = false;
        if (!session->finished()) {
            log->appendPlainText(QStringLiteral("The computer has no legal move, so the game stops here."));
            statusLabel->setText(QStringLiteral("No legal move for ") + session->currentPlayerLabel()
                                 + QStringLiteral(". Press Restart to play again."));
        }
        refreshStatus();
        return;
    }

    if (session->finished()) {
        computerThinking = false;
        refreshStatus();
        return;
    }

    if (!session->currentIsHuman()) {
        // Computer against computer: keep going, but let the window redraw between moves.
        QTimer::singleShot(30, this, &GameWindow::runComputerTurn);
        return;
    }

    computerThinking = false;
    refreshStatus();
}

// ---------------------------------------------------------------------------
// Status line, score line and the number picker
// ---------------------------------------------------------------------------

void GameWindow::refreshStatus()
{
    if (!session) {
        return;
    }

    if (session->needsNumber()) {
        const int previous = (numberBox->count() > 0) ? numberBox->currentData().toInt() : 0;
        numberBox->clear();
        for (int number : session->availableNumbers()) {
            numberBox->addItem(QString::number(number), number);
        }
        if (previous > 0) {
            const int index = numberBox->findData(previous);
            if (index >= 0) {
                numberBox->setCurrentIndex(index);
            }
        }
        const bool humanTurn = session->currentIsHuman();
        numberLabel->setVisible(true);
        numberBox->setVisible(true);
        numberBox->setEnabled(humanTurn && numberBox->count() > 0);
    }

    if (session->finished()) {
        statusLabel->setText(session->statusMessage());
    }
    else if (session->currentIsHuman()) {
        statusLabel->setText(QStringLiteral("Your turn: ") + session->currentPlayerLabel());
    }
    else {
        statusLabel->setText(session->currentPlayerLabel() + QStringLiteral(" is thinking..."));
    }

    const QString score = session->scoreText();
    scoreLabel->setText(score);
    scoreLabel->setVisible(!score.isEmpty());
}

void GameWindow::showMessage(const QString& text)
{
    if (text.isEmpty()) {
        return;
    }
    log->appendPlainText(text);
}
