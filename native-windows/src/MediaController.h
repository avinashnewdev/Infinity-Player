#pragma once
#include <QObject>
#include <QString>
#include <vlc/vlc.h>
class MediaController final : public QObject {
    Q_OBJECT
public:
    explicit MediaController(QObject *parent = nullptr);
    ~MediaController() override;
    bool isReady() const noexcept { return m_player != nullptr; }
    void setVideoWindow(quintptr nativeWindowId);
    bool open(const QString &location);
    void play();
    void pause();
    void stop();
    void setVolume(int volume);
signals:
    void playbackError(const QString &message);
private:
    libvlc_instance_t *m_instance = nullptr;
    libvlc_media_player_t *m_player = nullptr;
};