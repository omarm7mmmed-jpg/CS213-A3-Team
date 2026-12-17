// Entry point of the Qt GUI build. The console application keeps its own
// main.cpp; this file is only compiled into the CS213_A3_Qt target.

#include "GameWindow.h"

#include <QApplication>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("CS213 Board Games"));

    GameWindow window;
    window.show();

    return app.exec();
}
