#include "main_window.hpp"

#include <QApplication>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("AdventOfCode"));
    QApplication::setApplicationName(QStringLiteral("AoC 2026"));

    MainWindow window;
    window.show();
    return QApplication::exec();
}
