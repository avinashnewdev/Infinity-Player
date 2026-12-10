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
void MediaController::seek(qint64 ms) { if (m_player && libvlc_media_player_is_seekable(m_player)) libvlc_media_player_set_time(m_player, ms); }
qint64 MediaController::duration() const { return m_player ? libvlc_media_player_get_length(m_player) : 0; }
qint64 MediaController::currentTime() const { return m_player ? libvlc_media_player_get_time(m_player) : 0; }
bool MediaController::isPlaying() const { return m_player && libvlc_media_player_is_playing(m_player); }
QVector<QPair<int, QString>> MediaController::audioTracks() const {
    QVector<QPair<int, QString>> result;
    if (!m_player) return result;
    libvlc_track_description_t *tracks = libvlc_audio_get_track_description(m_player);
    for (auto *track = tracks; track; track = track->p_next)
        result.append(qMakePair(track->i_id, QString::fromUtf8(track->psz_name ? track->psz_name : "")));
    if (tracks) libvlc_track_description_list_release(tracks);
    return result;
}
QVector<QPair<int, QString>> MediaController::subtitleTracks() const {
    QVector<QPair<int, QString>> result;
    if (!m_player) return result;
    libvlc_track_description_t *tracks = libvlc_video_get_spu_description(m_player);
    for (auto *track = tracks; track; track = track->p_next)
        result.append(qMakePair(track->i_id, QString::fromUtf8(track->psz_name ? track->psz_name : "")));
    if (tracks) libvlc_track_description_list_release(tracks);
    return result;
}
void MediaController::selectAudioTrack(int id) { if (m_player) libvlc_audio_set_track(m_player, id); }
void MediaController::selectSubtitleTrack(int id) { if (m_player) libvlc_video_set_spu(m_player, id); }
