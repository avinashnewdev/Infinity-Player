#include "MediaController.h"
#include "DiagnosticRedactor.h"
#include "NativeAudioOutput.h"
#include <cmath>
#include <cstring>
#include <cstdint>
#include <vector>
#include <QMetaObject>
#include <QFileInfo>
#include <QUrl>
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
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
 m_preservePitch=decoderSettings.value(QStringLiteral("audio/preservePitch"),true).toBool();
 const QString applicationDirectory=QCoreApplication::applicationDirPath();
 const QString pluginDirectory=qEnvironmentVariable("VLC_PLUGIN_PATH");
 const QString logDirectory=QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)+QStringLiteral("/logs");
 QDir().mkpath(logDirectory);
 m_logPath=logDirectory+QStringLiteral("/libvlc.log");
 auto appendDiagnostic=[this](const QString &message){
  QFile file(m_logPath);
  if(!file.open(QIODevice::WriteOnly|QIODevice::Append|QIODevice::Text))return;
  const QString line=QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs)+QStringLiteral(" ")+message+QLatin1Char('\n');
  file.write(line.toUtf8());
 };
 QDirIterator pluginIterator(pluginDirectory,QStringList{QStringLiteral("*.dll")},QDir::Files,QDirIterator::Subdirectories);
 int stagedPluginCount=0;while(pluginIterator.hasNext()){pluginIterator.next();++stagedPluginCount;}
 const QString preflight=QStringLiteral("Startup preflight: appDir=%1; libvlc.dll=%2; libvlccore.dll=%3; VLC_PLUGIN_PATH=%4; pluginDirExists=%5; pluginDllCount=%6")
  .arg(QDir::toNativeSeparators(applicationDirectory))
  .arg(QFileInfo(QDir(applicationDirectory).filePath(QStringLiteral("libvlc.dll"))).isFile()?QStringLiteral("present"):QStringLiteral("missing"))
  .arg(QFileInfo(QDir(applicationDirectory).filePath(QStringLiteral("libvlccore.dll"))).isFile()?QStringLiteral("present"):QStringLiteral("missing"))
  .arg(QDir::toNativeSeparators(pluginDirectory))
  .arg(QDir(pluginDirectory).exists()?QStringLiteral("yes"):QStringLiteral("no"))
  .arg(stagedPluginCount);
 appendDiagnostic(preflight);
 const char * const args[]={"--no-video-title-show","--quiet","--reset-plugins-cache"};
 m_instance=libvlc_new(3,args);
 if(!m_instance){
  const char *lastError=libvlc_errmsg();
  m_initializationError=tr("libvlc_new() failed: %1").arg(lastError?QString::fromUtf8(lastError):tr("libVLC returned no diagnostic."));
  appendDiagnostic(QStringLiteral("ERROR: ")+m_initializationError);
 }else{
  libvlc_log_set(m_instance,&MediaController::handleLibVlcLog,this);
  m_player=libvlc_media_player_new(m_instance);
  if(!m_player){
   const char *lastError=libvlc_errmsg();
   m_initializationError=tr("libvlc_media_player_new() failed: %1").arg(lastError?QString::fromUtf8(lastError):tr("libVLC returned no diagnostic."));
   appendDiagnostic(QStringLiteral("ERROR: ")+m_initializationError);
   libvlc_log_unset(m_instance);libvlc_release(m_instance);m_instance=nullptr;
  }
 }
 if(m_player){appendDiagnostic(QStringLiteral("PASS: libVLC instance and media player initialized."));auto *events=libvlc_media_player_event_manager(m_player);libvlc_event_attach(events,libvlc_MediaPlayerPlaying,&MediaController::handlePlayerEvent,this);libvlc_event_attach(events,libvlc_MediaPlayerEndReached,&MediaController::handlePlayerEvent,this);libvlc_event_attach(events,libvlc_MediaPlayerESAdded,&MediaController::handlePlayerEvent,this);libvlc_event_attach(events,libvlc_MediaPlayerESDeleted,&MediaController::handlePlayerEvent,this);libvlc_event_attach(events,libvlc_MediaPlayerEncounteredError,&MediaController::handlePlayerEvent,this);}
 connect(this,&MediaController::playbackStarted,this,&MediaController::reapplyAudioOutputDevice,Qt::QueuedConnection);
 m_equalizer=m_instance?libvlc_audio_equalizer_new():nullptr;
 m_equalizerBaseBands.fill(0.0f,20);
 m_audioOutput=std::make_unique<NativeAudioOutput>();
 if(m_player&&m_audioOutput->start()){
  m_customAudioOutputEnabled=true;
  m_audioDsp.prepare(m_audioOutput->sampleRate(),m_audioOutput->channelCount());
  m_audioOutput->setVolume(80);
  libvlc_audio_set_callbacks(m_player,&MediaController::audioPlayCallback,&MediaController::audioPauseCallback,
                             &MediaController::audioResumeCallback,&MediaController::audioFlushCallback,
                             &MediaController::audioDrainCallback,this);
  libvlc_audio_set_format(m_player,m_audioOutput->vlcSampleFormat(),
                          static_cast<unsigned>(m_audioOutput->sampleRate()),
                          static_cast<unsigned>(m_audioOutput->channelCount()));
 }
 QSettings audioSettings;
 m_subBassBoostDb=qBound(0.0f,audioSettings.value(QStringLiteral("audio/subBassBoostDb"),0.0).toFloat(),12.0f);
 m_stereoBalance=qBound(-1.0f,audioSettings.value(QStringLiteral("audio/stereoBalance"),0.0).toFloat(),1.0f);
 m_audioDsp.setStereoBalance(m_stereoBalance);
 if(m_customAudioOutputEnabled){
  const int anchors[10]={2,4,6,7,8,10,12,16,17,18};
  if(!audioSettings.contains(QStringLiteral("audio/eq/19"))){
   QVector<float> legacy(10,0.0f);
   for(int i=0;i<10;++i)legacy[i]=qBound(-20.0f,audioSettings.value(QString("audio/eq/%1").arg(i),0).toFloat(),20.0f);
   for(int i=0;i<20;++i){
    int upper=0;while(upper<9&&anchors[upper]<i)++upper;
    float value=legacy.first();
    if(i>anchors[9])value=legacy.last();
    else if(upper>0){
     const int left=upper-1;
     const float position=static_cast<float>(i-anchors[left])/qMax(1,anchors[upper]-anchors[left]);
     value=legacy[left]+(legacy[upper]-legacy[left])*position;
    }
    audioSettings.setValue(QString("audio/eq/%1").arg(i),qBound(-20.0f,value,20.0f));
   }
  }
  for(int i=0;i<20;++i){
   const float gain=qBound(-20.0f,audioSettings.value(QString("audio/eq/%1").arg(i),0).toFloat(),20.0f);
   m_equalizerBaseBands[i]=gain;
   m_audioDsp.setBandGain(static_cast<std::size_t>(i),gain);
  }
  m_audioDsp.setBandGain(2,qBound(-20.0f,m_equalizerBaseBands[2]+m_subBassBoostDb,20.0f));
  m_audioDsp.setPreamp(audioSettings.value(QStringLiteral("audio/eqPreamp"),0.0f).toFloat());
  m_equalizerEnabled=audioSettings.value(QStringLiteral("audio/equalizerEnabled"),false).toBool();
  m_audioDsp.setEnabled(m_equalizerEnabled);
  m_audioOutput->setVolume(qBound(0,audioSettings.value(QStringLiteral("audio/volume"),80).toInt(),100));
 }
}
void MediaController::audioPlayCallback(void *userData,const void *samples,unsigned count,int64_t pts){
 Q_UNUSED(pts);
 auto *self=static_cast<MediaController*>(userData);
 if(!self||!self->m_audioOutput||!self->m_customAudioOutputEnabled||!samples||count==0)return;
 const int channels=self->m_audioOutput->channelCount();
 const std::size_t sampleCount=static_cast<std::size_t>(count)*static_cast<std::size_t>(channels);
 std::vector<float> pcm(sampleCount);
 if(std::strcmp(self->m_audioOutput->vlcSampleFormat(),"FL32")==0){
  std::memcpy(pcm.data(),samples,sampleCount*sizeof(float));
 }else{
  const auto *input=static_cast<const std::int16_t*>(samples);
  for(std::size_t i=0;i<sampleCount;++i)pcm[i]=static_cast<float>(input[i])/32768.0f;
 }
 AudioDspProcessor::Spectrum spectrum{};
 bool spectrumReady=false;
 self->m_audioDsp.process(pcm.data(),count,channels,self->m_visualizerEnabled,&spectrum,&spectrumReady);
 self->m_audioOutput->writeFloatSamples(pcm.data(),count);
 if(spectrumReady&&self->m_visualizerEnabled){
  QVector<float> levels;levels.reserve(static_cast<qsizetype>(spectrum.size()));
  for(float level:spectrum)levels.append(level);
  emit self->spectrumFrameReady(levels);
 }
}
void MediaController::audioPauseCallback(void *userData,int64_t pts){
 Q_UNUSED(pts);auto *self=static_cast<MediaController*>(userData);
 if(self&&self->m_audioOutput)self->m_audioOutput->suspend();
}
void MediaController::audioResumeCallback(void *userData,int64_t pts){
 Q_UNUSED(pts);auto *self=static_cast<MediaController*>(userData);
 if(self&&self->m_audioOutput)self->m_audioOutput->resume();
}
void MediaController::audioFlushCallback(void *userData,int64_t pts){
 Q_UNUSED(pts);auto *self=static_cast<MediaController*>(userData);
 if(self&&self->m_audioOutput)self->m_audioOutput->flush();
}
void MediaController::audioDrainCallback(void *userData){
 Q_UNUSED(userData);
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
 if(!m_player){
  QString message=m_initializationError.isEmpty()?tr("libVLC could not be initialized. Check the packaged runtime and VLC plugin folder."):m_initializationError;
  if(!m_logPath.isEmpty())message+=tr("\nDiagnostics log: %1").arg(m_logPath);
  emit playbackError(message);return false;
 }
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
 if(!m_hardwareDecodingEnabled)libvlc_media_add_option(media,":avcodec-hw=none");
 libvlc_media_add_option(media,m_preservePitch?":audio-time-stretch":":no-audio-time-stretch");
 if(m_visualizerEnabled&&!m_customAudioOutputEnabled){libvlc_media_add_option(media,":audio-visual=visual");libvlc_media_add_option(media,":effect-list=spectrum");}
 m_artworkParseStarted=false;libvlc_media_player_set_media(m_player,media);libvlc_media_release(media);
 if(m_equalizerEnabled&&m_equalizer&&!m_customAudioOutputEnabled)libvlc_media_player_set_equalizer(m_player,m_equalizer);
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
 libvlc_media_add_option(media,m_preservePitch?":audio-time-stretch":":no-audio-time-stretch");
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
void MediaController::setVolume(int volume){
 const int bounded=qBound(0,volume,100);
 if(m_customAudioOutputEnabled&&m_audioOutput)m_audioOutput->setVolume(bounded);
 else if(m_player)libvlc_audio_set_volume(m_player,bounded);
 if(m_testPlayer)libvlc_audio_set_volume(m_testPlayer,qMin(bounded,50));
}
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
void MediaController::setVisualizerEnabled(bool enabled){
 m_visualizerEnabled=enabled;
 if(!enabled)emit spectrumFrameReady(QVector<float>(static_cast<qsizetype>(AudioDspProcessor::SpectrumCount),0.0f));
}
void MediaController::setStereoBalance(float balance){
 if(!std::isfinite(balance))return;
 m_stereoBalance=qBound(-1.0f,balance,1.0f);
 if(m_customAudioOutputEnabled)m_audioDsp.setStereoBalance(m_stereoBalance);
}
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
int MediaController::equalizerBandCount()const{
 if(m_customAudioOutputEnabled)return static_cast<int>(AudioDspProcessor::BandCount);
 return m_equalizer?static_cast<int>(libvlc_audio_equalizer_get_band_count()):0;
}
QString MediaController::equalizerBandName(int index)const{
 static const char *nativeNames[]={"20 Hz","31.5 Hz","50 Hz","80 Hz","125 Hz","200 Hz","315 Hz","500 Hz","800 Hz","1.25 kHz","2 kHz","3.15 kHz","5 kHz","6.3 kHz","8 kHz","10 kHz","12.5 kHz","16 kHz","18 kHz","20 kHz"};
 static const char *vlcNames[]={"60 Hz","170 Hz","310 Hz","600 Hz","1 kHz","3 kHz","6 kHz","12 kHz","14 kHz","16 kHz"};
 if(index<0)return {};
 if(m_customAudioOutputEnabled)return index<20?QString::fromLatin1(nativeNames[index]):QString();
 return index<10?QString::fromLatin1(vlcNames[index]):QString();
}
void MediaController::setEqualizerEnabled(bool enabled){
 m_equalizerEnabled=enabled;
 if(m_customAudioOutputEnabled)m_audioDsp.setEnabled(enabled);
 if(m_player&&!m_customAudioOutputEnabled)libvlc_media_player_set_equalizer(m_player,enabled?m_equalizer:nullptr);
 if(m_testPlayer)libvlc_media_player_set_equalizer(m_testPlayer,enabled?m_equalizer:nullptr);
}
bool MediaController::setEqualizerBand(int index,float gainDb){
 if(index<0||index>=equalizerBandCount())return false;
 if(m_equalizerBaseBands.size()!=20)m_equalizerBaseBands.fill(0.0f,20);
 const float bounded=qBound(-20.0f,gainDb,20.0f);
 m_equalizerBaseBands[index]=bounded;
 if(m_customAudioOutputEnabled){
  const float effectiveGain=index==2?bounded+m_subBassBoostDb:bounded;
  if(!m_audioDsp.setBandGain(static_cast<std::size_t>(index),effectiveGain))return false;
  // Keep the auxiliary Live Wave Test on the legacy VLC output approximately aligned.
  if(m_equalizer){
   static const int legacyToNative[10]={2,4,6,7,8,10,12,16,17,18};
   for(int legacy=0;legacy<10;++legacy){
    const int nativeIndex=legacyToNative[legacy];
    float gain=m_equalizerBaseBands.value(nativeIndex,0.0f);
    if(nativeIndex==2)gain+=m_subBassBoostDb;
    libvlc_audio_equalizer_set_amp_at_index(m_equalizer,qBound(-20.0f,gain,20.0f),static_cast<unsigned>(legacy));
   }
   if(m_testPlayer&&m_equalizerEnabled)libvlc_media_player_set_equalizer(m_testPlayer,m_equalizer);
  }
  return true;
 }
 if(!m_equalizer||index>=equalizerBandCount())return false;
 const float effectiveGain=index==0?bounded+m_subBassBoostDb:bounded;
 if(libvlc_audio_equalizer_set_amp_at_index(m_equalizer,qBound(-20.0f,effectiveGain,20.0f),static_cast<unsigned>(index))!=0)return false;
 if(m_player&&m_equalizerEnabled)libvlc_media_player_set_equalizer(m_player,m_equalizer);
 if(m_testPlayer&&m_equalizerEnabled)libvlc_media_player_set_equalizer(m_testPlayer,m_equalizer);
 return true;
}
bool MediaController::setEqualizerPreamp(float gainDb){
 if(!std::isfinite(gainDb))return false;
 const float bounded=qBound(-20.0f,gainDb,20.0f);
 if(m_customAudioOutputEnabled)m_audioDsp.setPreamp(bounded);
 if(m_equalizer&&libvlc_audio_equalizer_set_preamp(m_equalizer,bounded)!=0)return false;
 if(m_player&&m_equalizerEnabled&&!m_customAudioOutputEnabled)libvlc_media_player_set_equalizer(m_player,m_equalizer);
 if(m_testPlayer&&m_equalizerEnabled)libvlc_media_player_set_equalizer(m_testPlayer,m_equalizer);
 return true;
}
void MediaController::setSubBassBoost(float gainDb){
 m_subBassBoostDb=qBound(0.0f,gainDb,12.0f);
 if(m_customAudioOutputEnabled){
  const float base=m_equalizerBaseBands.value(2,0.0f);
  m_audioDsp.setBandGain(2,qBound(-20.0f,base+m_subBassBoostDb,20.0f));
  if(m_equalizer){
   libvlc_audio_equalizer_set_amp_at_index(m_equalizer,qBound(-20.0f,base+m_subBassBoostDb,20.0f),0);
   if(m_testPlayer&&m_equalizerEnabled)libvlc_media_player_set_equalizer(m_testPlayer,m_equalizer);
  }
  return;
 }
 if(!m_equalizer||equalizerBandCount()<=0)return;
 const float effectiveGain=qBound(-20.0f,m_equalizerBaseBands.value(0,0.0f)+m_subBassBoostDb,20.0f);
 libvlc_audio_equalizer_set_amp_at_index(m_equalizer,effectiveGain,0);
 if(m_player&&m_equalizerEnabled)libvlc_media_player_set_equalizer(m_player,m_equalizer);
 if(m_testPlayer&&m_equalizerEnabled)libvlc_media_player_set_equalizer(m_testPlayer,m_equalizer);
}
float MediaController::equalizerPreamp()const{
 if(m_customAudioOutputEnabled)return m_audioDsp.preamp();
 return m_equalizer?libvlc_audio_equalizer_get_preamp(m_equalizer):0.0f;
}
void MediaController::resetEqualizer(){
 if(m_customAudioOutputEnabled){
  m_audioDsp.reset();
  m_equalizerBaseBands.fill(0.0f,20);
  m_audioDsp.setBandGain(2,m_subBassBoostDb);
 }else{
  m_equalizerBaseBands.fill(0.0f,20);
 }
 if(!m_equalizer)return;
 libvlc_audio_equalizer_set_preamp(m_equalizer,0.0f);
 for(int i=0;i<10;++i){
  float gain=0.0f;
  if(m_customAudioOutputEnabled){
   static const int legacyToNative[10]={2,4,6,7,8,10,12,16,17,18};
   gain=m_equalizerBaseBands.value(legacyToNative[i],0.0f);
   if(legacyToNative[i]==2)gain+=m_subBassBoostDb;
  }else if(i==0)gain=m_subBassBoostDb;
  libvlc_audio_equalizer_set_amp_at_index(m_equalizer,qBound(-20.0f,gain,20.0f),static_cast<unsigned>(i));
 }
 if(m_player&&m_equalizerEnabled&&!m_customAudioOutputEnabled)libvlc_media_player_set_equalizer(m_player,m_equalizer);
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
 if(m_customAudioOutputEnabled&&m_audioOutput)return m_audioOutput->devices();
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
 if(m_customAudioOutputEnabled&&m_audioOutput){
  if(!m_audioOutput->setDevice(deviceId))return false;
  m_audioOutputDeviceId=m_audioOutput->selectedDeviceId();
  return true;
 }
 m_audioOutputDeviceId=deviceId;
 reapplyAudioOutputDevice();
 return true;
}
void MediaController::reapplyAudioOutputDevice(){
 if(m_customAudioOutputEnabled&&m_audioOutput){
  m_audioOutput->setDevice(m_audioOutputDeviceId);
  return;
 }
 if(!m_player&&!m_testPlayer)return;
 const QByteArray encoded=m_audioOutputDeviceId.toUtf8();
 const char *deviceId=m_audioOutputDeviceId.isEmpty()?nullptr:encoded.constData();
 if(m_player)libvlc_audio_output_device_set(m_player,nullptr,deviceId);
 if(m_testPlayer)libvlc_audio_output_device_set(m_testPlayer,nullptr,deviceId);
}
