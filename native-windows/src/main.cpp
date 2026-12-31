#include "MainWindow.h"
#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QIcon>
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    const QString applicationDirectory = QDir::cleanPath(QCoreApplication::applicationDirPath());
    qputenv("QT_PLUGIN_PATH", QDir(applicationDirectory).filePath(QStringLiteral("plugins")).toUtf8());
    qputenv("VLC_PLUGIN_PATH", QDir(applicationDirectory).filePath(QStringLiteral("vlc-plugins")).toUtf8());
    QApplication::setApplicationName(QStringLiteral("Infinity Player"));
    QApplication::setOrganizationName(QStringLiteral("Avinash Jadhav"));
    app.setWindowIcon(QIcon(QStringLiteral(":/icons/infinity-player-logo.svg")));
    MainWindow window;
    window.show();
    if (argc > 1) window.openFile(QString::fromLocal8Bit(argv[1]));
    return app.exec();
}
