#include "MainWindow.h"
#include "MediaController.h"
#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QIcon>
#include <cstdlib>
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    const QString applicationDirectory = QDir::cleanPath(QCoreApplication::applicationDirPath());
    qputenv("QT_PLUGIN_PATH", QDir(applicationDirectory).filePath(QStringLiteral("plugins")).toUtf8());
    qputenv("VLC_PLUGIN_PATH", QDir(applicationDirectory).filePath(QStringLiteral("vlc-plugins")).toUtf8());
    QApplication::setApplicationName(QStringLiteral("Infinity Player"));
    QApplication::setOrganizationName(QStringLiteral("Avinash Jadhav"));
    app.setWindowIcon(QIcon(QStringLiteral(":/icons/infinity-player-logo.svg")));
    if (argc > 1 && QString::fromLocal8Bit(argv[1]) == QStringLiteral("--startup-check")) {
        const QString marker = QDir::current().filePath(QStringLiteral("startup-check.txt"));
        QFile stage(marker);
        if (stage.open(QIODevice::WriteOnly | QIODevice::Text)) {
            stage.write("application-created\n");
            stage.close();
        }
        MediaController media;
        if (stage.open(QIODevice::Append | QIODevice::Text))
            stage.write(media.isReady() ? "libvlc-ready\n" : "libvlc-failed\n");
        return media.isReady() ? 0 : 2;
    }
    if (argc > 1 && QString::fromLocal8Bit(argv[1]) == QStringLiteral("--main-check")) {
        const QString beforeMarker = QDir::current().filePath(QStringLiteral("main-check-before.txt"));
        QFile before(beforeMarker);
        if (before.open(QIODevice::WriteOnly | QIODevice::Text)) {
            before.write("before-main-window\n");
            before.close();
        }
        MainWindow window;
        const QString marker = QDir::current().filePath(QStringLiteral("main-check.txt"));
        QFile stage(marker);
        if (stage.open(QIODevice::WriteOnly | QIODevice::Text)) {
            stage.write("main-window-constructed\n");
            stage.close();
        }
        std::_Exit(0);
    }
    MainWindow window;
    window.show();
    if (argc > 1) window.openFile(QString::fromLocal8Bit(argv[1]));
    return app.exec();
}
