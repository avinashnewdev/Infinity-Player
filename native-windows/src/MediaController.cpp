#include "MediaController.h"
#include "DiagnosticRedactor.h"
#include <cmath>
#include <QFileInfo>
#include <QUrl>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QMutexLocker>
#include <QStandardPaths>
#include <QSettings>
#include <QTextStream>
#include <cstdarg>
#include <cstdio>
#include <QCoreApplication>

MediaController::MediaController(QObject *parent) : QObject(parent) {
 QSettings decoderSettings;
 const QString legacyDecodeMode=decoderSettings.value(QStringLiteral("video/decodeMode"),QStringLiteral("auto")).toString();
 const bool softwareOnly=decoderSettings.value(QStringLiteral("video/h264DecodeMode"),legacyDecodeMode).toString()==QStringLiteral("software")
     ||decoderSettings.value(QStringLiteral("video/hevcDecodeMode"),legacyDecodeMode).toString()==QStringLiteral("software");
 m_hardwareDecodingEnabled=!softwareOnly;
 const char *hardwareOption=m_hardwareDecodingEnabled?"--hw-dec":"--no-hw-dec";
 const bool preservePitch=decoderSettings.value(QStringLiteral("audio/preservePitch"),true).toBool();
 const char *pitchOption=preservePitch?"--audio-time-stretch":"--no-audio-time-stretch";
 const QString pluginDirectory=QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("vlc-plugins"));
 const QByteArray pluginPathOption=QStringLiteral("--plugin-path=%1").arg(QDir::toNativeSeparators(pluginDirectory)).toUtf8();
 const char * const args[]={"--no-video-title-show","--quiet",hardwareOption,pitchOption,pluginPathOption.constData()};
 m_instance=libvlc_new(5,args);
 if(m_instance){
  const QString logDirectory=QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)+QStringLiteral("/logs");
  QDir().mkpath(logDirectory);m_logPath=logDirectory+QStringLiteral("/libvlc.log");
  QFile logFile(m_logPath);if(!logFile.exists()&&logFile.open(QIODevice::WriteOnly|QIODevice::Text)){logFile.write("Infinity Player private libVLC diagnostics log\n");logFile.close();}
  libvlc_log_set(m_instance,&MediaController::handleLibVlcLog,this);
 }
 if(m_instance)m_player=libvlc_media_player_new(m_instance);
 if(!m_player&&m_instance){libvlc_log_unset(m_instance);libvlc_release(m_instance);m_instance=nullptr;}
 if(m_player){auto *events=libvlc_media_player_event_manager(m_player);libvlc_event_attach(events,libvlc_MediaPlayerPlaying,&MediaController::handlePlayerEvent,this);libvlc_event_attach(events,libvlc_MediaPlayerEndReached,&MediaController::handlePlayerEvent,this);libvlc_event_attach(events,libvlc_MediaPlayerESAdded,&MediaController::handlePlayerEvent,this);libvlc_event_attach(events,libvlc_MediaPlayerESDeleted,&MediaController::handlePlayerEvent,this);libvlc_event_attach(events,libvlc_MediaPlayerEncounteredError,&MediaController::handlePlayerEvent,this);}
 connect(this,&MediaController::playbackStarted,this,&MediaController::reapplyAudioOutputDevice,Qt::QueuedConnection);
 m_equalizer=libvlc_audio_equalizer_new();
 m_equalizerBaseBands.fill(0.0f,10);
 m_subBassBoostDb=qBound(0.0f,QSettings().value(QStringLiteral("audio/subBassBoostDb"),0.0).toFloat(),12.0f);
}
void MediaController::handleLibVlcLog(void *userData,int level,const libvlc_log_t *context,const char *format,va_list args){
 Q_UNUSED(context);if(!userData||level<LIBVLC_WARNING||!format)return;
 auto *self=static_cast<MediaController*>(userData);char buffer[4096]{};va_list copy;va_copy(copy,args);std::vsnprintf(buffer,sizeof(buffer),format,copy);va_end(copy);
 QMutexLocker lock(&self->m_logMutex);QFile file(self->m_logPath);if(!file.open(QIODevice::WriteOnly|QIODevice::Append|QIODevice::Text))return;
 if(file.size()>2*1024*1024){file.close();QFile::remove(self->m_logPath+QStringLiteral(".1"));QFile::rename(self->m_logPath,self->m_logPath+QStringLiteral(".1"));if(!file.open(QIODevice::WriteOnly|QIODevice::Append|QIODevice::Text))return;}
 QString safeMessage=DiagnosticRedactor::redactSensitiveData(QString::fromLocal8Bit(buffer));safeMessage.replace(QLatin1Char('\r'),QLatin1Char(' ')).replace(QLatin1Char('\n'),QLatin1Char(' '));
 QTextStream stream(&file);stream<<QDateTime::currentDateTime().toString(Qt::ISODateWithMs)<<QStringLiteral(" [")<<level<<QStringLiteral("] ")<<safeMessage<<Qt::endl;
}
void MediaController::handlePlayerEvent(const libvlc_event_t *event,void *userData){
 if(!event||!userData)return;
 auto *self=static_cast<MediaController*>(userData);
 if(event->type==libvlc_MediaPlayerPlaying)emit self->playbackStarted();
 else if(event->type==libvlc_MediaPlayerEndReached)emit self->playbackEnded();
 else if(event->type==libvlc_MediaPlayerESAdded||event->type==libvlc_MediaPlayerESDeleted)emit self->tracksChanged();
 else if(event->type==libvlc_MediaPlayerEncounteredError)emit self->playbackError(QObject::tr("libVLC encountered a stream or decoder error. Check the media URL, codec and VLC plugin set."));
}
MediaController::~MediaController(){
 stopAuxiliaryTestAudio();
 if(m_player){auto *events=libvlc_media_player_event_manager(m_player);libvlc_event_detach(events,libvlc_MediaPlayerPlaying,&MediaController::handlePlayerEvent,this);libvlc_event_detach(events,libvlc_MediaPlayerEndReached,&MediaController::handlePlayerEvent,this);libvlc_event_detach(events,libvlc_MediaPlayerESAdded,&MediaController::handlePlayerEvent,this);libvlc_event_detach(events,libvlc_MediaPlayerESDeleted,&MediaController::handlePlayerEvent,this);libvlc_event_detach(events,libvlc_MediaPlayerEncounteredError,&MediaController::handlePlayerEvent,this);libvlc_media_player_stop(m_player);libvlc_media_player_release(m_player);}
 if(m_equalizer)libvlc_audio_equalizer_release(m_equalizer);
 if(m_instance){libvlc_log_unset(m_instance);libvlc_release(m_instance);}
}
void MediaController::setVideoWindow(quintptr id){
#ifdef Q_OS_WIN
 if(m_player)libvlc_media_player_set_hwnd(m_player,reinterpret_cast<void*>(id));
#else
 Q_UNUSED(id);
#endif
}
bool MediaController::open(const QString &location,const QString &httpReferer,const QString &audioSlave){
 if(!m_player){emit playbackError(tr("libVLC could not be initialized. Check SDK/runtime installation."));return false;}
 stopAuxiliaryTestAudio();
 libvlc_media_t *media=nullptr;const QFileInfo localInfo(location);
 const bool windowsDrivePath=location.size()>=3&&location.at(1)==QLatin1Char(':')&&(location.at(2)==QLatin1Char('/')||location.at(2)==QLatin1Char('\\'));
 const QUrl url(location);
 if(!windowsDrivePath&&!localInfo.exists()&&url.isValid()&&!url.scheme().isEmpty()&&url.scheme()!=QStringLiteral("file")){
  const QByteArray encoded=url.toString(QUrl::FullyEncoded).toUtf8();media=libvlc_media_new_location(m_instance,encoded.constData());
 }else{
  const QString path=url.isLocalFile()?url.toLocalFile():localInfo.absoluteFilePath();
  const QByteArray encoded=QUrl::fromLocalFile(path).toString(QUrl::FullyEncoded).toUtf8();media=libvlc_media_new_location(m_instance,encoded.constData());
 }
 if(!media){emit playbackError(tr("Selected media could not be opened."));return false;}
 if(!localInfo.exists()&&!url.isLocalFile()){const QByteArray networkCache=QStringLiteral(":network-caching=%1").arg(m_networkCachingMs).toUtf8();const QByteArray liveCache=QStringLiteral(":live-caching=%1").arg(m_networkCachingMs).toUtf8();libvlc_media_add_option(media,networkCache.constData());libvlc_media_add_option(media,liveCache.constData());}
 if(!httpReferer.isEmpty()){const QByteArray referer=httpReferer.toUtf8();libvlc_media_add_option(media,QStringLiteral(":http-referrer=%1").arg(QString::fromUtf8(referer)).toUtf8().constData());libvlc_media_add_option(media,":http-user-agent=Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 Chrome/131.0.0.0 Safari/537.36");}
 if(!audioSlave.isEmpty()){const QUrl slaveUrl(audioSlave);if(slaveUrl.isValid()&&(slaveUrl.scheme()==QStringLiteral("https")||slaveUrl.scheme()==QStringLiteral("http"))){const QByteArray slaveOption=QStringLiteral(":input-slave=%1").arg(slaveUrl.toString(QUrl::FullyEncoded)).toUtf8();libvlc_media_add_option(media,slaveOption.constData());}}
 if(!m_hardwareDecodingEnabled)libvlc_media_add_option(media,":no-hw-dec");
 if(m_visualizerEnabled){libvlc_media_add_option(media,":audio-visual=visual");libvlc_media_add_option(media,":effect-list=spectrum");}
 m_artworkParseStarted=false;libvlc_media_player_set_media(m_player,media);libvlc_media_release(media);
 if(m_equalizerEnabled&&m_equalizer)libvlc_media_player_set_equalizer(m_player,m_equalizer);
 if(libvlc_media_player_play(m_player)<0){emit playbackError(tr("libVLC failed to start playback."));return false;}
 reapplyAudioOutputDevice();
 return true;
}
bool MediaController::playAuxiliaryTestAudio(const QString &path,int volume){
 stopAuxiliaryTestAudio();
 if(!m_instance||!QFileInfo(path).isFile())return false;
 const QByteArray encoded=QUrl::fromLocalFile(QFileInfo(path).absoluteFilePath()).toString(QUrl::FullyEncoded).toUtf8();
 libvlc_media_t *media=libvlc_media_new_location(m_instance,encoded.constData());
 if(!media)return false;
 libvlc_media_add_option(media,":no-video");
 m_testPlayer=libvlc_media_player_new(m_instance);
 if(!m_testPlayer){libvlc_media_release(media);return false;}
 libvlc_media_player_set_media(m_testPlayer,media);
 libvlc_media_release(media);
 if(m_equalizerEnabled&&m_equalizer)libvlc_media_player_set_equalizer(m_testPlayer,m_equalizer);
 libvlc_audio_set_volume(m_testPlayer,qMin(qBound(0,volume,100),50));
 if(libvlc_media_player_play(m_testPlayer)<0){stopAuxiliaryTestAudio();return false;}
 reapplyAudioOutputDevice();
 return true;
}
void MediaController::stopAuxiliaryTestAudio(){
 if(!m_testPlayer)return;
 libvlc_media_player_stop(m_testPlayer);
 libvlc_media_player_release(m_testPlayer);
 m_testPlayer=nullptr;
}
bool MediaController::auxiliaryTestAudioFinished()const{
 if(!m_testPlayer)return true;
 const libvlc_state_t state=libvlc_media_player_get_state(m_testPlayer);
 return state==libvlc_Ended||state==libvlc_Error;
}
bool MediaController::auxiliaryTestAudioFailed()const{
 return m_testPlayer&&libvlc_media_player_get_state(m_testPlayer)==libvlc_Error;
}
void MediaController::play(){if(m_player)libvlc_media_player_play(m_player);}
void MediaController::pause(){if(m_player)libvlc_media_player_set_pause(m_player,1);}
void MediaController::stop(){if(m_player)libvlc_media_player_stop(m_player);stopAuxiliaryTestAudio();}
void MediaController::setVolume(int volume){const int bounded=qBound(0,volume,100);if(m_player)libvlc_audio_set_volume(m_player,bounded);if(m_testPlayer)libvlc_audio_set_volume(m_testPlayer,qMin(bounded,50));}
void MediaController::seek(qint64 ms){if(m_player&&libvlc_media_player_is_seekable(m_player))libvlc_media_player_set_time(m_player,ms);}
qint64 MediaController::duration()const{return m_player?libvlc_media_player_get_length(m_player):0;}
qint64 MediaController::currentTime()const{return m_player?libvlc_media_player_get_time(m_player):0;}
bool MediaController::isPlaying()const{return m_player&&libvlc_media_player_is_playing(m_player);}
static QVector<QPair<int,QString>> descriptions(libvlc_track_description_t *tracks){
 QVector<QPair<int,QString>> result;for(auto *t=tracks;t;t=t->p_next)result.append(qMakePair(t->i_id,QString::fromUtf8(t->psz_name?t->psz_name:"")));
 if(tracks)libvlc_track_description_list_release(tracks);return result;
}
QVector<QPair<int,QString>> MediaController::audioTracks()const{return m_player?descriptions(libvlc_audio_get_track_description(m_player)):QVector<QPair<int,QString>>{};}
QVector<QPair<int,QString>> MediaController::subtitleTracks()const{return m_player?descriptions(libvlc_video_get_spu_description(m_player)):QVector<QPair<int,QString>>{};}
QVector<QPair<int,QString>> MediaController::videoTracks()const{return m_player?descriptions(libvlc_video_get_track_description(m_player)):QVector<QPair<int,QString>>{};}
int MediaController::currentAudioTrack()const{return m_player?libvlc_audio_get_track(m_player):-1;}
int MediaController::currentSubtitleTrack()const{return m_player?libvlc_video_get_spu(m_player):-1;}
int MediaController::currentVideoTrack()const{return m_player?libvlc_video_get_track(m_player):-1;}
void MediaController::selectAudioTrack(int id){if(m_player)libvlc_audio_set_track(m_player,id);}
void MediaController::selectSubtitleTrack(int id){if(m_player)libvlc_video_set_spu(m_player,id);}
void MediaController::selectVideoTrack(int id){if(m_player)libvlc_video_set_track(m_player,id);}
bool MediaController::loadExternalSubtitle(const QString &path){if(!m_player)return false;const QByteArray p=QFileInfo(path).absoluteFilePath().toUtf8();return libvlc_video_set_subtitle_file(m_player,p.constData())==0;}
void MediaController::setPlaybackRate(float rate){if(m_player)libvlc_media_player_set_rate(m_player,rate);}
void MediaController::setVisualizerEnabled(bool enabled){m_visualizerEnabled=enabled;}
void MediaController::setHardwareDecodingEnabled(bool enabled){m_hardwareDecodingEnabled=enabled;}
void MediaController::setNetworkCaching(int milliseconds){m_networkCachingMs=qBound(1000,milliseconds,15000);}
void MediaController::setVideoScale(float scale){if(m_player)libvlc_video_set_scale(m_player,qBound(0.0f,scale,4.0f));}
void MediaController::setAspectRatio(const QString &ratio){if(!m_player)return;const QByteArray value=ratio.toUtf8();libvlc_video_set_aspect_ratio(m_player,value.isEmpty()?nullptr:value.constData());}
void MediaController::setCropGeometry(const QString &geometry){if(!m_player)return;const QByteArray value=geometry.toUtf8();libvlc_video_set_crop_geometry(m_player,value.isEmpty()?nullptr:value.constData());}
void MediaController::setVideoBrightness(int percent){
 if(!m_player)return;
 const float brightness=qBound(0.2f,static_cast<float>(percent)/100.0f,1.8f);
 libvlc_video_set_adjust_int(m_player,libvlc_adjust_Enable,1);
 libvlc_video_set_adjust_float(m_player,libvlc_adjust_Brightness,brightness);
}
int MediaController::equalizerBandCount()const{return m_equalizer?static_cast<int>(libvlc_audio_equalizer_get_band_count()):0;}
QString MediaController::equalizerBandName(int index){
 static const char *names[]={"60 Hz","170 Hz","310 Hz","600 Hz","1 kHz","3 kHz","6 kHz","12 kHz","14 kHz","16 kHz"};
 return index>=0&&index<10?QString::fromLatin1(names[index]):QString();
}
void MediaController::setEqualizerEnabled(bool enabled){
 m_equalizerEnabled=enabled;
 if(m_player)libvlc_media_player_set_equalizer(m_player,enabled?m_equalizer:nullptr);
 if(m_testPlayer)libvlc_media_player_set_equalizer(m_testPlayer,enabled?m_equalizer:nullptr);
}
bool MediaController::setEqualizerBand(int index,float gainDb){
 if(!m_equalizer||index<0||index>=equalizerBandCount())return false;
 if(m_equalizerBaseBands.size()!=equalizerBandCount())m_equalizerBaseBands.fill(0.0f,equalizerBandCount());
 m_equalizerBaseBands[index]=qBound(-20.0f,gainDb,20.0f);
 const float effectiveGain=index==0?m_equalizerBaseBands[index]+m_subBassBoostDb:m_equalizerBaseBands[index];
 if(libvlc_audio_equalizer_set_amp_at_index(m_equalizer,qBound(-20.0f,effectiveGain,20.0f),static_cast<unsigned>(index))!=0)return false;
 if(m_player&&m_equalizerEnabled)libvlc_media_player_set_equalizer(m_player,m_equalizer);
 if(m_testPlayer&&m_equalizerEnabled)libvlc_media_player_set_equalizer(m_testPlayer,m_equalizer);
 return true;
}
bool MediaController::setEqualizerPreamp(float gainDb){
 if(!m_equalizer||!std::isfinite(gainDb))return false;
 if(libvlc_audio_equalizer_set_preamp(m_equalizer,qBound(-20.0f,gainDb,20.0f))!=0)return false;
 if(m_player&&m_equalizerEnabled)libvlc_media_player_set_equalizer(m_player,m_equalizer);
 if(m_testPlayer&&m_equalizerEnabled)libvlc_media_player_set_equalizer(m_testPlayer,m_equalizer);
 return true;
}
void MediaController::setSubBassBoost(float gainDb){
 m_subBassBoostDb=qBound(0.0f,gainDb,12.0f);
 if(!m_equalizer||equalizerBandCount()<=0)return;
 if(m_equalizerBaseBands.size()!=equalizerBandCount())m_equalizerBaseBands.fill(0.0f,equalizerBandCount());
 const float effectiveGain=qBound(-20.0f,m_equalizerBaseBands[0]+m_subBassBoostDb,20.0f);
 libvlc_audio_equalizer_set_amp_at_index(m_equalizer,effectiveGain,0);
 if(m_player&&m_equalizerEnabled)libvlc_media_player_set_equalizer(m_player,m_equalizer);
 if(m_testPlayer&&m_equalizerEnabled)libvlc_media_player_set_equalizer(m_testPlayer,m_equalizer);
}
float MediaController::equalizerPreamp()const{
 return m_equalizer?libvlc_audio_equalizer_get_preamp(m_equalizer):0.0f;
}
void MediaController::resetEqualizer(){
 if(!m_equalizer)return;
 libvlc_audio_equalizer_set_preamp(m_equalizer,0.0f);
 m_equalizerBaseBands.fill(0.0f,equalizerBandCount());
 for(int i=0;i<equalizerBandCount();++i){
  const float gain=i==0?m_subBassBoostDb:0.0f;
  libvlc_audio_equalizer_set_amp_at_index(m_equalizer,gain,static_cast<unsigned>(i));
 }
 if(m_player&&m_equalizerEnabled)libvlc_media_player_set_equalizer(m_player,m_equalizer);
 if(m_testPlayer&&m_equalizerEnabled)libvlc_media_player_set_equalizer(m_testPlayer,m_equalizer);
}

QString MediaController::embeddedArtworkUrl(){
 if(!m_player)return {};
 libvlc_media_t *media=libvlc_media_player_get_media(m_player);
 if(!media)return {};
 if(!m_artworkParseStarted){
  // Parse local container metadata asynchronously; do not block playback startup.
  const auto parseFlags=static_cast<libvlc_media_parse_flag_t>(libvlc_media_parse_local|libvlc_media_fetch_local);
  m_artworkParseStarted=libvlc_media_parse_with_options(media,parseFlags,1000)==0;
 }
 char *artwork=libvlc_media_get_meta(media,libvlc_meta_ArtworkURL);
 const QString result=artwork?QString::fromUtf8(artwork):QString();
 if(artwork)libvlc_free(artwork);
 libvlc_media_release(media);
 return result;
}

QVector<QPair<QString,QString>> MediaController::audioOutputDevices() const {
 QVector<QPair<QString,QString>> result;
 if(!m_player)return result;
 libvlc_audio_output_device_t *devices=libvlc_audio_output_device_enum(m_player);
 for(auto *device=devices;device;device=device->p_next){
  if(!device->psz_device)continue;
  const QString id=QString::fromUtf8(device->psz_device);
  const QString description=device->psz_description?QString::fromUtf8(device->psz_description):id;
  if(!id.isEmpty())result.append(qMakePair(id,description.isEmpty()?id:description));
 }
 if(devices)libvlc_audio_output_device_list_release(devices);
 return result;
}
bool MediaController::setAudioOutputDevice(const QString &deviceId) {
 if(!m_player)return false;
 m_audioOutputDeviceId=deviceId;
 reapplyAudioOutputDevice();
 return true;
}
void MediaController::reapplyAudioOutputDevice(){
 if(!m_player&&!m_testPlayer)return;
 const QByteArray encoded=m_audioOutputDeviceId.toUtf8();
 const char *deviceId=m_audioOutputDeviceId.isEmpty()?nullptr:encoded.constData();
 if(m_player)libvlc_audio_output_device_set(m_player,nullptr,deviceId);
 if(m_testPlayer)libvlc_audio_output_device_set(m_testPlayer,nullptr,deviceId);
}
