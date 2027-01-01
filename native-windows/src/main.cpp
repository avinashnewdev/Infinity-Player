#include "MainWindow.h"
#include "MediaController.h"
#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QIcon>
#include <QDebug>
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    const QString applicationDirectory = QDir::cleanPath(QCoreApplication::applicationDirPath());
    const QString qtPluginDirectory = QDir(applicationDirectory).filePath(QStringLiteral("plugins"));
    const QString vlcPluginDirectory = QDir(applicationDirectory).filePath(QStringLiteral("vlc-plugins"));
    if (QDir(qtPluginDirectory).exists() || qEnvironmentVariableIsEmpty("QT_PLUGIN_PATH"))
        qputenv("QT_PLUGIN_PATH", qtPluginDirectory.toUtf8());
    if (QDir(vlcPluginDirectory).exists() || qEnvironmentVariableIsEmpty("VLC_PLUGIN_PATH"))
        qputenv("VLC_PLUGIN_PATH", vlcPluginDirectory.toUtf8());
    QApplication::setApplicationName(QStringLiteral("Infinity Player"));
    QApplication::setOrganizationName(QStringLiteral("Avinash Jadhav"));
    app.setWindowIcon(QIcon(QStringLiteral(":/icons/infinity-player-logo.svg")));

    // CI and support use the same app-local runtime paths as a normal launch.
    // This mode exits non-zero unless the packaged libVLC instance and player exist.
    if (argc > 1 && QString::fromLocal8Bit(argv[1]) == QStringLiteral("--self-test-vlc")) {
        MediaController media;
        if (!media.isReady()) {
            qCritical().noquote() << "FAIL: libVLC initialization:" << media.initializationError();
            qCritical().noquote() << "Diagnostics log:" << media.diagnosticsLogPath();
            return 21;
        }
        qInfo().noquote() << "PASS: packaged libVLC instance and media player initialized.";
        qInfo().noquote() << "Diagnostics log:" << media.diagnosticsLogPath();
        return 0;
    }

    MainWindow window;
    window.show();
    if (argc > 1) window.openFile(QString::fromLocal8Bit(argv[1]));
    return app.exec();
}
