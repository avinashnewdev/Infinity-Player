#pragma once
#include <QMainWindow>
#include <QList>
#include <QStringList>
#include <QVector>
#include <QPair>
#include <QByteArray>
#include <QUrl>
#include <functional>
#include "LibraryStore.h"
class QLabel; class QWidget; class QDialog; class QResizeEvent; class QCloseEvent; class QSlider; class QComboBox; class QTimer; class QListWidget; class QDockWidget; class QEvent;
class MediaController; class QStackedWidget; class QNetworkAccessManager; class QPushButton; class QProcess;
class MainWindow final:public QMainWindow{
 Q_OBJECT
public: explicit MainWindow(QWidget *parent=nullptr);void openFile(const QString &path);
protected:void resizeEvent(QResizeEvent *event)override;void closeEvent(QCloseEvent *event)override;
private:void chooseFile();void addFolderToLibrary();void openMiniPlayer();void toggleFullscreen();void showFullscreenControls();void hideFullscreenControls();bool eventFilter(QObject *watched,QEvent *event) override;void openNetworkUrl();void scheduleNetworkReconnect(const QString &message);void clearPlaylist();void chooseSubtitle();void openEqualizer();void applyMusicPreset(const QString &name);void playDailyMix();void continueLastPlayback();void savePlaybackResume(bool force=false);void applyNativeTheme();void refreshPlaybackUi();void refreshTrackMenus();void addPlaylistFiles();void removePlaylistItem();void loadPlaylist();void savePlaylist();void playPlaylistRow(int row);void playNextPlaylistItem();void playPreviousPlaylistItem();void applyVideoZoom(int value);void exportPlaylist();void saveQueueAsNamedPlaylist();void exportNamedPlaylist(const QString &name,bool video);void showSavedPlaylistManager();void loadNamedPlaylist(const QString &name,bool video);void showLibraryManager();void importM3uText(const QByteArray &data,const QUrl &baseUrl,const QString &sourceLabel);void importM3uUrl(const QString &url);void importXmltvEpg();void addPlaylistEntry(const QString &path,const QString &title=QString(),const QString &group=QString(),const QString &logo=QString(),const QString &tvgId=QString());void showNowPlaying();void loadNowPlayingMetadata(const QString &location);void refreshSynchronizedLyrics();void resolveYouTubeUrl(const QString &url);void resolveYouTubePlaylist(const QString &url);void fetchYouTubeSubtitles(const QString &url);
 QStackedWidget *m_pages=nullptr;QNetworkAccessManager *m_network=nullptr;QDockWidget *m_navigationDock=nullptr;QTimer *m_fullscreenHideTimer=nullptr;QList<QWidget*> m_fullscreenControls;bool m_navigationWasVisible=false,m_playlistWasVisible=false,m_fullscreenControlsHidden=false,m_cursorHidden=false;QProcess *m_ytdlpProcess=nullptr;QListWidget *m_navigation=nullptr;QString m_pendingYouTubeUrl,m_pendingYouTubeAudioUrl;int m_youtubeMaxHeight=0;bool m_youtubeCaptionsEnabled=false;QVector<std::function<void()>> m_pageRefreshers;QWidget *m_videoSurface=nullptr;QWidget *m_miniVideoSurface=nullptr;QDialog *m_miniPlayer=nullptr;QLabel *m_status=nullptr;QLabel *m_artworkLabel=nullptr;QLabel *m_lyricsLabel=nullptr;QTimer *m_lyricsTimer=nullptr;QVector<QPair<qint64,QString>> m_lyricsLines;QLabel *m_timeLabel=nullptr;QSlider *m_seek=nullptr;QLabel *m_bottomTitle=nullptr;QLabel *m_bottomTime=nullptr;QSlider *m_bottomSeek=nullptr;bool m_bottomSeeking=false;
 QComboBox *m_audioTracks=nullptr;QComboBox *m_subtitleTracks=nullptr;QComboBox *m_videoTracks=nullptr;QComboBox *m_speed=nullptr;
 QTimer *m_refreshTimer=nullptr;QTimer *m_sleepTimer=nullptr;QTimer *m_reconnectTimer=nullptr;int m_reconnectAttempts=0;bool m_reconnectSuppressed=false;MediaController *m_media=nullptr;QListWidget *m_playlist=nullptr;QPushButton *m_favouriteButton=nullptr;QPushButton *m_continueButton=nullptr;QDockWidget *m_playlistDock=nullptr;QStringList m_playlistPaths,m_playlistTitles,m_playlistGroups,m_playlistLogos,m_playlistTvgIds;int m_logoRequestsStarted=0;QString m_currentMediaLocation;QString m_currentMediaProfile;LibraryStore m_library;int m_currentPlaylistRow=-1;bool m_userSeeking=false;bool m_repeatPlaylist=false,m_shufflePlaylist=false,m_pendingResumeSeek=false;QString m_pendingResumeLocation; qint64 m_pendingResumePositionMs=0,m_lastResumeSaveMs=0;
};
