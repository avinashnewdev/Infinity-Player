#pragma once
#include <QMainWindow>
class QLabel; class QWidget; class QResizeEvent; class QSlider; class QComboBox; class QTimer;
class MediaController;
class MainWindow final:public QMainWindow{
 Q_OBJECT
public: explicit MainWindow(QWidget *parent=nullptr);void openFile(const QString &path);
protected:void resizeEvent(QResizeEvent *event)override;
private:void chooseFile();void openNetworkUrl();void chooseSubtitle();void openEqualizer();void applyNativeTheme();void refreshPlaybackUi();void refreshTrackMenus();
 QWidget *m_videoSurface=nullptr;QLabel *m_status=nullptr;QLabel *m_timeLabel=nullptr;QSlider *m_seek=nullptr;
 QComboBox *m_audioTracks=nullptr;QComboBox *m_subtitleTracks=nullptr;QComboBox *m_videoTracks=nullptr;QComboBox *m_speed=nullptr;
 QTimer *m_refreshTimer=nullptr;MediaController *m_media=nullptr;bool m_userSeeking=false;
};
