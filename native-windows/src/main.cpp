#include "MainWindow.h"
#include <QApplication>
#include <QIcon>
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Infinity Player"));
    QApplication::setOrganizationName(QStringLiteral("Avinash Jadhav"));
    app.setWindowIcon(QIcon(QStringLiteral(":/icons/infinity-player-logo.svg")));
    MainWindow window;
    window.show();
    if (argc > 1) window.openFile(QString::fromLocal8Bit(argv[1]));
    return app.exec();
}
