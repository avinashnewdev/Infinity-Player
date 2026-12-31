#pragma once
#include <QObject>
#include <QPair>
#include <QString>
#include <QVector>
#include <QMutex>
#include <cstdarg>
#include <vlc/vlc.h>

class MediaController final : public QObject {
    Q_OBJECT
public:
    explicit MediaController(QObject *parent = nullptr);
    ~MediaController() override;
    bool isReady() const noexcept { return m_player != nullptr; }
    QString diagnosticsLogPath() const { return m_logPath; }
    QString embeddedArtworkUrl();
    QVector<QPair<QString, QString>> audioOutputDevices() const;
    bool setAudioOutputDevice(const QString &deviceId);
    void reapplyAudioOutputDevice();
    void setVideoWindow(quintptr nativeWindowId);
    bool open(const QString &location, const QString &httpReferer = QString(), const QString &audioSlave = QString());
    bool playAuxiliaryTestAudio(const QString &path, int volume);
    void stopAuxiliaryTestAudio();
    bool auxiliaryTestAudioFinished() const;
    bool auxiliaryTestAudioFailed() const;
    void play(); void pause(); void stop(); void setVolume(int volume);
    void seek(qint64 milliseconds);
    qint64 duration() const; qint64 currentTime() const; bool isPlaying() const;
    QVector<QPair<int, QString>> audioTracks() const;
    QVector<QPair<int, QString>> subtitleTracks() const;
    QVector<QPair<int, QString>> videoTracks() const;
    int currentAudioTrack() const;
    int currentSubtitleTrack() const;
    int currentVideoTrack() const;
    void selectAudioTrack(int id); void selectSubtitleTrack(int id); void selectVideoTrack(int id);
    bool loadExternalSubtitle(const QString &path);
    void setPlaybackRate(float rate);
    void setVisualizerEnabled(bool enabled);
    void setHardwareDecodingEnabled(bool enabled);
    void setNetworkCaching(int milliseconds);
    void setVideoScale(float scale);
    void setVideoBrightness(int percent);
    void setSubBassBoost(float gainDb);
    float subBassBoost() const noexcept { return m_subBassBoostDb; }
    void setAspectRatio(const QString &ratio);
    void setCropGeometry(const QString &geometry);
    int equalizerBandCount() const;
    static QString equalizerBandName(int index);
    void setEqualizerEnabled(bool enabled);
    bool setEqualizerBand(int index, float gainDb);
    bool setEqualizerPreamp(float gainDb);
    float equalizerPreamp() const;
    void resetEqualizer();
signals:
    void playbackStarted();
    void playbackEnded();
    void tracksChanged();
    void playbackError(const QString &message);
private:
    static void handlePlayerEvent(const libvlc_event_t *event, void *userData);
    static void handleLibVlcLog(void *userData, int level, const libvlc_log_t *context, const char *format, va_list args);
    libvlc_instance_t *m_instance = nullptr;
    libvlc_media_player_t *m_player = nullptr;
    libvlc_media_player_t *m_testPlayer = nullptr;
    libvlc_equalizer_t *m_equalizer = nullptr;
    QVector<float> m_equalizerBaseBands;
    float m_subBassBoostDb = 0.0f;
    bool m_equalizerEnabled = false;
    bool m_artworkParseStarted = false;
    QString m_audioOutputDeviceId;
    bool m_visualizerEnabled = false;
    bool m_hardwareDecodingEnabled = true;
    bool m_preservePitch = true;
    int m_networkCachingMs = 4000;
    QString m_logPath;
    QMutex m_logMutex;
};
