#include "MainWindow.h"
#include "MediaController.h"
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QResizeEvent>
#include <QSlider>
#include <QVBoxLayout>
#include <QWidget>
MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent), m_media(new MediaController(this)) {
 setWindowTitle(tr("Infinity Player")); resize(1280,800); setMinimumSize(900,600);
 auto *root=new QWidget(this); auto *layout=new QVBoxLayout(root); layout->setContentsMargins(16,16,16,16); layout->setSpacing(10);
 auto *top=new QHBoxLayout; auto *brand=new QLabel(tr("INFINITY PLAYER"),root); brand->setObjectName(QStringLiteral("brand")); top->addWidget(brand); top->addStretch();
 auto *open=new QPushButton(tr("Open media"),root); connect(open,&QPushButton::clicked,this,&MainWindow::chooseFile); top->addWidget(open); layout->addLayout(top);
 m_videoSurface=new QWidget(root); m_videoSurface->setObjectName(QStringLiteral("videoSurface")); m_videoSurface->setAttribute(Qt::WA_NativeWindow); m_videoSurface->setMinimumHeight(300); layout->addWidget(m_videoSurface,1);
 auto *controls=new QHBoxLayout; auto *play=new QPushButton(tr("Play"),root); auto *pause=new QPushButton(tr("Pause"),root); auto *stop=new QPushButton(tr("Stop"),root);
 connect(play,&QPushButton::clicked,m_media,&MediaController::play); connect(pause,&QPushButton::clicked,m_media,&MediaController::pause); connect(stop,&QPushButton::clicked,m_media,&MediaController::stop);
 controls->addWidget(play); controls->addWidget(pause); controls->addWidget(stop); controls->addStretch(); controls->addWidget(new QLabel(tr("Volume"),root));
 auto *volume=new QSlider(Qt::Horizontal,root); volume->setRange(0,100); volume->setValue(80); volume->setMaximumWidth(160); connect(volume,&QSlider::valueChanged,m_media,&MediaController::setVolume); controls->addWidget(volume); layout->addLayout(controls);
 m_status=new QLabel(tr("Native playback shell — awaiting media"),root); m_status->setObjectName(QStringLiteral("status")); layout->addWidget(m_status); setCentralWidget(root); applyNativeTheme();
 connect(m_media,&MediaController::playbackError,this,[this](const QString &message){m_status->setText(message);QMessageBox::warning(this,tr("Playback error"),message);});
 if(!m_media->isReady()) m_status->setText(tr("libVLC runtime not initialized. Install the matching runtime."));
}
void MainWindow::applyNativeTheme(){setStyleSheet(QStringLiteral(R"(
QMainWindow,QWidget{background:#0b0d16;color:#f4f5fb;font-family:"Figtree","Segoe UI";}
QLabel#brand{color:#fff;font-size:20px;font-weight:800;letter-spacing:2px;}
QWidget#videoSurface{background:#05060a;border:1px solid #292d40;border-radius:18px;}
QLabel#status{color:#9da5bd;padding:4px;}
QPushButton{background:#24283a;color:#fff;border:1px solid #3a4059;border-radius:10px;padding:9px 16px;}
QPushButton:hover{background:#343b55;}
QSlider::groove:horizontal{height:5px;background:#33394f;border-radius:2px;}
QSlider::handle:horizontal{background:#8d7cff;width:14px;margin:-5px 0;border-radius:7px;}
)"));}
void MainWindow::chooseFile(){const QString path=QFileDialog::getOpenFileName(this,tr("Open media"),QString(),tr("Media files (*.mp4 *.mkv *.mov *.avi *.mp3 *.flac *.wav *.m3u8);;All files (*)"));if(!path.isEmpty())openFile(path);}
void MainWindow::openFile(const QString &path){if(m_media->open(path))m_status->setText(tr("Opening: %1").arg(path));}
void MainWindow::resizeEvent(QResizeEvent *event){QMainWindow::resizeEvent(event);if(m_videoSurface&&m_media)m_media->setVideoWindow(m_videoSurface->winId());}