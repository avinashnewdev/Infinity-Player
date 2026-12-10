#include "MainWindow.h"
#include "MediaController.h"
#include <QComboBox>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QResizeEvent>
#include <QSlider>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>
static QString timeText(qint64 ms){const qint64 s=qMax<qint64>(0,ms/1000);return QStringLiteral("%1:%2").arg(s/60,2,10,QLatin1Char('0')).arg(s%60,2,10,QLatin1Char('0'));}
MainWindow::MainWindow(QWidget *parent):QMainWindow(parent),m_media(new MediaController(this)){
 setWindowTitle(tr("Infinity Player"));resize(1280,800);setMinimumSize(900,600);
 auto *root=new QWidget(this);auto *layout=new QVBoxLayout(root);layout->setContentsMargins(16,16,16,16);layout->setSpacing(10);
 auto *top=new QHBoxLayout;auto *brand=new QLabel(tr("INFINITY PLAYER"),root);brand->setObjectName(QStringLiteral("brand"));top->addWidget(brand);top->addStretch();
 auto *open=new QPushButton(tr("Open media"),root);connect(open,&QPushButton::clicked,this,&MainWindow::chooseFile);top->addWidget(open);
 auto *fullscreen=new QPushButton(tr("Fullscreen"),root);connect(fullscreen,&QPushButton::clicked,this,[this]{isFullScreen()?showNormal():showFullScreen();});top->addWidget(fullscreen);layout->addLayout(top);
 m_videoSurface=new QWidget(root);m_videoSurface->setObjectName(QStringLiteral("videoSurface"));m_videoSurface->setAttribute(Qt::WA_NativeWindow);m_videoSurface->setMinimumHeight(300);layout->addWidget(m_videoSurface,1);
 m_seek=new QSlider(Qt::Horizontal,root);m_seek->setRange(0,1000);connect(m_seek,&QSlider::sliderPressed,this,[this]{m_userSeeking=true;});
 connect(m_seek,&QSlider::sliderReleased,this,[this]{if(m_media->duration()>0)m_media->seek(m_media->duration()*m_seek->value()/1000);m_userSeeking=false;});layout->addWidget(m_seek);
 auto *controls=new QHBoxLayout;auto *play=new QPushButton(tr("Play"),root);auto *pause=new QPushButton(tr("Pause"),root);auto *stop=new QPushButton(tr("Stop"),root);
 connect(play,&QPushButton::clicked,m_media,&MediaController::play);connect(pause,&QPushButton::clicked,m_media,&MediaController::pause);connect(stop,&QPushButton::clicked,m_media,&MediaController::stop);
 controls->addWidget(play);controls->addWidget(pause);controls->addWidget(stop);m_timeLabel=new QLabel(QStringLiteral("00:00 / 00:00"),root);controls->addWidget(m_timeLabel);controls->addStretch();
 controls->addWidget(new QLabel(tr("Video"),root));m_videoTracks=new QComboBox(root);m_videoTracks->setMinimumWidth(110);connect(m_videoTracks,qOverload<int>(&QComboBox::activated),this,[this](int i){if(i>=0)m_media->selectVideoTrack(m_videoTracks->itemData(i).toInt());});controls->addWidget(m_videoTracks);
 controls->addWidget(new QLabel(tr("Audio"),root));m_audioTracks=new QComboBox(root);m_audioTracks->setMinimumWidth(110);connect(m_audioTracks,qOverload<int>(&QComboBox::activated),this,[this](int i){if(i>=0)m_media->selectAudioTrack(m_audioTracks->itemData(i).toInt());});controls->addWidget(m_audioTracks);
 controls->addWidget(new QLabel(tr("Subtitles"),root));m_subtitleTracks=new QComboBox(root);m_subtitleTracks->setMinimumWidth(110);connect(m_subtitleTracks,qOverload<int>(&QComboBox::activated),this,[this](int i){if(i>=0)m_media->selectSubtitleTrack(m_subtitleTracks->itemData(i).toInt());});controls->addWidget(m_subtitleTracks);
 auto *externalSubs=new QPushButton(tr("Load subtitle"),root);connect(externalSubs,&QPushButton::clicked,this,&MainWindow::chooseSubtitle);controls->addWidget(externalSubs);
 m_speed=new QComboBox(root);for(const auto &rate:{0.5,0.75,1.0,1.25,1.5,2.0})m_speed->addItem(QString::number(rate,'g',3)+QStringLiteral("x"),rate);
 m_speed->setCurrentIndex(2);connect(m_speed,qOverload<int>(&QComboBox::activated),this,[this](int i){m_media->setPlaybackRate(m_speed->itemData(i).toFloat());});controls->addWidget(m_speed);
 controls->addWidget(new QLabel(tr("Volume"),root));auto *volume=new QSlider(Qt::Horizontal,root);volume->setRange(0,100);volume->setValue(80);volume->setMaximumWidth(110);connect(volume,&QSlider::valueChanged,m_media,&MediaController::setVolume);controls->addWidget(volume);layout->addLayout(controls);
 m_status=new QLabel(tr("Native playback shell — awaiting media"),root);m_status->setObjectName(QStringLiteral("status"));layout->addWidget(m_status);setCentralWidget(root);applyNativeTheme();
 connect(m_media,&MediaController::playbackError,this,[this](const QString &message){m_status->setText(message);QMessageBox::warning(this,tr("Playback error"),message);});
 m_refreshTimer=new QTimer(this);connect(m_refreshTimer,&QTimer::timeout,this,&MainWindow::refreshPlaybackUi);m_refreshTimer->start(400);
 if(!m_media->isReady())m_status->setText(tr("libVLC runtime not initialized. Install the matching runtime."));
}
void MainWindow::applyNativeTheme(){setStyleSheet(QStringLiteral(R"(
QMainWindow,QWidget{background:#0b0d16;color:#f4f5fb;font-family:"Figtree","Segoe UI";}
QLabel#brand{color:#fff;font-size:20px;font-weight:800;letter-spacing:2px;}
QWidget#videoSurface{background:#05060a;border:1px solid #292d40;border-radius:18px;}
QLabel#status{color:#9da5bd;padding:4px;}
QPushButton,QComboBox{background:#24283a;color:#fff;border:1px solid #3a4059;border-radius:10px;padding:8px 12px;}
QPushButton:hover{background:#343b55;}
QSlider::groove:horizontal{height:5px;background:#33394f;border-radius:2px;}
QSlider::handle:horizontal{background:#8d7cff;width:14px;margin:-5px 0;border-radius:7px;}
)"));}
void MainWindow::chooseFile(){const QString path=QFileDialog::getOpenFileName(this,tr("Open media"),QString(),tr("Media files (*.mp4 *.mkv *.mov *.avi *.mp3 *.flac *.wav *.m3u8 *.ts);;All files (*)"));if(!path.isEmpty())openFile(path);}
void MainWindow::chooseSubtitle(){const QString path=QFileDialog::getOpenFileName(this,tr("Load subtitle"),QString(),tr("Subtitle files (*.srt *.ass *.ssa *.sub *.vtt);;All files (*)"));if(!path.isEmpty()&&!m_media->loadExternalSubtitle(path))QMessageBox::warning(this,tr("Subtitle"),tr("Could not load the selected subtitle file."));}
void MainWindow::openFile(const QString &path){if(m_media->open(path)){m_status->setText(tr("Opening: %1").arg(path));QTimer::singleShot(1200,this,&MainWindow::refreshTrackMenus);}}
void MainWindow::refreshTrackMenus(){
 m_videoTracks->clear();for(const auto &t:m_media->videoTracks())m_videoTracks->addItem(t.second,t.first);
 m_audioTracks->clear();for(const auto &t:m_media->audioTracks())m_audioTracks->addItem(t.second,t.first);
 m_subtitleTracks->clear();m_subtitleTracks->addItem(tr("Off"),-1);for(const auto &t:m_media->subtitleTracks())m_subtitleTracks->addItem(t.second,t.first);
}
void MainWindow::refreshPlaybackUi(){const qint64 len=m_media->duration(),pos=m_media->currentTime();if(!m_userSeeking&&len>0)m_seek->setValue(static_cast<int>(pos*1000/len));m_timeLabel->setText(timeText(pos)+QStringLiteral(" / ")+timeText(len));}
void MainWindow::resizeEvent(QResizeEvent *event){QMainWindow::resizeEvent(event);if(m_videoSurface&&m_media)m_media->setVideoWindow(m_videoSurface->winId());}
