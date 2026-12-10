#pragma once
#include <QObject>
#include <QPair>
#include <QString>
#include <QVector>
#include <vlc/vlc.h>
class MediaController final : public QObject {
    Q_OBJECT
public:
    explicit MediaController(QObject *parent = nullptr);
    ~MediaController() override;
    bool isReady() const noexcept { return m_player != nullptr; }
    void setVideoWindow(quintptr nativeWindowId);
    bool open(const QString &location);
    void play(); void pause(); void stop(); void setVolume(int volume);
    void seek(qint64 milliseconds);
    qint64 duration() const; qint64 currentTime() const; bool isPlaying() const;
    QVector<QPair<int, QString>> audioTracks() const;
    QVector<QPair<int, QString>> subtitleTracks() const;
    QVector<QPair<int, QString>> videoTracks() const;
    void selectAudioTrack(int id); void selectSubtitleTrack(int id); void selectVideoTrack(int id);
    bool loadExternalSubtitle(const QString &path);
    void setPlaybackRate(float rate);
signals:
    void playbackError(const QString &message);
private:
    libvlc_instance_t *m_instance = nullptr;
    libvlc_media_player_t *m_player = nullptr;
};