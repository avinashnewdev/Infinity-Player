#include "MediaController.h"
#include <QFileInfo>
#include <QUrl>
MediaController::MediaController(QObject *parent) : QObject(parent) {
    const char * const args[] = {"--no-video-title-show", "--quiet"};
    m_instance = libvlc_new(2, args);
    if (m_instance) m_player = libvlc_media_player_new(m_instance);
    if (!m_player && m_instance) { libvlc_release(m_instance); m_instance = nullptr; }
}
MediaController::~MediaController() {
    if (m_player) { libvlc_media_player_stop(m_player); libvlc_media_player_release(m_player); }
    if (m_instance) libvlc_release(m_instance);
}
void MediaController::setVideoWindow(quintptr id) {
#ifdef Q_OS_WIN
    if (m_player) libvlc_media_player_set_hwnd(m_player, reinterpret_cast<void *>(id));
#else
    Q_UNUSED(id);
#endif
}
bool MediaController::open(const QString &location) {
    if (!m_player) { emit playbackError(tr("libVLC could not be initialized. Check SDK/runtime installation.")); return false; }
    const QUrl url(location);
    libvlc_media_t *media = nullptr;
    if (url.isValid() && !url.scheme().isEmpty() && url.scheme() != QStringLiteral("file")) {
        const QByteArray encoded = url.toString(QUrl::FullyEncoded).toUtf8();
        media = libvlc_media_new_location(m_instance, encoded.constData());
    } else {
        const QString path = url.isLocalFile() ? url.toLocalFile() : QFileInfo(location).absoluteFilePath();
        const QByteArray encoded = QUrl::fromLocalFile(path).toString(QUrl::FullyEncoded).toUtf8();
        media = libvlc_media_new_location(m_instance, encoded.constData());
    }
    if (!media) { emit playbackError(tr("Selected media could not be opened.")); return false; }
    libvlc_media_player_set_media(m_player, media);
    libvlc_media_release(media);
    if (libvlc_media_player_play(m_player) < 0) { emit playbackError(tr("libVLC failed to start playback.")); return false; }
    return true;
}
void MediaController::play() { if (m_player) libvlc_media_player_play(m_player); }
void MediaController::pause() { if (m_player) libvlc_media_player_set_pause(m_player, 1); }
void MediaController::stop() { if (m_player) libvlc_media_player_stop(m_player); }
void MediaController::setVolume(int volume) { if (m_player) libvlc_audio_set_volume(m_player, qBound(0, volume, 100)); }