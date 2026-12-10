#pragma once
#include <QMainWindow>
class QLabel;
class QWidget;
class QResizeEvent;
class MediaController;
class MainWindow final : public QMainWindow { Q_OBJECT public: explicit MainWindow(QWidget *parent = nullptr); void openFile(const QString &path); protected: void resizeEvent(QResizeEvent *event) override; private: void chooseFile(); void applyNativeTheme(); QWidget *m_videoSurface = nullptr; QLabel *m_status = nullptr; MediaController *m_media = nullptr; };