#include "MainWindow.h"
#include "VideoViewportTransform.h"
#include "MediaController.h"
#include "MediaTagReader.h"
#include "LibraryStore.h"
#include "EpgChannelMatcher.h"
#include "ProfileAssetStore.h"
#include "ProfileStateStore.h"
#include "MediaLibraryQuery.h"
#include "LyricsParser.h"
#include "OnlineLyricsClient.h"
#include "XmltvTimeParser.h"
#include "XmltvFeedParser.h"
#include <QMenu>
#include <QBoxLayout>
#include <QSortFilterProxyModel>
#include <QHideEvent>
#include <QShowEvent>
#include <QPainter>
#include <QLinearGradient>
#include <QRadialGradient>
#include <QPainterPath>
#include <QStyleOptionSlider>
#include <QPropertyAnimation>
#include <QGraphicsOpacityEffect>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QAbstractButton>
#include <QtMath>
#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#endif
#include <QCheckBox>
#include <QColorDialog>
#include <QColor>
#include <QButtonGroup>
#include <QAbstractItemModel>
#include <QCloseEvent>
#include <QComboBox>
#include <QDialog>
#include <QDockWidget>
#include <QListWidget>
#include <QListView>
#include <QScrollArea>
#include <QFrame>
#include <QStyle>
#include <QListWidgetItem>
#include <QStandardPaths>
#include <QDir>
#include <QDesktopServices>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QDialogButtonBox>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QResizeEvent>
#include <QRegularExpression>
#include <QCryptographicHash>
#include <QSaveFile>
#include <QDataStream>
#include <QUuid>
#include <QTextStream>
#include <QSettings>
#include <QSlider>
#include <QShortcut>
#include <QKeySequence>
#include <QTimer>
#include <QTabWidget>
#include <QToolBar>
#include <QToolButton>
#include <QWidgetAction>
#include <QStackedWidget>
#include <QAbstractItemView>
#include <QApplication>
#include <QEvent>
#include <QSignalBlocker>
#include <functional>
#include <algorithm>
#include <QVBoxLayout>
#include <QWidget>
#include <QUrl>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QPointer>
#include <QUrlQuery>
#include <QProcess>
#include <QProcessEnvironment>
#include <QProgressDialog>
#include <QProgressBar>
#include <QPlainTextEdit>
#include <QIcon>
#include <QImage>
#include <QImageReader>
#include <QBuffer>
#include <QPixmap>
#include <QPixmapCache>
#include <QUrlQuery>
#include <QJsonObject>
#include <QCoreApplication>
#include <QXmlStreamReader>
#include <QDateTime>
#include <QMap>
#include <QRandomGenerator>
#include <QSet>

class EqualizerCurveWidget final : public QWidget {
public:
 explicit EqualizerCurveWidget(QWidget *parent=nullptr):QWidget(parent){
  setMinimumHeight(150);
  setMaximumHeight(180);
  setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
 }
 void setBandValues(const QVector<int> &values){m_values=values;update();}
 void setBandValue(int index,int value){
  if(index<0||index>=m_values.size())return;
  m_values[index]=qBound(-20,value,20);
  update();
 }
 void setEditCallback(std::function<void(int,int)> callback){m_editCallback=std::move(callback);}
protected:
 void mousePressEvent(QMouseEvent *event) override {
  if(event->button()==Qt::LeftButton){editAt(event->position());event->accept();return;}
  QWidget::mousePressEvent(event);
 }
 void mouseMoveEvent(QMouseEvent *event) override {
  if(event->buttons()&Qt::LeftButton){editAt(event->position());event->accept();return;}
  QWidget::mouseMoveEvent(event);
 }
 void paintEvent(QPaintEvent *) override {
  QPainter painter(this);
  painter.setRenderHint(QPainter::Antialiasing,true);
  painter.fillRect(rect(),palette().color(QPalette::Base));
  const QRectF plot=plotRect();
  if(plot.width()<8||plot.height()<8)return;
  const QColor textColor=palette().color(QPalette::Text);
  const QColor gridColor=palette().color(QPalette::Mid);
  const QColor accent=palette().color(QPalette::Highlight);
  for(const int db:{20,10,0,-10,-20}){
   const qreal y=plot.top()+(20.0-db)/40.0*plot.height();
   painter.setPen(QPen(gridColor,db==0?1.2:0.8,db==0?Qt::SolidLine:Qt::DotLine));
   painter.drawLine(QPointF(plot.left(),y),QPointF(plot.right(),y));
   painter.setPen(textColor);
   painter.drawText(QRectF(2,y-8,36,16),Qt::AlignRight|Qt::AlignVCenter,QStringLiteral("%1 dB").arg(db));
  }
  if(m_values.isEmpty()){
   painter.setPen(textColor);
   painter.drawText(plot,Qt::AlignCenter,tr("No equalizer bands available"));
   return;
  }
  QPainterPath response;
  for(int i=0;i<m_values.size();++i){
   const qreal ratio=m_values.size()>1?static_cast<qreal>(i)/(m_values.size()-1):0.5;
   const qreal x=plot.left()+ratio*plot.width();
   const qreal y=plot.top()+(20.0-qBound(-20,m_values.at(i),20))/40.0*plot.height();
   if(i==0)response.moveTo(x,y);else response.lineTo(x,y);
  }
  QPainterPath fillPath=response;
  const qreal firstX=plot.left();
  const qreal lastX=plot.left()+(m_values.size()>1?plot.width():plot.width()*0.5);
  fillPath.lineTo(lastX,plot.bottom());
  fillPath.lineTo(firstX,plot.bottom());
  fillPath.closeSubpath();
  QLinearGradient fill(plot.topLeft(),plot.bottomLeft());
  fill.setColorAt(0,QColor(accent.red(),accent.green(),accent.blue(),72));
  fill.setColorAt(1,QColor(accent.red(),accent.green(),accent.blue(),8));
  painter.fillPath(fillPath,fill);
  painter.setPen(QPen(accent,2.2,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
  painter.drawPath(response);
  painter.setBrush(accent);
  painter.setPen(QPen(palette().color(QPalette::Base),1.0));
  for(int i=0;i<m_values.size();++i){
   const qreal ratio=m_values.size()>1?static_cast<qreal>(i)/(m_values.size()-1):0.5;
   const qreal x=plot.left()+ratio*plot.width();
   const qreal y=plot.top()+(20.0-qBound(-20,m_values.at(i),20))/40.0*plot.height();
   painter.drawEllipse(QPointF(x,y),3.4,3.4);
  }
  painter.setPen(textColor);
  painter.drawText(QRectF(plot.left(),plot.bottom()+5,48,18),Qt::AlignLeft|Qt::AlignVCenter,tr("Low"));
  painter.drawText(QRectF(plot.right()-48,plot.bottom()+5,48,18),Qt::AlignRight|Qt::AlignVCenter,tr("High"));
 }
private:
 QRectF plotRect() const{return QRectF(rect()).adjusted(44,10,-12,-27);}
 void editAt(const QPointF &position){
  const QRectF plot=plotRect();
  if(m_values.isEmpty()||plot.width()<=0.0||plot.height()<=0.0||!plot.contains(position))return;
  const qreal horizontal=qBound<qreal>(0.0,(position.x()-plot.left())/plot.width(),1.0);
  const int index=m_values.size()>1?qBound(0,qRound(horizontal*(m_values.size()-1)),m_values.size()-1):0;
  const qreal vertical=qBound<qreal>(0.0,(position.y()-plot.top())/plot.height(),1.0);
  const int value=qBound(-20,qRound(20.0-vertical*40.0),20);
  if(m_editCallback)m_editCallback(index,value);else setBandValue(index,value);
 }
 QVector<int> m_values;
 std::function<void(int,int)> m_editCallback;
};
#include <QFutureWatcher>
#include <QtConcurrent/QtConcurrentRun>
#include <atomic>

static QString profileDataDirectory(){QString profile=QSettings().value("profiles/active",QStringLiteral("Default")).toString().trimmed();if(profile.isEmpty())profile=QStringLiteral("Default");QString safe=profile;safe.replace(QRegularExpression(QStringLiteral("[^A-Za-z0-9_-]")),QStringLiteral("_"));const QByteArray digest=QCryptographicHash::hash(profile.toUtf8(),QCryptographicHash::Sha256).toHex().left(10);const QString dir=QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)+QStringLiteral("/profiles/")+safe+QLatin1Char('-')+QString::fromLatin1(digest);QDir().mkpath(dir);return dir;}
static QIcon localMediaArtworkIcon(const QString &location, const QSize &targetSize = QSize(56, 56)) {
    const QUrl url(location);
    const QString path = url.isLocalFile() ? url.toLocalFile() : location;
    const QFileInfo mediaInfo(path);
    if (!mediaInfo.exists() || !mediaInfo.isFile() || !targetSize.isValid())
        return {};

    const auto cacheKeyFor = [](const QFileInfo &info, const QSize &size, const QString &prefix) {
        return QStringLiteral("%1:%2:%3:%4:%5x%6")
            .arg(prefix, info.canonicalFilePath())
            .arg(info.size())
            .arg(info.lastModified().toMSecsSinceEpoch())
            .arg(size.width()).arg(size.height());
    };
    const auto cachedIcon = [](const QString &key) -> QIcon {
        QPixmap cached;
        return QPixmapCache::find(key, &cached) ? QIcon(cached) : QIcon();
    };
    const auto decodeImage = [&targetSize](QIODevice *device) -> QPixmap {
        if (!device || !device->isOpen())
            return {};
        QImageReader reader(device);
        reader.setAutoTransform(true);
        const QSize dimensions = reader.size();
        if (!dimensions.isValid() || dimensions.width() <= 0 || dimensions.height() <= 0
            || dimensions.width() > 8192 || dimensions.height() > 8192
            || static_cast<qint64>(dimensions.width()) * dimensions.height() > 20000000)
            return {};
        const QSize scaledSize = dimensions.scaled(targetSize, Qt::KeepAspectRatio);
        if (!scaledSize.isValid())
            return {};
        reader.setScaledSize(scaledSize);
        const QImage image = reader.read();
        if (image.isNull())
            return {};
        return QPixmap::fromImage(image).scaled(
            targetSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    };
    const auto cachePixmap = [](const QString &key, const QPixmap &pixmap) {
        if (!pixmap.isNull())
            QPixmapCache::insert(key, pixmap);
    };

    const QString directory = mediaInfo.absolutePath();
    const QString baseName = mediaInfo.completeBaseName();
    const QStringList candidates{
        directory + QLatin1Char('/') + baseName + QStringLiteral(".jpg"),
        directory + QLatin1Char('/') + baseName + QStringLiteral(".jpeg"),
        directory + QLatin1Char('/') + baseName + QStringLiteral(".png"),
        directory + QLatin1Char('/') + baseName + QStringLiteral(".webp"),
        directory + QStringLiteral("/cover.jpg"),
        directory + QStringLiteral("/cover.png"),
        directory + QStringLiteral("/folder.jpg"),
        directory + QStringLiteral("/folder.png"),
        directory + QStringLiteral("/front.jpg")
    };

    for (const QString &candidate : candidates) {
        const QFileInfo artworkInfo(candidate);
        if (!artworkInfo.exists() || !artworkInfo.isFile()
            || artworkInfo.size() <= 0 || artworkInfo.size() > 8 * 1024 * 1024)
            continue;
        const QString cacheKey = cacheKeyFor(artworkInfo, targetSize, QStringLiteral("infinity-sidecar-art"));
        const QIcon cached = cachedIcon(cacheKey);
        if (!cached.isNull())
            return cached;
        QImageReader reader(candidate);
        reader.setAutoTransform(true);
        const QSize dimensions = reader.size();
        if (!dimensions.isValid() || dimensions.width() > 8192 || dimensions.height() > 8192
            || static_cast<qint64>(dimensions.width()) * dimensions.height() > 20000000)
            continue;
        const QSize scaledSize = dimensions.scaled(targetSize, Qt::KeepAspectRatio);
        if (scaledSize.isValid())
            reader.setScaledSize(scaledSize);
        const QImage image = reader.read();
        if (image.isNull())
            continue;
        const QPixmap pixmap = QPixmap::fromImage(image).scaled(
            targetSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        if (!pixmap.isNull()) {
            cachePixmap(cacheKey, pixmap);
            return QIcon(pixmap);
        }
    }

    const QString embeddedKey = cacheKeyFor(mediaInfo, targetSize, QStringLiteral("infinity-embedded-art"));
    const QIcon embeddedCached = cachedIcon(embeddedKey);
    if (!embeddedCached.isNull())
        return embeddedCached;
    const QByteArray embeddedArtwork = MediaTagReader::readEmbeddedArtwork(mediaInfo.absoluteFilePath());
    if (embeddedArtwork.isEmpty() || embeddedArtwork.size() > 8 * 1024 * 1024)
        return {};
    QBuffer buffer;
    buffer.setData(embeddedArtwork);
    if (!buffer.open(QIODevice::ReadOnly))
        return {};
    const QPixmap pixmap = decodeImage(&buffer);
    if (pixmap.isNull())
        return {};
    cachePixmap(embeddedKey, pixmap);
    return QIcon(pixmap);
}
static QIcon boundedImageIcon(QIODevice *device, const QSize &targetSize) {
    if (!device || !device->isOpen() || !targetSize.isValid())
        return {};

    QImageReader reader(device);
    reader.setAutoTransform(true);
    const QSize dimensions = reader.size();
    if (!dimensions.isValid() || dimensions.width() <= 0 || dimensions.height() <= 0
        || dimensions.width() > 8192 || dimensions.height() > 8192
        || static_cast<qint64>(dimensions.width()) * dimensions.height() > 20000000)
        return {};

    const QSize scaledSize = dimensions.scaled(targetSize, Qt::KeepAspectRatio);
    if (!scaledSize.isValid())
        return {};
    reader.setScaledSize(scaledSize);

    const QImage decoded = reader.read();
    if (decoded.isNull())
        return {};
    const QPixmap pixmap = QPixmap::fromImage(decoded).scaled(
        targetSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    return pixmap.isNull() ? QIcon() : QIcon(pixmap);
}


static QString savedPlaylistArtworkDigest(const QString &profile, const QString &name, bool video) {
    const QString identity = profile.trimmed().toCaseFolded() + QLatin1Char('\n')
        + (video ? QStringLiteral("video") : QStringLiteral("audio")) + QLatin1Char('\n')
        + name.trimmed().toCaseFolded();
    return QString::fromLatin1(QCryptographicHash::hash(identity.toUtf8(), QCryptographicHash::Sha256).toHex());
}

static QString savedPlaylistArtworkSettingsKey(const QString &profile, const QString &name, bool video) {
    return QStringLiteral("profiles/savedPlaylistArtwork/") + savedPlaylistArtworkDigest(profile, name, video);
}

static QString savedPlaylistArtworkProfileIndexKey(const QString &profile) {
    const QByteArray digest = QCryptographicHash::hash(profile.trimmed().toCaseFolded().toUtf8(),
                                                       QCryptographicHash::Sha256).toHex();
    return QStringLiteral("profiles/savedPlaylistArtworkIndex/") + QString::fromLatin1(digest);
}

static QString savedPlaylistArtworkPath(const QString &profile, const QString &name, bool video) {
    const QString path = QSettings().value(savedPlaylistArtworkSettingsKey(profile, name, video)).toString();
    const QString rootPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
        + QStringLiteral("/saved-playlist-covers");
    const QString canonicalRoot = QDir(rootPath).canonicalPath();
    const QString canonicalFile = QFileInfo(path).canonicalFilePath();
    if (canonicalRoot.isEmpty() || canonicalFile.isEmpty())
        return {};
#ifdef Q_OS_WIN
    const Qt::CaseSensitivity pathCase = Qt::CaseInsensitive;
#else
    const Qt::CaseSensitivity pathCase = Qt::CaseSensitive;
#endif
    const QString ownedPrefix = QDir::fromNativeSeparators(QDir::cleanPath(canonicalRoot))
        + QLatin1Char('/');
    const QString candidate = QDir::fromNativeSeparators(QDir::cleanPath(canonicalFile));
    return candidate.startsWith(ownedPrefix, pathCase) ? canonicalFile : QString();
}

static QIcon savedPlaylistArtworkIcon(const QString &profile, const QString &name, bool video) {
    const QString path = savedPlaylistArtworkPath(profile, name, video);
    return path.isEmpty() ? QIcon() : QIcon(path);
}

static bool persistSavedPlaylistArtworkImage(const QImage &sourceImage, const QString &profile,
                                              const QString &name, bool video) {
    if (sourceImage.isNull())
        return false;
    const QImage image = sourceImage.scaled(512, 512, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    if (image.isNull())
        return false;
    const QString directory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
        + QStringLiteral("/saved-playlist-covers");
    if (!QDir().mkpath(directory))
        return false;
    const QString destination = directory + QLatin1Char('/')
        + savedPlaylistArtworkDigest(profile, name, video) + QStringLiteral(".png");
    const QString previousPath = savedPlaylistArtworkPath(profile, name, video);
    QSaveFile output(destination);
    if (!output.open(QIODevice::WriteOnly) || !image.save(&output, "PNG") || !output.commit()) {
        output.cancelWriting();
        return false;
    }
    if (!previousPath.isEmpty()) {
        const QString root = QDir(directory).canonicalPath();
        const QString previous = QFileInfo(previousPath).canonicalFilePath();
        const QString current = QFileInfo(destination).canonicalFilePath();
#ifdef Q_OS_WIN
        const Qt::CaseSensitivity pathCase = Qt::CaseInsensitive;
#else
        const Qt::CaseSensitivity pathCase = Qt::CaseSensitive;
#endif
        if (!root.isEmpty() && !previous.isEmpty() && !current.isEmpty()
            && QString::compare(previous, current, pathCase) != 0) {
            const QString prefix = QDir::fromNativeSeparators(QDir::cleanPath(root)) + QLatin1Char('/');
            const QString candidate = QDir::fromNativeSeparators(QDir::cleanPath(previous));
            if (candidate.startsWith(prefix, pathCase))
                QFile::remove(QDir::toNativeSeparators(candidate));
        }
    }
    QSettings settings;
    const QString key = savedPlaylistArtworkSettingsKey(profile, name, video);
    settings.setValue(key, destination);
    QStringList index = settings.value(savedPlaylistArtworkProfileIndexKey(profile)).toStringList();
    if (!index.contains(key))
        index.append(key);
    settings.setValue(savedPlaylistArtworkProfileIndexKey(profile), index);
    settings.sync();
    return settings.status() == QSettings::NoError;
}

static bool saveSavedPlaylistArtwork(const QString &sourcePath, const QString &profile,
                                     const QString &name, bool video) {
    const QFileInfo sourceInfo(sourcePath);
    if (!sourceInfo.exists() || !sourceInfo.isFile()
        || sourceInfo.size() <= 0 || sourceInfo.size() > 8 * 1024 * 1024)
        return false;

    QImageReader reader(sourcePath);
    reader.setAutoTransform(true);
    const QSize dimensions = reader.size();
    if (!dimensions.isValid() || dimensions.width() <= 0 || dimensions.height() <= 0
        || dimensions.width() > 8192 || dimensions.height() > 8192
        || static_cast<qint64>(dimensions.width()) * dimensions.height() > 20000000)
        return false;
    const QSize scaled = dimensions.scaled(QSize(512, 512), Qt::KeepAspectRatio);
    if (!scaled.isValid())
        return false;
    reader.setScaledSize(scaled);
    const QImage image = reader.read();
    return persistSavedPlaylistArtworkImage(image, profile, name, video);
}

static bool saveSavedPlaylistArtworkBytes(const QByteArray &bytes, const QString &profile,
                                          const QString &name, bool video) {
    if (bytes.isEmpty() || bytes.size() > 2 * 1024 * 1024)
        return false;
    QBuffer buffer;
    buffer.setData(bytes);
    if (!buffer.open(QIODevice::ReadOnly))
        return false;
    QImageReader reader(&buffer);
    reader.setAutoTransform(true);
    reader.setDecideFormatFromContent(true);
    const QSize dimensions = reader.size();
    if (reader.format().toLower() != QByteArrayLiteral("png") || !dimensions.isValid()
        || dimensions.width() <= 0 || dimensions.height() <= 0
        || dimensions.width() > 8192 || dimensions.height() > 8192
        || static_cast<qint64>(dimensions.width()) * dimensions.height() > 20000000)
        return false;
    const QSize scaled = dimensions.scaled(QSize(512, 512), Qt::KeepAspectRatio);
    if (!scaled.isValid())
        return false;
    reader.setScaledSize(scaled);
    const QImage image = reader.read();
    return persistSavedPlaylistArtworkImage(image, profile, name, video);
}

static void resetSavedPlaylistArtwork(const QString &profile, const QString &name, bool video) {
    QSettings settings;
    const QString key = savedPlaylistArtworkSettingsKey(profile, name, video);
    const QString storedPath = settings.value(key).toString();
    const QString rootPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
        + QStringLiteral("/saved-playlist-covers");
    const QString canonicalRoot = QDir(rootPath).canonicalPath();
    const QString canonicalFile = QFileInfo(storedPath).canonicalFilePath();
    if (!canonicalRoot.isEmpty() && !canonicalFile.isEmpty()) {
#ifdef Q_OS_WIN
        const Qt::CaseSensitivity pathCase = Qt::CaseInsensitive;
#else
        const Qt::CaseSensitivity pathCase = Qt::CaseSensitive;
#endif
        const QString ownedPrefix = QDir::fromNativeSeparators(QDir::cleanPath(canonicalRoot))
            + QLatin1Char('/');
        const QString candidate = QDir::fromNativeSeparators(QDir::cleanPath(canonicalFile));
        if (candidate.startsWith(ownedPrefix, pathCase))
            QFile::remove(QDir::toNativeSeparators(candidate));
    }
    settings.remove(key);
    QStringList index = settings.value(savedPlaylistArtworkProfileIndexKey(profile)).toStringList();
    index.removeAll(key);
    settings.setValue(savedPlaylistArtworkProfileIndexKey(profile), index);
    settings.sync();
}

static void clearSavedPlaylistArtworkForProfile(const QString &profile) {
    QSettings settings;
    const QString indexKey = savedPlaylistArtworkProfileIndexKey(profile);
    const QStringList keys = settings.value(indexKey).toStringList();
    const QString rootPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
        + QStringLiteral("/saved-playlist-covers");
    const QString canonicalRoot = QDir(rootPath).canonicalPath();
#ifdef Q_OS_WIN
    const Qt::CaseSensitivity pathCase = Qt::CaseInsensitive;
#else
    const Qt::CaseSensitivity pathCase = Qt::CaseSensitive;
#endif
    const QString ownedPrefix = QDir::fromNativeSeparators(QDir::cleanPath(canonicalRoot))
        + QLatin1Char('/');
    for (const QString &key : keys) {
        const QString canonicalFile = QFileInfo(settings.value(key).toString()).canonicalFilePath();
        if (!canonicalRoot.isEmpty() && !canonicalFile.isEmpty()) {
            const QString candidate = QDir::fromNativeSeparators(QDir::cleanPath(canonicalFile));
            if (candidate.startsWith(ownedPrefix, pathCase))
                QFile::remove(QDir::toNativeSeparators(candidate));
        }
        settings.remove(key);
    }
    settings.remove(indexKey);
    settings.sync();
}

static void renameSavedPlaylistArtwork(const QString &profile, const QString &oldName,
                                       const QString &newName, bool video) {
    QSettings settings;
    const QString oldKey = savedPlaylistArtworkSettingsKey(profile, oldName, video);
    const QString newKey = savedPlaylistArtworkSettingsKey(profile, newName, video);
    const QString oldPath = savedPlaylistArtworkPath(profile, oldName, video);
    if (!oldPath.isEmpty())
        settings.setValue(newKey, oldPath);
    settings.remove(oldKey);
    QStringList index = settings.value(savedPlaylistArtworkProfileIndexKey(profile)).toStringList();
    index.removeAll(oldKey);
    if (!oldPath.isEmpty() && !index.contains(newKey))
        index.append(newKey);
    settings.setValue(savedPlaylistArtworkProfileIndexKey(profile), index);
    settings.sync();
}

static QString timeText(qint64 ms){const qint64 s=qMax<qint64>(0,ms/1000);return QStringLiteral("%1:%2").arg(s/60,2,10,QLatin1Char('0')).arg(s%60,2,10,QLatin1Char('0'));}
class WaveSeekSlider final : public QSlider {
public:
 explicit WaveSeekSlider(Qt::Orientation orientation,QWidget *parent=nullptr):QSlider(orientation,parent),m_timer(new QTimer(this)){
  setMouseTracking(true);m_timer->setInterval(33);
  connect(m_timer,&QTimer::timeout,this,[this]{m_phase+=m_mode==QStringLiteral("full")?0.18:0.07;update();});
  setMotionMode(QStringLiteral("full"));
 }
 void setMotionMode(const QString &mode){
  m_mode=(mode==QStringLiteral("subtle")||mode==QStringLiteral("off"))?mode:QStringLiteral("full");
  if(m_mode==QStringLiteral("off")||!isVisible())m_timer->stop();else if(!m_timer->isActive())m_timer->start();update();
 }
protected:
 void showEvent(QShowEvent *event) override {QSlider::showEvent(event);if(m_mode!=QStringLiteral("off")&&!m_timer->isActive())m_timer->start();}
 void hideEvent(QHideEvent *event) override {m_timer->stop();QSlider::hideEvent(event);}
 void paintEvent(QPaintEvent *event) override {
  QSlider::paintEvent(event);if(m_mode==QStringLiteral("off"))return;
  QStyleOptionSlider option;initStyleOption(&option);
  const QRect groove=style()->subControlRect(QStyle::CC_Slider,&option,QStyle::SC_SliderGroove,this);
  if(groove.width()<12)return;
  const int span=QStyle::sliderPositionFromValue(minimum(),maximum(),value(),groove.width());
  const int right=groove.left()+qBound(0,span,groove.width());if(right<=groove.left()+2)return;
  QPainter painter(this);painter.setRenderHint(QPainter::Antialiasing,true);painter.setClipRect(groove.adjusted(0,-5,0,5));
  QLinearGradient gradient(groove.left(),0,groove.right(),0);gradient.setColorAt(0,QColor(QStringLiteral("#A78BFA")));gradient.setColorAt(0.55,QColor(QStringLiteral("#EC86C4")));gradient.setColorAt(1,QColor(QStringLiteral("#65E6C4")));
  QPainterPath wave;const int mid=groove.center().y();
  for(int x=groove.left();x<=right;x+=2){const qreal ratio=static_cast<qreal>(x-groove.left())/qMax(1,groove.width());const qreal amplitude=m_mode==QStringLiteral("full")?2.4:1.0;const qreal y=mid+qSin(m_phase+ratio*18.0)*amplitude;if(x==groove.left())wave.moveTo(x,y);else wave.lineTo(x,y);}
  painter.setPen(QPen(QColor(167,139,250,45),m_mode==QStringLiteral("full")?5.0:3.0,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));painter.drawPath(wave);
  painter.setPen(QPen(QBrush(gradient),m_mode==QStringLiteral("full")?1.8:1.0,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));painter.drawPath(wave);
 }
private:
 QTimer *m_timer=nullptr;QString m_mode=QStringLiteral("full");qreal m_phase=0.0;
};

class SpectrumAnalyzerWidget final : public QWidget {
public:
 explicit SpectrumAnalyzerWidget(QWidget *parent=nullptr):QWidget(parent),m_levels(static_cast<qsizetype>(AudioDspProcessor::SpectrumCount),0.0f){
  setObjectName(QStringLiteral("liveFftSpectrum"));
  setMinimumHeight(108);
  setMaximumHeight(150);
  setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
  setToolTip(tr("Live 64-bin FFT waveform from decoded audio"));
 }
 void setLevels(const QVector<float> &levels){
  if(levels.size()!=static_cast<qsizetype>(AudioDspProcessor::SpectrumCount))return;
  m_levels=levels;
  update();
 }
 void setActive(bool active){
  m_active=active;
  if(!active)m_levels.fill(0.0f);
  update();
 }
 void setNativeFftSupported(bool supported){
  m_nativeFft=supported;
  update();
 }
protected:
 void paintEvent(QPaintEvent *) override{
  QPainter painter(this);
  painter.setRenderHint(QPainter::Antialiasing,true);
  const QRectF area=QRectF(rect()).adjusted(8,8,-8,-8);
  painter.setPen(Qt::NoPen);
  painter.setBrush(palette().color(QPalette::Base).darker(112));
  painter.drawRoundedRect(area,10,10);

  const bool live=m_active&&m_nativeFft;
  const qreal baseline=area.bottom()-12.0;
  const qreal amplitude=qMax<qreal>(8.0,area.height()*0.76);
  if(live){
   QPainterPath wave;
   QPointF previous;
   for(qsizetype i=0;i<m_levels.size();++i){
    const qreal x=area.left()+area.width()*static_cast<qreal>(i)
        /static_cast<qreal>(m_levels.size()-1);
    const qreal level=qBound<qreal>(0.0,m_levels.at(i),1.0);
    const QPointF point(x,baseline-level*amplitude);
    if(i==0)wave.moveTo(point);
    else{
     const QPointF midpoint((previous.x()+point.x())*0.5,(previous.y()+point.y())*0.5);
     wave.quadTo(previous,midpoint);
    }
    previous=point;
   }
   wave.lineTo(previous);
   QPainterPath filled=wave;
   filled.lineTo(area.right(),baseline+2.0);
   filled.lineTo(area.left(),baseline+2.0);
   filled.closeSubpath();

   QLinearGradient lineGradient(area.left(),area.center().y(),area.right(),area.center().y());
   lineGradient.setColorAt(0.0,QColor(QStringLiteral("#6D28D9")));
   lineGradient.setColorAt(0.28,QColor(QStringLiteral("#EC4899")));
   lineGradient.setColorAt(0.55,QColor(QStringLiteral("#F97316")));
   lineGradient.setColorAt(0.78,QColor(QStringLiteral("#FACC15")));
   lineGradient.setColorAt(1.0,QColor(QStringLiteral("#2DD4BF")));

   QLinearGradient fillGradient(area.left(),baseline-amplitude,area.right(),baseline);
   fillGradient.setColorAt(0.0,QColor(109,40,217,56));
   fillGradient.setColorAt(0.35,QColor(236,72,153,61));
   fillGradient.setColorAt(0.70,QColor(249,115,22,51));
   fillGradient.setColorAt(1.0,QColor(45,212,191,56));
   painter.setPen(Qt::NoPen);
   painter.setBrush(fillGradient);
   painter.drawPath(filled);

   painter.setBrush(Qt::NoBrush);
   painter.setPen(QPen(QBrush(lineGradient),5.0,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
   painter.setOpacity(0.20);
   painter.drawPath(wave);
   painter.setOpacity(1.0);
   painter.setPen(QPen(QBrush(lineGradient),4.0,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
   painter.setOpacity(0.92);
   painter.drawPath(wave);
   painter.setOpacity(1.0);
  }else{
   painter.setPen(QPen(palette().color(QPalette::Mid),1.2,Qt::SolidLine));
   painter.drawLine(QPointF(area.left()+8.0,baseline),QPointF(area.right()-8.0,baseline));
  }

  painter.setPen(palette().color(QPalette::Mid));
  QFont labelFont=font();labelFont.setPointSizeF(qMax(7.0,labelFont.pointSizeF()-2.0));painter.setFont(labelFont);
  painter.drawText(area.adjusted(8,2,-8,-2),Qt::AlignLeft|Qt::AlignTop,
                   !m_nativeFft?tr("VLC VISUALIZER · NEXT TRACK"):live?tr("LIVE FFT · 64 BINS"):tr("FFT SPECTRUM OFF"));
 }
private:
 QVector<float> m_levels;
 bool m_active=false;
 bool m_nativeFft=true;
};
class AuroraBackdrop final : public QWidget {
public:
 explicit AuroraBackdrop(QWidget *parent)
     : QWidget(parent), m_timer(new QTimer(this)) {
  setObjectName(QStringLiteral("homeAuroraBackdrop"));
  setAttribute(Qt::WA_TransparentForMouseEvents, true);
  setAttribute(Qt::WA_NoSystemBackground, true);
  setAttribute(Qt::WA_TranslucentBackground, true);
  setAutoFillBackground(false);
  if (parent) {
   setGeometry(parent->rect());
   parent->installEventFilter(this);
  }
  connect(m_timer, &QTimer::timeout, this, [this] {
   m_phase += m_mode == QStringLiteral("full") ? 0.022 : 0.008;
   constexpr qreal twoPi = 6.28318530717958647692;
   if (m_phase >= twoPi) m_phase -= twoPi;
   update();
  });
  setMotionMode(QSettings().value(QStringLiteral("appearance/motion"), QStringLiteral("full")).toString());
  lower();
 }

 void setMotionMode(const QString &mode) {
  m_mode = (mode == QStringLiteral("subtle") || mode == QStringLiteral("off"))
      ? mode : QStringLiteral("full");
  if (m_mode == QStringLiteral("off") || !isVisible()) {
   m_timer->stop();
  } else {
   m_timer->setInterval(m_mode == QStringLiteral("subtle") ? 120 : 48);
   if (!m_timer->isActive()) m_timer->start();
  }
  update();
 }

 void setAccentColours(const QColor &primary, const QColor &companion) {
  if (primary.isValid()) m_primary = primary;
  if (companion.isValid()) m_companion = companion;
  update();
 }

protected:
 bool eventFilter(QObject *watched, QEvent *event) override {
  if (watched == parentWidget() && event->type() == QEvent::Resize && parentWidget())
   setGeometry(parentWidget()->rect());
  return QWidget::eventFilter(watched, event);
 }

 void showEvent(QShowEvent *event) override {
  QWidget::showEvent(event);
  if (m_mode != QStringLiteral("off") && !m_timer->isActive()) m_timer->start();
 }

 void hideEvent(QHideEvent *event) override {
  m_timer->stop();
  QWidget::hideEvent(event);
 }

 void paintEvent(QPaintEvent *) override {
  if (width() <= 0 || height() <= 0) return;
  QPainter painter(this);
  painter.setCompositionMode(QPainter::CompositionMode_Source);
  painter.fillRect(rect(), Qt::transparent);
  if (m_mode == QStringLiteral("off")) return;
  painter.setRenderHint(QPainter::Antialiasing, true);
  painter.setCompositionMode(QPainter::CompositionMode_Screen);
  const qreal w = width();
  const qreal h = height();
  const qreal phase = m_phase;
  const int alpha = m_mode == QStringLiteral("subtle") ? 9 : 17;
  auto paintAurora = [&painter, alpha](const QPointF &center, qreal radius,
                                      const QColor &base, qreal horizontal,
                                      qreal vertical) {
   QColor visible = base;
   visible.setAlpha(alpha);
   QColor transparent = base;
   transparent.setAlpha(0);
   QRadialGradient gradient(center, radius);
   gradient.setColorAt(0.0, visible);
   gradient.setColorAt(0.62, QColor(base.red(), base.green(), base.blue(), alpha / 2));
   gradient.setColorAt(1.0, transparent);
   painter.setPen(Qt::NoPen);
   painter.setBrush(gradient);
   painter.drawEllipse(QRectF(center.x() - horizontal, center.y() - vertical,
                              horizontal * 2.0, vertical * 2.0));
  };
  const qreal scale = qBound<qreal>(0.7, w / 1200.0, 1.4);
  paintAurora(QPointF(w * (0.20 + 0.055 * qSin(phase)),
                      h * (0.18 + 0.035 * qCos(phase * 0.8))),
              360.0 * scale, m_primary, 460.0 * scale, 250.0 * scale);
  paintAurora(QPointF(w * (0.78 + 0.065 * qCos(phase * 0.72 + 1.2)),
                      h * (0.66 + 0.05 * qSin(phase * 0.9 + 0.5))),
              420.0 * scale, m_companion, 520.0 * scale, 300.0 * scale);
  paintAurora(QPointF(w * (0.52 + 0.04 * qSin(phase * 0.55 + 2.1)),
                      h * (0.42 + 0.06 * qCos(phase * 0.63))),
              280.0 * scale, m_primary, 340.0 * scale, 210.0 * scale);
 }

private:
 QTimer *m_timer = nullptr;
 QString m_mode = QStringLiteral("full");
 qreal m_phase = 0.0;
 QColor m_primary = QColor(QStringLiteral("#A78BFA"));
 QColor m_companion = QColor(QStringLiteral("#65E6C4"));
};

MainWindow::MainWindow(QWidget *parent):QMainWindow(parent),m_network(new QNetworkAccessManager(this)),m_media(new MediaController(this)){
 setWindowTitle(tr("Infinity Player"));
 resize(1280,800);setMinimumSize(900,600);m_currentVolume=qBound(0,QSettings().value(QStringLiteral("audio/volume"),80).toInt(),100);m_lastNonZeroVolume=m_currentVolume>0?m_currentVolume:80;m_videoBrightness=qBound(20,QSettings().value(QStringLiteral("video/brightness"),100).toInt(),180);m_currentMediaProfile=m_library.activeProfile();
 QSettings resumeMigration;ProfileStateStore::migrateLegacyResume(resumeMigration);m_youtubeMaxHeight=QSettings().value(QStringLiteral("online/youtubeMaxHeight"),0).toInt();m_youtubeCaptionsEnabled=QSettings().value(QStringLiteral("online/youtubeCaptions"),false).toBool();QSettings windowSettings;const QByteArray geometry=windowSettings.value("window/geometry").toByteArray();if(!geometry.isEmpty())restoreGeometry(geometry);
 auto *openShortcut=new QShortcut(QKeySequence::Open,this);connect(openShortcut,&QShortcut::activated,this,&MainWindow::chooseFile);
 auto *urlShortcut=new QShortcut(QKeySequence(QStringLiteral("Ctrl+L")),this);connect(urlShortcut,&QShortcut::activated,this,&MainWindow::openNetworkUrl);
 auto *playShortcut=new QShortcut(QKeySequence(Qt::Key_Space),this);connect(playShortcut,&QShortcut::activated,this,[this]{if(m_media->isPlaying())m_media->pause();else m_media->play();});
 auto *fullscreenShortcut=new QShortcut(QKeySequence(Qt::Key_F),this);connect(fullscreenShortcut,&QShortcut::activated,this,&MainWindow::toggleFullscreen);
 auto *escapeFullscreenShortcut=new QShortcut(QKeySequence(Qt::Key_Escape),this);connect(escapeFullscreenShortcut,&QShortcut::activated,this,[this]{if(isFullScreen())toggleFullscreen();});
 auto *playlistShortcut=new QShortcut(QKeySequence(QStringLiteral("Ctrl+P")),this);connect(playlistShortcut,&QShortcut::activated,this,[this]{m_playlistDock->setVisible(!m_playlistDock->isVisible());});
  auto canUsePlayerShortcut=[this]{QWidget *focus=QApplication::focusWidget();return !qobject_cast<QLineEdit*>(focus)&&!qobject_cast<QPlainTextEdit*>(focus);};
  auto *volumeUpShortcut=new QShortcut(QKeySequence(QStringLiteral("Ctrl+Up")),this);connect(volumeUpShortcut,&QShortcut::activated,this,[this,canUsePlayerShortcut]{if(canUsePlayerShortcut())setMasterVolume(m_currentVolume+5);});
  auto *volumeDownShortcut=new QShortcut(QKeySequence(QStringLiteral("Ctrl+Down")),this);connect(volumeDownShortcut,&QShortcut::activated,this,[this,canUsePlayerShortcut]{if(canUsePlayerShortcut())setMasterVolume(m_currentVolume-5);});
  auto *muteShortcut=new QShortcut(QKeySequence(Qt::Key_M),this);connect(muteShortcut,&QShortcut::activated,this,[this,canUsePlayerShortcut]{if(canUsePlayerShortcut())setMasterVolume(m_currentVolume>0?0:m_lastNonZeroVolume);});
  auto *brightnessUpShortcut=new QShortcut(QKeySequence(Qt::Key_E),this);connect(brightnessUpShortcut,&QShortcut::activated,this,[this,canUsePlayerShortcut]{if(canUsePlayerShortcut())setVideoBrightness(m_videoBrightness+5);});
  auto *brightnessDownShortcut=new QShortcut(QKeySequence(Qt::Key_G),this);connect(brightnessDownShortcut,&QShortcut::activated,this,[this,canUsePlayerShortcut]{if(canUsePlayerShortcut())setVideoBrightness(m_videoBrightness-5);});
 auto *root=new QWidget(this);
 auto *layout=new QVBoxLayout(root);layout->setContentsMargins(16,16,16,16);layout->setSpacing(10);
 auto *top=new QHBoxLayout;auto *brandIcon=new QLabel(root);brandIcon->setPixmap(QIcon(QStringLiteral(":/icons/infinity-player-logo.svg")).pixmap(30,30));top->addWidget(brandIcon);auto *brand=new QLabel(tr("INFINITY PLAYER"),root);brand->setObjectName(QStringLiteral("brand"));top->addWidget(brand);top->addStretch();
 auto *open=new QPushButton(tr("Open media"),root);connect(open,&QPushButton::clicked,this,&MainWindow::chooseFile);top->addWidget(open);auto *scanFolder=new QPushButton(tr("Add folder"),root);scanFolder->setToolTip(tr("Scan a folder and its subfolders into the Media Library"));connect(scanFolder,&QPushButton::clicked,this,&MainWindow::addFolderToLibrary);top->addWidget(scanFolder);
 auto *url=new QPushButton(tr("Open URL"),root);connect(url,&QPushButton::clicked,this,&MainWindow::openNetworkUrl);top->addWidget(url);
 auto *playlistButton=new QPushButton(tr("Playlist"),root);connect(playlistButton,&QPushButton::clicked,this,[this]{m_playlistDock->setVisible(!m_playlistDock->isVisible());});top->addWidget(playlistButton);
 auto *libraryButton=new QPushButton(tr("Library"),root);connect(libraryButton,&QPushButton::clicked,this,&MainWindow::showLibraryManager);top->addWidget(libraryButton);
 auto *favouriteButton=new QPushButton(tr("☆ Favourite"),root);m_favouriteButton=favouriteButton;connect(favouriteButton,&QPushButton::clicked,this,[this,favouriteButton]{if(m_currentMediaLocation.isEmpty())return;const bool added=m_library.toggleFavourite(m_currentMediaLocation);favouriteButton->setText(added?tr("★ Favourited"):tr("☆ Favourite"));for(const auto &refresh:m_pageRefreshers)if(refresh)refresh();if(m_favouriteButton)m_favouriteButton->setText(m_library.isFavourite(m_currentMediaLocation)?tr("★ Favourited"):tr("☆ Favourite"));});top->addWidget(favouriteButton);
 auto *profileBox=new QComboBox(root);profileBox->addItems(m_library.profiles());profileBox->setCurrentText(m_library.activeProfile());profileBox->setToolTip(tr("Active profile"));for(int i=0;i<profileBox->count();++i){const QString name=profileBox->itemText(i);QSettings metadata;metadata.beginGroup(QStringLiteral("profiles/metadata/")+name);const QString avatar=metadata.value(QStringLiteral("avatar")).toString();if(QFileInfo::exists(avatar))profileBox->setItemIcon(i,QIcon(avatar));const QString display=metadata.value(QStringLiteral("displayName"),name).toString();const QString bio=metadata.value(QStringLiteral("bio")).toString();profileBox->setItemData(i,bio.isEmpty()?display:display+QStringLiteral("\n")+bio,Qt::ToolTipRole);metadata.endGroup();}connect(profileBox,&QComboBox::currentTextChanged,this,[this](const QString &name){if(name==m_library.activeProfile())return;savePlaylist();m_library.setActiveProfile(name);m_playlistPaths.clear();m_playlistTitles.clear();m_playlistGroups.clear();m_playlistLogos.clear();m_playlistTvgIds.clear();m_playlist->clear();m_currentPlaylistRow=-1;loadPlaylist();for(const auto &refresh:m_pageRefreshers)if(refresh)refresh();if(m_favouriteButton)m_favouriteButton->setText(m_library.isFavourite(m_currentMediaLocation)?tr("★ Favourited"):tr("☆ Favourite"));});top->addWidget(profileBox);
 auto *newProfile=new QPushButton(tr("Profiles…"),root);connect(newProfile,&QPushButton::clicked,this,[this,profileBox]{QDialog dialog(this);dialog.setObjectName(QStringLiteral("profileManagerDialog"));dialog.setWindowTitle(tr("Manage profiles"));dialog.resize(520,440);dialog.setMinimumSize(480,400);auto *v=new QVBoxLayout(&dialog);v->setContentsMargins(18,18,18,18);v->setSpacing(12);auto *list=new QListWidget(&dialog);list->setObjectName(QStringLiteral("profileManagerList"));list->setIconSize(QSize(36,36));list->setSpacing(3);list->setSelectionMode(QAbstractItemView::SingleSelection);list->addItems(m_library.profiles());list->setCurrentRow(list->row(list->findItems(m_library.activeProfile(),Qt::MatchExactly).value(0)));v->addWidget(list);auto *buttons=new QHBoxLayout;auto *create=new QPushButton(tr("Create"),&dialog);create->setObjectName(QStringLiteral("profileCreateButton"));auto *use=new QPushButton(tr("Use selected"),&dialog);use->setObjectName(QStringLiteral("profileUseButton"));use->setDefault(true);auto *edit=new QPushButton(tr("Edit profile"),&dialog);auto *remove=new QPushButton(tr("Delete selected"),&dialog);remove->setObjectName(QStringLiteral("profileDeleteButton"));buttons->addWidget(create);buttons->addWidget(use);buttons->addWidget(edit);buttons->addWidget(remove);v->addLayout(buttons);auto refresh=[this,list]{list->clear();for(const QString &name:m_library.profiles()){auto *item=new QListWidgetItem(name,list);QSettings metadata;metadata.beginGroup(QStringLiteral("profiles/metadata/")+name);const QString avatar=metadata.value(QStringLiteral("avatar")).toString();if(QFileInfo::exists(avatar))item->setIcon(QIcon(avatar));const QString display=metadata.value(QStringLiteral("displayName"),name).toString();const QString bio=metadata.value(QStringLiteral("bio")).toString();item->setToolTip(bio.isEmpty()?display:display+QStringLiteral("\n")+bio);item->setSizeHint(QSize(0,54));metadata.endGroup();}auto found=list->findItems(m_library.activeProfile(),Qt::MatchExactly);if(!found.isEmpty())list->setCurrentItem(found.first());};refresh();
 auto *backupActions=new QHBoxLayout;auto *exportBackup=new QPushButton(tr("Export profile…"),&dialog);exportBackup->setObjectName(QStringLiteral("profileExportBackupButton"));auto *importBackup=new QPushButton(tr("Import profile…"),&dialog);importBackup->setObjectName(QStringLiteral("profileImportBackupButton"));backupActions->addWidget(exportBackup);backupActions->addWidget(importBackup);backupActions->addStretch();v->addLayout(backupActions);
 connect(exportBackup,&QPushButton::clicked,this,[this]{
  savePlaylist();
  const QString path=QFileDialog::getSaveFileName(this,tr("Export profile backup"),m_library.activeProfile()+QStringLiteral(".ipprofile"),tr("Infinity Player backup (*.ipprofile)"));if(path.isEmpty())return;
  if(!m_library.exportActiveProfileBackup(path)){QMessageBox::warning(this,tr("Export profile"),tr("The profile data is invalid or the backup could not be written."));return;}
  bool coversIncluded=true;int exportedCovers=0;qsizetype totalCoverBytes=0;
  QFile backupFile(path);
  if(!backupFile.open(QIODevice::ReadOnly)||backupFile.size()>20*1024*1024){coversIncluded=false;}
  QJsonObject backupObject;
  if(coversIncluded){QJsonParseError parseError;const QJsonDocument backupDoc=QJsonDocument::fromJson(backupFile.readAll(),&parseError);backupFile.close();if(parseError.error!=QJsonParseError::NoError||!backupDoc.isObject())coversIncluded=false;else backupObject=backupDoc.object();}
  QJsonArray coverArray;
  if(coversIncluded){
   for(const bool video:{false,true}){
    for(const QString &playlistName:m_library.savedPlaylistNames(video)){
     const QString coverPath=savedPlaylistArtworkPath(m_library.activeProfile(),playlistName,video);if(coverPath.isEmpty())continue;
     QFile coverFile(coverPath);if(!coverFile.open(QIODevice::ReadOnly)||coverFile.size()<=0||coverFile.size()>2*1024*1024){coversIncluded=false;break;}
     const QByteArray bytes=coverFile.readAll();coverFile.close();
     if(bytes.isEmpty()||totalCoverBytes+bytes.size()>8*1024*1024||coverArray.size()>=128){coversIncluded=false;break;}
     QJsonObject cover;cover.insert(QStringLiteral("type"),video?QStringLiteral("video"):QStringLiteral("audio"));cover.insert(QStringLiteral("name"),playlistName);cover.insert(QStringLiteral("pngBase64"),QString::fromLatin1(bytes.toBase64()));coverArray.append(cover);totalCoverBytes+=bytes.size();++exportedCovers;
    }
    if(!coversIncluded)break;
   }
  }
  if(coversIncluded){
   backupObject.insert(QStringLiteral("savedPlaylistCovers"),coverArray);const QByteArray updatedBytes=QJsonDocument(backupObject).toJson(QJsonDocument::Indented);
   if(updatedBytes.size()>20*1024*1024)coversIncluded=false;
   else{QSaveFile output(path);if(!output.open(QIODevice::WriteOnly)||output.write(updatedBytes)!=updatedBytes.size()||!output.commit()){output.cancelWriting();coversIncluded=false;}}
  }
  if(coversIncluded)QMessageBox::information(this,tr("Export profile"),tr("Profile backup exported with %1 custom playlist cover(s). Media files are not copied.").arg(exportedCovers));
  else QMessageBox::warning(this,tr("Export profile"),tr("The profile data backup was created, but custom playlist covers could not fit the 20 MiB backup / 8 MiB artwork limits and were omitted."));
 });
 connect(importBackup,&QPushButton::clicked,this,[this,list,profileBox,&refresh]{
  const QString path=QFileDialog::getOpenFileName(this,tr("Import Infinity Player profile"),QString(),tr("Infinity Player backup (*.ipprofile *.json);;All files (*)"));if(path.isEmpty())return;
  bool ok=false;const QString name=QInputDialog::getText(this,tr("Import profile"),tr("New profile name (existing profiles are never overwritten):"),QLineEdit::Normal,QString(),&ok).trimmed();if(!ok||name.isEmpty())return;
  QJsonArray savedCoverEntries;QFile backupInput(path);if(backupInput.open(QIODevice::ReadOnly)&&backupInput.size()>0&&backupInput.size()<=20*1024*1024){QJsonParseError coverParseError;const QJsonDocument coverDoc=QJsonDocument::fromJson(backupInput.readAll(),&coverParseError);if(coverParseError.error==QJsonParseError::NoError&&coverDoc.isObject())savedCoverEntries=coverDoc.object().value(QStringLiteral("savedPlaylistCovers")).toArray();backupInput.close();}
  savePlaylist();
  if(!m_library.importProfileBackup(path,name)){QMessageBox::warning(this,tr("Import profile"),tr("The backup is invalid, too large, uses an existing profile name, or could not be safely imported."));return;}
  int restoredCovers=0;qsizetype restoredCoverBytes=0;QSet<QString> restoredCoverKeys;
  if(savedCoverEntries.size()<=128){
   for(const QJsonValue &value:savedCoverEntries){
    if(!value.isObject())continue;
    const QJsonObject cover=value.toObject();const QString type=cover.value(QStringLiteral("type")).toString();const bool video=type==QStringLiteral("video");if(type!=QStringLiteral("video")&&type!=QStringLiteral("audio"))continue;
    const QString playlistName=cover.value(QStringLiteral("name")).toString();if(playlistName.isEmpty()||playlistName.size()>128)continue;
    const QString identity=(video?QStringLiteral("video:"):QStringLiteral("audio:"))+playlistName.toCaseFolded();if(restoredCoverKeys.contains(identity))continue;
    const QString encoded=cover.value(QStringLiteral("pngBase64")).toString();if(encoded.isEmpty()||encoded.size()>3*1024*1024)continue;
    const QByteArray bytes=QByteArray::fromBase64(encoded.toLatin1(),QByteArray::AbortOnBase64DecodingErrors);if(bytes.isEmpty()||bytes.size()>2*1024*1024||restoredCoverBytes+bytes.size()>8*1024*1024)continue;
    const QStringList savedNames=m_library.savedPlaylistNames(video);if(!savedNames.contains(playlistName,Qt::CaseInsensitive))continue;
    if(saveSavedPlaylistArtworkBytes(bytes,name,playlistName,video)){++restoredCovers;restoredCoverBytes+=bytes.size();restoredCoverKeys.insert(identity);}
   }
  }
  m_playlistPaths.clear();m_playlistTitles.clear();m_playlistGroups.clear();m_playlistLogos.clear();m_playlistTvgIds.clear();m_playlist->clear();m_currentPlaylistRow=-1;loadPlaylist();refresh();
  {QSignalBlocker blocker(profileBox);profileBox->clear();profileBox->addItems(m_library.profiles());for(int i=0;i<profileBox->count();++i){const QString profileName=profileBox->itemText(i);QSettings metadata;metadata.beginGroup(QStringLiteral("profiles/metadata/")+profileName);const QString avatar=metadata.value(QStringLiteral("avatar")).toString();if(QFileInfo::exists(avatar))profileBox->setItemIcon(i,QIcon(avatar));const QString display=metadata.value(QStringLiteral("displayName"),profileName).toString();const QString bio=metadata.value(QStringLiteral("bio")).toString();profileBox->setItemData(i,bio.isEmpty()?display:display+QStringLiteral("\n")+bio,Qt::ToolTipRole);metadata.endGroup();}profileBox->setCurrentText(name);}
  for(const auto &refreshPage:m_pageRefreshers)if(refreshPage)refreshPage();if(m_favouriteButton)m_favouriteButton->setText(m_library.isFavourite(m_currentMediaLocation)?tr("★ Favourited"):tr("☆ Favourite"));m_status->setText(tr("Imported profile: %1 · %2 playlist covers restored").arg(name).arg(restoredCovers));
 });
 connect(create,&QPushButton::clicked,&dialog,[this,profileBox,&refresh]{bool ok=false;const QString name=QInputDialog::getText(this,tr("Create profile"),tr("Profile name:"),QLineEdit::Normal,QString(),&ok).trimmed();if(ok&&!name.isEmpty()){savePlaylist();if(m_library.setActiveProfile(name)){m_playlistPaths.clear();m_playlistTitles.clear();m_playlistGroups.clear();m_playlistLogos.clear();m_playlistTvgIds.clear();m_playlist->clear();m_currentPlaylistRow=-1;loadPlaylist();for(const auto &refresh:m_pageRefreshers)if(refresh)refresh();if(m_favouriteButton)m_favouriteButton->setText(m_library.isFavourite(m_currentMediaLocation)?tr("★ Favourited"):tr("☆ Favourite"));{QSignalBlocker blocker(profileBox);profileBox->clear();profileBox->addItems(m_library.profiles());for(int i=0;i<profileBox->count();++i){const QString profileName=profileBox->itemText(i);QSettings metadata;metadata.beginGroup(QStringLiteral("profiles/metadata/")+profileName);const QString avatar=metadata.value(QStringLiteral("avatar")).toString();if(QFileInfo::exists(avatar))profileBox->setItemIcon(i,QIcon(avatar));const QString display=metadata.value(QStringLiteral("displayName"),profileName).toString();const QString bio=metadata.value(QStringLiteral("bio")).toString();profileBox->setItemData(i,bio.isEmpty()?display:display+QStringLiteral("\n")+bio,Qt::ToolTipRole);metadata.endGroup();}profileBox->setCurrentText(m_library.activeProfile());}}else{QMessageBox::warning(this,tr("Create profile"),tr("Profile names must be 1–64 characters and cannot contain slashes or control characters."));}refresh();}});connect(use,&QPushButton::clicked,&dialog,[this,list,profileBox,&dialog]{if(!list->currentItem())return;const QString name=list->currentItem()->text();if(name==m_library.activeProfile()){dialog.accept();return;}savePlaylist();m_library.setActiveProfile(name);m_playlistPaths.clear();m_playlistTitles.clear();m_playlistGroups.clear();m_playlistLogos.clear();m_playlistTvgIds.clear();m_playlist->clear();m_currentPlaylistRow=-1;loadPlaylist();for(const auto &refresh:m_pageRefreshers)if(refresh)refresh();if(m_favouriteButton)m_favouriteButton->setText(m_library.isFavourite(m_currentMediaLocation)?tr("★ Favourited"):tr("☆ Favourite"));{QSignalBlocker blocker(profileBox);profileBox->clear();profileBox->addItems(m_library.profiles());for(int i=0;i<profileBox->count();++i){const QString profileName=profileBox->itemText(i);QSettings metadata;metadata.beginGroup(QStringLiteral("profiles/metadata/")+profileName);const QString avatar=metadata.value(QStringLiteral("avatar")).toString();if(QFileInfo::exists(avatar))profileBox->setItemIcon(i,QIcon(avatar));const QString display=metadata.value(QStringLiteral("displayName"),profileName).toString();const QString bio=metadata.value(QStringLiteral("bio")).toString();profileBox->setItemData(i,bio.isEmpty()?display:display+QStringLiteral("\n")+bio,Qt::ToolTipRole);metadata.endGroup();}profileBox->setCurrentText(name);}dialog.accept();});connect(edit,&QPushButton::clicked,&dialog,[this,list,profileBox]{if(!list->currentItem())return;const QString selected=list->currentItem()->text();QSettings settings;settings.beginGroup(QStringLiteral("profiles/metadata/")+selected);QDialog editor(this);editor.setObjectName(QStringLiteral("profileEditorDialog"));editor.setWindowTitle(tr("Edit profile — %1").arg(selected));editor.resize(480,340);auto *form=new QFormLayout(&editor);auto *displayName=new QLineEdit(settings.value(QStringLiteral("displayName"),selected).toString(),&editor);displayName->setMaxLength(64);auto *avatar=new QLineEdit(settings.value(QStringLiteral("avatar"),QString()).toString(),&editor);auto *bio=new QPlainTextEdit(&editor);bio->setPlainText(settings.value(QStringLiteral("bio"),QString()).toString());bio->setMaximumHeight(110);bio->setPlaceholderText(tr("A short profile bio (maximum 2048 characters)"));auto *browse=new QPushButton(tr("Browse…"),&editor);auto *avatarRow=new QHBoxLayout;avatarRow->addWidget(avatar,1);avatarRow->addWidget(browse);form->addRow(tr("Display name"),displayName);form->addRow(tr("Avatar image"),avatarRow);form->addRow(tr("Bio"),bio);auto *buttons=new QDialogButtonBox(QDialogButtonBox::Save|QDialogButtonBox::Cancel,&editor);form->addRow(buttons);connect(browse,&QPushButton::clicked,&editor,[avatar,&editor]{const QString file=QFileDialog::getOpenFileName(&editor,tr("Choose profile image"),avatar->text(),tr("Images (*.png *.jpg *.jpeg *.webp *.bmp)"));if(!file.isEmpty())avatar->setText(file);});connect(buttons,&QDialogButtonBox::accepted,&editor,&QDialog::accept);connect(buttons,&QDialogButtonBox::rejected,&editor,&QDialog::reject);if(editor.exec()==QDialog::Accepted){const QString bioText=bio->toPlainText().trimmed();if(bioText.size()>2048){QMessageBox::warning(this,tr("Edit profile"),tr("Profile bio must not exceed 2048 characters."));settings.endGroup();return;}const QString imagePath=avatar->text().trimmed();if(!imagePath.isEmpty()&&!QFileInfo::exists(imagePath)){QMessageBox::warning(this,tr("Edit profile"),tr("The selected avatar file does not exist."));settings.endGroup();return;}QString storedAvatar;if(!imagePath.isEmpty()){const QString avatarDir=QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)+QStringLiteral("/profile-avatars");if(!QDir().mkpath(avatarDir)){QMessageBox::warning(this,tr("Edit profile"),tr("Could not create the profile image folder."));settings.endGroup();return;}const QByteArray avatarHash=QCryptographicHash::hash(selected.toUtf8(),QCryptographicHash::Sha256).toHex().left(16);const QString destination=avatarDir+QLatin1Char('/')+QString::fromLatin1(avatarHash)+QStringLiteral(".png");if(!ProfileAssetStore::saveValidatedAvatar(imagePath,destination)){QMessageBox::warning(this,tr("Edit profile"),tr("The avatar must be a valid image no larger than 8 MiB, 4096×4096 pixels and 16 megapixels. It will be saved as a 512-pixel PNG."));settings.endGroup();return;}storedAvatar=destination;}settings.setValue(QStringLiteral("displayName"),displayName->text().trimmed().isEmpty()?selected:displayName->text().trimmed());settings.setValue(QStringLiteral("avatar"),storedAvatar);settings.setValue(QStringLiteral("bio"),bioText);settings.sync();const QString savedDisplay=settings.value(QStringLiteral("displayName"),selected).toString();const QString savedBio=settings.value(QStringLiteral("bio")).toString();const QIcon savedAvatar=QFileInfo::exists(storedAvatar)?QIcon(storedAvatar):QIcon();list->currentItem()->setIcon(savedAvatar);list->currentItem()->setToolTip(savedBio.isEmpty()?savedDisplay:savedDisplay+QStringLiteral("\n")+savedBio);const int profileIndex=profileBox->findText(selected);if(profileIndex>=0){profileBox->setItemIcon(profileIndex,savedAvatar);profileBox->setItemData(profileIndex,savedBio.isEmpty()?savedDisplay:savedDisplay+QStringLiteral("\n")+savedBio,Qt::ToolTipRole);}}settings.endGroup();});connect(remove,&QPushButton::clicked,&dialog,[this,list,profileBox,&refresh]{if(!list->currentItem())return;const QString name=list->currentItem()->text();if(name==QStringLiteral("Default")){QMessageBox::information(this,tr("Profiles"),tr("The Default profile cannot be deleted."));return;}if(QMessageBox::question(this,tr("Delete profile"),tr("Delete profile %1 and its saved library, history, favourites and playlist?").arg(name))!=QMessageBox::Yes)return;const bool wasActive=name==m_library.activeProfile();if(wasActive)savePlaylist();if(m_library.removeProfile(name)){clearSavedPlaylistArtworkForProfile(name);if(wasActive){m_playlistPaths.clear();m_playlistTitles.clear();m_playlistGroups.clear();m_playlistLogos.clear();m_playlistTvgIds.clear();m_playlist->clear();m_currentPlaylistRow=-1;loadPlaylist();for(const auto &refresh:m_pageRefreshers)if(refresh)refresh();if(m_favouriteButton)m_favouriteButton->setText(m_library.isFavourite(m_currentMediaLocation)?tr("★ Favourited"):tr("☆ Favourite"));{QSignalBlocker blocker(profileBox);profileBox->clear();profileBox->addItems(m_library.profiles());for(int i=0;i<profileBox->count();++i){const QString profileName=profileBox->itemText(i);QSettings metadata;metadata.beginGroup(QStringLiteral("profiles/metadata/")+profileName);const QString avatar=metadata.value(QStringLiteral("avatar")).toString();if(QFileInfo::exists(avatar))profileBox->setItemIcon(i,QIcon(avatar));const QString display=metadata.value(QStringLiteral("displayName"),profileName).toString();const QString bio=metadata.value(QStringLiteral("bio")).toString();profileBox->setItemData(i,bio.isEmpty()?display:display+QStringLiteral("\n")+bio,Qt::ToolTipRole);metadata.endGroup();}profileBox->setCurrentText(m_library.activeProfile());}}}refresh();});auto *close=new QPushButton(tr("Close"),&dialog);connect(close,&QPushButton::clicked,&dialog,&QDialog::accept);v->addWidget(close);dialog.exec();});top->addWidget(newProfile);
  QWidget *legacyControls[]={brandIcon,brand,open,scanFolder,url,playlistButton,libraryButton,favouriteButton};for(QWidget *legacyControl:legacyControls)legacyControl->hide();
 auto *eq=new QPushButton(tr("Equalizer"),root);connect(eq,&QPushButton::clicked,this,&MainWindow::openEqualizer);top->addWidget(eq);
 auto *mini=new QPushButton(tr("Mini Player"),root);mini->setToolTip(tr("Open a compact always-on-top video player"));connect(mini,&QPushButton::clicked,this,&MainWindow::openMiniPlayer);top->addWidget(mini);auto *full=new QPushButton(tr("Fullscreen"),root);connect(full,&QPushButton::clicked,this,&MainWindow::toggleFullscreen);top->addWidget(full);layout->addLayout(top);
 m_videoViewport=new QWidget(root);m_videoViewport->setObjectName(QStringLiteral("videoViewport"));m_videoViewport->setAttribute(Qt::WA_StyledBackground,true);m_videoViewport->setMinimumHeight(300);m_videoViewport->setMouseTracking(true);layout->addWidget(m_videoViewport,1);
  m_videoSurface=new QWidget(m_videoViewport);m_videoSurface->setObjectName(QStringLiteral("videoSurface"));m_videoSurface->setAttribute(Qt::WA_NativeWindow);m_videoSurface->setMouseTracking(true);m_videoSurface->setGeometry(m_videoViewport->rect());
  m_gestureHud=new QLabel(m_videoViewport);m_gestureHud->setObjectName(QStringLiteral("gestureHud"));m_gestureHud->setAlignment(Qt::AlignCenter);m_gestureHud->setAttribute(Qt::WA_NativeWindow,true);m_gestureHud->setAttribute(Qt::WA_TransparentForMouseEvents,true);m_gestureHud->setStyleSheet(QStringLiteral("QLabel#gestureHud{background:rgba(8,10,18,0.82);color:white;border:1px solid rgba(255,255,255,0.32);border-radius:16px;padding:12px 18px;font-size:15px;font-weight:800;}"));m_gestureHud->hide();
  m_gestureHudTimer=new QTimer(this);m_gestureHudTimer->setSingleShot(true);connect(m_gestureHudTimer,&QTimer::timeout,m_gestureHud,&QWidget::hide);
 auto *nowPlayingExtras=new QHBoxLayout; m_artworkLabel=new QLabel(root);m_artworkLabel->setFixedSize(88,88);m_artworkLabel->setAlignment(Qt::AlignCenter);m_artworkLabel->setText(tr("Artwork"));m_artworkLabel->setStyleSheet(QStringLiteral("background:rgba(127,127,127,0.12);border-radius:8px;"));nowPlayingExtras->addWidget(m_artworkLabel);
 m_lyricsLabel=new QLabel(tr("Lyrics will appear here when a matching .lrc file is found."),root);m_lyricsLabel->setObjectName(QStringLiteral("lyricsCuePanel"));m_lyricsLabel->setTextFormat(Qt::RichText);m_lyricsLabel->setWordWrap(true);m_lyricsLabel->setAlignment(Qt::AlignCenter);m_lyricsLabel->setMinimumHeight(112);m_lyricsLabel->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Preferred);nowPlayingExtras->addWidget(m_lyricsLabel,1);auto *loadLyrics=new QPushButton(tr("Load lyrics…"),root);loadLyrics->setToolTip(tr("Choose synchronized .lrc/.srt/.vtt or plain-text lyrics for local or online playback"));connect(loadLyrics,&QPushButton::clicked,this,&MainWindow::chooseLyricsFile);nowPlayingExtras->addWidget(loadLyrics);auto *onlineLyrics=new QPushButton(tr("Find online…"),root);onlineLyrics->setToolTip(tr("Search LRCLIB and load synchronized or plain-text lyrics"));connect(onlineLyrics,&QPushButton::clicked,this,&MainWindow::findOnlineLyrics);nowPlayingExtras->addWidget(onlineLyrics);layout->addLayout(nowPlayingExtras);
 m_lyricsTimer=new QTimer(this);m_lyricsTimer->setInterval(250);connect(m_lyricsTimer,&QTimer::timeout,this,&MainWindow::refreshSynchronizedLyrics);m_lyricsTimer->start();
 m_seek=new WaveSeekSlider(Qt::Horizontal,root);m_seek->setMotionMode(QSettings().value(QStringLiteral("appearance/motion"),QStringLiteral("full")).toString());m_seek->setRange(0,1000);connect(m_seek,&QSlider::sliderPressed,this,[this]{m_userSeeking=true;});
 connect(m_seek,&QSlider::sliderReleased,this,[this]{if(m_media->duration()>0)m_media->seek(m_media->duration()*m_seek->value()/1000);m_userSeeking=false;});layout->addWidget(m_seek);
 auto *controls=new QHBoxLayout;auto *play=new QPushButton(tr("Play"),root);auto *pause=new QPushButton(tr("Pause"),root);auto *stop=new QPushButton(tr("Stop"),root);
 connect(play,&QPushButton::clicked,m_media,&MediaController::play);connect(pause,&QPushButton::clicked,m_media,&MediaController::pause);connect(stop,&QPushButton::clicked,this,[this]{m_media->stop();if(m_eqTestSignalActive)cleanupEqualizerTestSignal(500);});
 controls->addWidget(play);controls->addWidget(pause);controls->addWidget(stop);m_timeLabel=new QLabel(QStringLiteral("00:00 / 00:00"),root);controls->addWidget(m_timeLabel);controls->addStretch();
 controls->addWidget(new QLabel(tr("Video"),root));m_videoTracks=new QComboBox(root);m_videoTracks->setMinimumWidth(90);connect(m_videoTracks,qOverload<int>(&QComboBox::activated),this,[this](int i){if(i>=0)m_media->selectVideoTrack(m_videoTracks->itemData(i).toInt());});controls->addWidget(m_videoTracks);
 controls->addWidget(new QLabel(tr("Audio"),root));m_audioTracks=new QComboBox(root);m_audioTracks->setMinimumWidth(90);connect(m_audioTracks,qOverload<int>(&QComboBox::activated),this,[this](int i){if(i>=0)m_media->selectAudioTrack(m_audioTracks->itemData(i).toInt());});controls->addWidget(m_audioTracks);
 controls->addWidget(new QLabel(tr("Subs"),root));m_subtitleTracks=new QComboBox(root);m_subtitleTracks->setMinimumWidth(90);connect(m_subtitleTracks,qOverload<int>(&QComboBox::activated),this,[this](int i){if(i<0)return;const int trackId=m_subtitleTracks->itemData(i).toInt();m_media->selectSubtitleTrack(trackId);const QUrl current(m_currentMediaLocation);const QString host=current.host().toLower();const QString scheme=current.scheme().toLower();const bool youtube=host==QStringLiteral("youtu.be")||host==QStringLiteral("youtube.com")||host.endsWith(QStringLiteral(".youtube.com"))||host==QStringLiteral("youtube-nocookie.com")||host.endsWith(QStringLiteral(".youtube-nocookie.com"));const bool onlineSource=youtube||scheme==QStringLiteral("http")||scheme==QStringLiteral("https");if(youtube&&trackId<0){m_youtubeCaptionsEnabled=false;QSettings().setValue(QStringLiteral("online/youtubeCaptions"),false);}if(m_onlineCcButton){QSignalBlocker blocker(m_onlineCcButton);m_onlineCcButton->setChecked(onlineSource&&trackId>=0);}});
 controls->addWidget(m_subtitleTracks);
 m_onlineCcButton=new QPushButton(tr("CC"),root);m_onlineCcButton->setObjectName(QStringLiteral("onlineCcButton"));m_onlineCcButton->setCheckable(true);m_onlineCcButton->setEnabled(false);m_onlineCcButton->setToolTip(tr("Toggle YouTube captions or embedded captions for online IPTV streams. Use Load subtitle for offline subtitle files."));connect(m_onlineCcButton,&QPushButton::toggled,this,[this](bool enabled){const QUrl current(m_currentMediaLocation);const QString host=current.host().toLower();const QString scheme=current.scheme().toLower();const bool youtube=host==QStringLiteral("youtu.be")||host==QStringLiteral("youtube.com")||host.endsWith(QStringLiteral(".youtube.com"))||host==QStringLiteral("youtube-nocookie.com")||host.endsWith(QStringLiteral(".youtube-nocookie.com"));if(youtube){m_youtubeCaptionsEnabled=enabled;QSettings().setValue(QStringLiteral("online/youtubeCaptions"),enabled);if(enabled)fetchYouTubeSubtitles(m_currentMediaLocation);else m_media->selectSubtitleTrack(-1);return;}if(scheme==QStringLiteral("http")||scheme==QStringLiteral("https")){if(!enabled){m_media->selectSubtitleTrack(-1);return;}const auto available=m_media->subtitleTracks();for(const auto &track:available){if(track.first>=0){m_media->selectSubtitleTrack(track.first);return;}}QSignalBlocker blocker(m_onlineCcButton);m_onlineCcButton->setChecked(false);m_status->setText(tr("This IPTV stream has no embedded caption track."));return;}if(enabled){QSignalBlocker blocker(m_onlineCcButton);m_onlineCcButton->setChecked(false);m_status->setText(tr("CC is for YouTube and online IPTV. Use Load subtitle for offline media."));}});
 controls->addWidget(m_onlineCcButton);
 auto *loadSubs=new QPushButton(tr("Load subtitle"),root);connect(loadSubs,&QPushButton::clicked,this,&MainWindow::chooseSubtitle);controls->addWidget(loadSubs);
 m_speed=new QComboBox(root);for(const auto &rate:{0.5,0.75,1.0,1.25,1.5,2.0})m_speed->addItem(QString::number(rate,'g',3)+QStringLiteral("x"),rate);m_speed->setCurrentIndex(2);
 connect(m_speed,qOverload<int>(&QComboBox::activated),this,[this](int i){m_media->setPlaybackRate(m_speed->itemData(i).toFloat());});controls->addWidget(m_speed);
 controls->addWidget(new QLabel(tr("Vol"),root));auto *volume=new QSlider(Qt::Horizontal,root);volume->setRange(0,100);volume->setValue(m_currentVolume);volume->setMaximumWidth(90);m_volumeSliders.append(volume);connect(volume,&QSlider::valueChanged,this,&MainWindow::setMasterVolume);setMasterVolume(volume->value());controls->addWidget(volume);layout->addLayout(controls);
 auto *videoOptions=new QHBoxLayout;
 videoOptions->addWidget(new QLabel(tr("Screen"),root));auto *displayMode=new QComboBox(root);
 displayMode->addItem(tr("Fit"),QStringLiteral("fit"));displayMode->addItem(tr("Fill"),QStringLiteral("fill"));displayMode->addItem(tr("Stretch"),QStringLiteral("stretch"));
 displayMode->setToolTip(tr("Fit keeps the source aspect ratio; Fill crops to the viewport; Stretch forces the viewport aspect ratio."));
 displayMode->setCurrentIndex(qMax(0,displayMode->findData(QSettings().value(QStringLiteral("video/displayMode"),QStringLiteral("fit")).toString())));
 connect(displayMode,qOverload<int>(&QComboBox::activated),this,[this,displayMode](int index){QSettings().setValue(QStringLiteral("video/displayMode"),displayMode->itemData(index).toString());applyVideoDisplayMode();});
 videoOptions->addWidget(displayMode);
 videoOptions->addWidget(new QLabel(tr("Zoom"),root));
 auto *zoom=new QSlider(Qt::Horizontal,root);zoom->setRange(0,400);zoom->setSingleStep(10);zoom->setPageStep(50);zoom->setValue(qBound(0,QSettings().value(QStringLiteral("video/zoom"),0).toInt(),400));zoom->setToolTip(tr("0 = automatic fit; 100 = 1x; 200 = 2x; step = 0.1x"));zoom->setMaximumWidth(150);
 connect(zoom,&QSlider::valueChanged,this,[this](int value){applyVideoZoom(value);});applyVideoZoom(zoom->value());videoOptions->addWidget(zoom);
 auto *zoomReset=new QPushButton(tr("Reset zoom"),root);connect(zoomReset,&QPushButton::clicked,this,[zoom]{zoom->setValue(0);});videoOptions->addWidget(zoomReset);
 auto *stretchButton=new QPushButton(tr("4-Side Stretch…"),root);stretchButton->setToolTip(tr("Independently scale and offset the top, bottom, left and right video edges. Values are saved per PC."));
 connect(stretchButton,&QPushButton::clicked,this,[this,zoom]{
  QDialog dialog(this);dialog.setWindowTitle(tr("Video Zoom & 4-Side Stretch"));dialog.resize(560,420);auto *form=new QFormLayout(&dialog);
  auto *description=new QLabel(tr("Adjust each edge independently. Changes preview immediately in the clipped video viewport and persist after restart."),&dialog);description->setWordWrap(true);form->addRow(description);
  const QStringList sides{QStringLiteral("top"),QStringLiteral("bottom"),QStringLiteral("left"),QStringLiteral("right")};
  const QStringList keys{QStringLiteral("t"),QStringLiteral("b"),QStringLiteral("l"),QStringLiteral("r")};
  for(int index=0;index<sides.size();++index){
   const QString side=sides.at(index),key=keys.at(index);auto *row=new QWidget(&dialog);auto *rowLayout=new QHBoxLayout(row);rowLayout->setContentsMargins(0,0,0,0);
   auto *slider=new QSlider(Qt::Horizontal,row);slider->setRange(-500,1000);slider->setSingleStep(1);slider->setPageStep(10);slider->setValue(qBound(-500,qRound(QSettings().value(QStringLiteral("video/stretch/")+key,0.0).toDouble()*10.0),1000));
   auto *value=new QLabel(QStringLiteral("0.0%"),row);value->setMinimumWidth(58);value->setAlignment(Qt::AlignRight|Qt::AlignVCenter);rowLayout->addWidget(slider,1);rowLayout->addWidget(value);
   value->setText(QStringLiteral("%1%").arg(static_cast<double>(slider->value())/10.0,0,'f',1));
   connect(slider,&QSlider::valueChanged,&dialog,[this,key,value](int raw){const double percent=static_cast<double>(raw)/10.0;QSettings().setValue(QStringLiteral("video/stretch/")+key,percent);value->setText(QStringLiteral("%1%").arg(percent,0,'f',1));applyVideoTransform();});
   form->addRow(tr("%1 Edge").arg(side.left(1).toUpper()+side.mid(1)),row);
  }
  auto *buttons=new QHBoxLayout;auto *reset=new QPushButton(tr("Reset 100%"),&dialog);auto *close=new QPushButton(tr("Close"),&dialog);buttons->addWidget(reset);buttons->addStretch();buttons->addWidget(close);form->addRow(buttons);
  connect(reset,&QPushButton::clicked,&dialog,[this,&dialog,zoom]{QSettings settings;for(const QString &key:{QStringLiteral("t"),QStringLiteral("b"),QStringLiteral("l"),QStringLiteral("r")})settings.setValue(QStringLiteral("video/stretch/")+key,0.0);zoom->setValue(0);applyVideoTransform();dialog.accept();});
  connect(close,&QPushButton::clicked,&dialog,&QDialog::accept);dialog.exec();
 });videoOptions->addWidget(stretchButton);
 videoOptions->addWidget(new QLabel(tr("Aspect"),root));auto *aspect=new QComboBox(root);
 aspect->addItem(tr("Auto"),QString());aspect->addItem("16:9","16:9");aspect->addItem("4:3","4:3");aspect->addItem("1:1","1:1");aspect->addItem("21:9","21:9");aspect->setCurrentIndex(qMax(0,aspect->findData(QSettings().value(QStringLiteral("video/aspectRatio"),QString()).toString())));
 connect(aspect,qOverload<int>(&QComboBox::activated),this,[this,aspect](int i){QSettings().setValue(QStringLiteral("video/aspectRatio"),aspect->itemData(i).toString());applyVideoDisplayMode();});videoOptions->addWidget(aspect);
 videoOptions->addWidget(new QLabel(tr("Crop"),root));auto *crop=new QComboBox(root);
 crop->addItem(tr("Off"),QString());crop->addItem("16:9","16:9");crop->addItem("4:3","4:3");crop->addItem("1:1","1:1");crop->addItem("21:9","21:9");crop->setCurrentIndex(qMax(0,crop->findData(QSettings().value(QStringLiteral("video/cropGeometry"),QString()).toString())));
 connect(crop,qOverload<int>(&QComboBox::activated),this,[this,crop](int i){QSettings().setValue(QStringLiteral("video/cropGeometry"),crop->itemData(i).toString());applyVideoDisplayMode();});videoOptions->addWidget(crop);applyVideoDisplayMode();videoOptions->addStretch();layout->addLayout(videoOptions);
 auto collectFullscreenControls=[this](QLayout *controlsLayout){for(int i=0;i<controlsLayout->count();++i){QWidget *widget=controlsLayout->itemAt(i)->widget();if(!widget)continue;m_fullscreenControls.append(widget);widget->setMouseTracking(true);widget->installEventFilter(this);}};
 collectFullscreenControls(top);collectFullscreenControls(controls);collectFullscreenControls(videoOptions);m_fullscreenControls.append(m_seek);m_seek->setMouseTracking(true);m_seek->installEventFilter(this);root->setMouseTracking(true);root->installEventFilter(this);if(m_videoViewport){m_videoViewport->setMouseTracking(true);m_videoViewport->installEventFilter(this);}m_videoSurface->setMouseTracking(true);m_videoSurface->installEventFilter(this);
 m_fullscreenHideTimer=new QTimer(this);m_fullscreenHideTimer->setSingleShot(true);connect(m_fullscreenHideTimer,&QTimer::timeout,this,&MainWindow::hideFullscreenControls);
 m_reconnectTimer=new QTimer(this);m_reconnectTimer->setSingleShot(true);connect(m_reconnectTimer,&QTimer::timeout,this,[this]{const QString location=m_currentMediaLocation;const QUrl url(location);if((url.scheme()!=QStringLiteral("http")&&url.scheme()!=QStringLiteral("https"))||!url.path().toLower().endsWith(QStringLiteral(".m3u8"))){m_reconnectAttempts=0;return;}m_status->setText(tr("Reconnecting IPTV stream · attempt %1/3").arg(m_reconnectAttempts));const bool opened=m_media->open(location);if(!opened&&!m_reconnectTimer->isActive())scheduleNetworkReconnect(tr("The IPTV stream could not be reopened."));});
 m_status=new QLabel(tr("Native playback shell — awaiting media"),root);m_status->setObjectName(QStringLiteral("status"));layout->addWidget(m_status);m_fullscreenControls.append(m_status);m_status->setMouseTracking(true);m_status->installEventFilter(this);
 m_pages=new QStackedWidget(this);m_pages->setObjectName(QStringLiteral("nativePages"));m_pages->setAttribute(Qt::WA_StyledBackground,true);m_pages->addWidget(root);
  // Per-page fade effects are assigned only to non-video pages during navigation.
 m_mediaTagWatcher=new QFutureWatcher<QHash<QString,MediaTagReader::Tags>>(this);
 connect(m_mediaTagWatcher,&QFutureWatcher<QHash<QString,MediaTagReader::Tags>>::finished,this,[this]{
  const QHash<QString,MediaTagReader::Tags> parsed=m_mediaTagWatcher->result();
  if(m_pendingMediaTagProfile==m_library.activeProfile()){
   for(auto it=m_pendingMediaTagStamps.cbegin();it!=m_pendingMediaTagStamps.cend();++it){
    m_mediaTagStamps.insert(it.key(),it.value());
    m_mediaTagIndex.remove(it.key());
   }
   for(auto it=parsed.cbegin();it!=parsed.cend();++it)m_mediaTagIndex.insert(it.key(),it.value());
   if(m_status)m_status->setText(tr("Read artist/album tags from %1 local files").arg(m_pendingMediaTagStamps.size()));
  }else if(m_status){
   m_status->setText(tr("Media profile changed; discarded outdated tag-index results."));
  }
  m_pendingMediaTagStamps.clear();m_pendingMediaTagProfile.clear();m_mediaTagIndexBusy=false;
  for(const auto &refresh:m_pageRefreshers)if(refresh)refresh();
 });
 auto makeMediaListPage=[this](const QString &heading,const std::function<QStringList()> &source,const std::function<bool(const QString&)> &accept){
  auto *page=new QWidget(m_pages);page->setObjectName(QStringLiteral("mediaLibraryPage"));auto *v=new QVBoxLayout(page);v->setContentsMargins(18,14,18,18);v->setSpacing(12);auto *title=new QLabel(heading,page);title->setObjectName(QStringLiteral("pageHeading"));v->addWidget(title);
  auto *search=new QLineEdit(page);search->setObjectName(QStringLiteral("pageSearch"));search->setClearButtonEnabled(true);search->setPlaceholderText(heading==tr("Master Search")?tr("Search library, recently played and favourites…"):tr("Filter media…"));v->addWidget(search);
  QComboBox *scopeFilter=nullptr,*typeFilter=nullptr,*sortFilter=nullptr,*folderFilter=nullptr,*audioBrowseFilter=nullptr;QButtonGroup *typeChipGroup=nullptr;QLabel *resultsLabel=nullptr;
  if(heading==tr("Master Search")){
   auto *filters=new QHBoxLayout;filters->setObjectName(QStringLiteral("mediaFilterLayout"));
   scopeFilter=new QComboBox(page);scopeFilter->addItem(tr("All sources"),"all");scopeFilter->addItem(tr("Library"),"library");scopeFilter->addItem(tr("Recently played"),"recent");scopeFilter->addItem(tr("Favourites"),"favourites");
   typeFilter=new QComboBox(page);typeFilter->addItem(tr("All media"),"all");typeFilter->addItem(tr("Audio"),"audio");typeFilter->addItem(tr("Video"),"video");typeFilter->addItem(tr("Other"),"other");typeFilter->addItem(tr("Playlists"),"playlists");typeFilter->addItem(tr("Artists & Albums"),"artists");typeFilter->hide();
   sortFilter=new QComboBox(page);sortFilter->addItem(tr("Default order"),"default");sortFilter->addItem(tr("Name A–Z"),"name-asc");sortFilter->addItem(tr("Name Z–A"),"name-desc");
   filters->addWidget(new QLabel(tr("Source"),page));filters->addWidget(scopeFilter,1);filters->addWidget(new QLabel(tr("Sort"),page));filters->addWidget(sortFilter,1);v->addLayout(filters);
   typeChipGroup=new QButtonGroup(page);typeChipGroup->setExclusive(true);
   auto *typeChipHost=new QWidget(page);auto *typeChips=new QHBoxLayout(typeChipHost);typeChips->setObjectName(QStringLiteral("searchTypeChipLayout"));typeChips->setContentsMargins(4,2,4,2);typeChips->setSpacing(8);
   const QVector<QPair<QString,QString>> chipOptions{{QStringLiteral("All"),QStringLiteral("all")},{QStringLiteral("Audio"),QStringLiteral("audio")},{QStringLiteral("Video"),QStringLiteral("video")},{QStringLiteral("Other"),QStringLiteral("other")},{QStringLiteral("Playlists"),QStringLiteral("playlists")},{QStringLiteral("Artists & Albums"),QStringLiteral("artists")}};
   for(int index=0;index<chipOptions.size();++index){
    auto *chip=new QPushButton(chipOptions.at(index).first,typeChipHost);chip->setCheckable(true);chip->setMinimumHeight(34);
    chip->setStyleSheet(QStringLiteral("QPushButton{border:1px solid palette(mid);border-radius:16px;padding:6px 16px;background:palette(base);color:palette(text);font-weight:600;}QPushButton:hover{border:1px solid palette(highlight);}QPushButton:checked{background:palette(highlight);color:palette(highlighted-text);border-color:palette(highlight);font-weight:800;}"));
    typeChipGroup->addButton(chip,index);typeChips->addWidget(chip);if(index==0)chip->setChecked(true);
   }
   typeChips->addStretch();
   auto *typeChipScroll=new QScrollArea(page);typeChipScroll->setObjectName(QStringLiteral("searchTypeChipScroll"));typeChipScroll->setWidgetResizable(false);typeChipScroll->setFrameShape(QFrame::NoFrame);
   typeChipScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);typeChipScroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);typeChipHost->adjustSize();typeChipScroll->setFixedHeight(52);typeChipScroll->setWidget(typeChipHost);v->addWidget(typeChipScroll);
   resultsLabel=new QLabel(page);resultsLabel->setObjectName(QStringLiteral("mediaResultsSummary"));resultsLabel->setStyleSheet(QStringLiteral("color:palette(mid);"));v->addWidget(resultsLabel);
  }else if(heading==tr("Audio Library")||heading==tr("Video Library")){
   auto *filters=new QHBoxLayout;filters->setObjectName(QStringLiteral("mediaFilterLayout"));
   folderFilter=new QComboBox(page);folderFilter->addItem(tr("All folders"),QString());
    if(heading==tr("Audio Library")){
     audioBrowseFilter=new QComboBox(page);audioBrowseFilter->addItem(tr("Tracks"),"tracks");audioBrowseFilter->addItem(tr("Artists"),"artists");audioBrowseFilter->addItem(tr("Albums"),"albums");
     filters->addWidget(new QLabel(tr("Browse"),page));filters->addWidget(audioBrowseFilter,1);
    }
   sortFilter=new QComboBox(page);sortFilter->addItem(tr("Default order"),"default");sortFilter->addItem(tr("Name A–Z"),"name-asc");sortFilter->addItem(tr("Name Z–A"),"name-desc");
   filters->addWidget(new QLabel(tr("Folder"),page));filters->addWidget(folderFilter,2);filters->addWidget(new QLabel(tr("Sort"),page));filters->addWidget(sortFilter,1);v->addLayout(filters);
   resultsLabel=new QLabel(page);resultsLabel->setObjectName(QStringLiteral("mediaResultsSummary"));resultsLabel->setStyleSheet(QStringLiteral("color:palette(mid);"));v->addWidget(resultsLabel);
  }
  const bool artworkGrid=heading==tr("Audio Library")||heading==tr("Video Library");
  const bool audioGrid=heading==tr("Audio Library");
  auto *list=new QListWidget(page);list->setObjectName(heading==tr("Master Search")?QStringLiteral("masterSearchResults"):heading==tr("Audio Library")?QStringLiteral("audioLibraryResults"):heading==tr("Video Library")?QStringLiteral("videoLibraryResults"):heading==tr("Recently Played")?QStringLiteral("recentlyPlayedResults"):heading==tr("Favourites")?QStringLiteral("favouritesResults"):QStringLiteral("libraryResults"));list->setAlternatingRowColors(true);list->setIconSize(QSize(44,44));
  if(artworkGrid){
   list->setViewMode(QListView::IconMode);list->setFlow(QListView::LeftToRight);list->setWrapping(true);
   list->setResizeMode(QListView::Adjust);list->setMovement(QListView::Static);list->setSpacing(12);
   list->setGridSize(audioGrid?QSize(184,178):QSize(210,158));
   list->setIconSize(audioGrid?QSize(132,112):QSize(174,98));
   list->setWordWrap(true);list->setTextElideMode(Qt::ElideRight);list->setUniformItemSizes(true);
   list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  }
  v->addWidget(list,1);
  auto *emptyState=new QLabel(tr("No matching media found. Try a different search or clear the filters."),page);emptyState->setAlignment(Qt::AlignCenter);emptyState->setStyleSheet(QStringLiteral("color:palette(mid);padding:18px;"));emptyState->setWordWrap(true);emptyState->setVisible(false);v->addWidget(emptyState);
  auto refresh=[this,heading,source,accept,list,search,scopeFilter,typeFilter,sortFilter,folderFilter,audioBrowseFilter,resultsLabel,emptyState,artworkGrid,audioGrid](){
    if(heading==tr("Master Search")){list->setObjectName(QStringLiteral("masterSearchResults"));list->setViewMode(QListView::ListMode);list->setIconSize(QSize(44,44));}
    else if(audioGrid){list->setObjectName(QStringLiteral("audioLibraryResults"));list->setViewMode(QListView::IconMode);list->setGridSize(QSize(184,178));list->setIconSize(QSize(132,112));}
   if(typeFilter&&typeFilter->currentData().toString()==QStringLiteral("playlists")){
    const QString query=search->text().trimmed();
    QVector<QPair<QString,bool>> matches;
    for(int videoType=0;videoType<2;++videoType){
     const bool video=videoType==1;
     for(const QString &name:m_library.savedPlaylistNames(video)){
      if(query.isEmpty()||name.contains(query,Qt::CaseInsensitive))matches.append(qMakePair(name,video));
     }
    }
    const QString playlistSort=sortFilter?sortFilter->currentData().toString():QStringLiteral("default");
    if(playlistSort==QStringLiteral("name-asc")||playlistSort==QStringLiteral("name-desc")){
     const bool descending=playlistSort==QStringLiteral("name-desc");
     std::stable_sort(matches.begin(),matches.end(),[descending](const auto &left,const auto &right){
      const int order=QString::compare(left.first,right.first,Qt::CaseInsensitive);
      return descending?order>0:order<0;
     });
    }
    list->clear();
    for(const auto &entry:matches){
     const QString typeLabel=entry.second?tr("Video playlist"):tr("Audio playlist");
     auto *item=new QListWidgetItem(typeLabel+QStringLiteral("  ·  ")+entry.first,list);
     item->setToolTip(tr("%1 playlist in the active profile").arg(typeLabel));
     item->setData(Qt::UserRole,entry.first);
     item->setData(Qt::UserRole+1,true);
     item->setData(Qt::UserRole+2,entry.second);
    }
    if(resultsLabel)resultsLabel->setText(tr("%1 saved playlist(s)").arg(matches.size()));
    const bool empty=matches.isEmpty();list->setVisible(!empty);emptyState->setVisible(empty);
    return;
   }
   QStringList candidates;
   const QString scope=scopeFilter?scopeFilter->currentData().toString():QStringLiteral("all");
   if(scope==QStringLiteral("library"))candidates=m_library.libraryItems();
   else if(scope==QStringLiteral("recent"))candidates=m_library.historyItems();
   else if(scope==QStringLiteral("favourites"))candidates=m_library.favouriteItems();
   else candidates=source();
   QStringList accepted;for(const QString &path:candidates)if(accept(path))accepted.append(path);
   if(folderFilter){
    const QString previousFolder=folderFilter->currentData().toString();
    const QStringList availableFolders=MediaLibraryQuery::folderScopes(accepted);
    QSignalBlocker folderBlocker(folderFilter);folderFilter->clear();folderFilter->addItem(tr("All folders"),QString());
    for(const QString &scope:availableFolders){const int index=folderFilter->count();folderFilter->addItem(MediaLibraryQuery::folderScopeLabel(scope),scope);folderFilter->setItemData(index,scope,Qt::ToolTipRole);}
    const int previousIndex=folderFilter->findData(previousFolder);folderFilter->setCurrentIndex(previousIndex>=0?previousIndex:0);
   }
   const QString kind=typeFilter?typeFilter->currentData().toString():QStringLiteral("all");
   const QString sort=sortFilter?sortFilter->currentData().toString():QStringLiteral("default");
   const QString folder=folderFilter?folderFilter->currentData().toString():QString();
    const QString audioBrowse=audioBrowseFilter?audioBrowseFilter->currentData().toString():QStringLiteral("tracks");
    if(audioGrid&&audioBrowse!=QStringLiteral("tracks")){
     const QStringList audioCandidates=MediaLibraryQuery::filterItems(accepted,QString(),QStringLiteral("audio"),QStringLiteral("default"),folder);
     ensureMediaTagIndex(audioCandidates);
     list->setObjectName(QStringLiteral("artistsAlbumGroups"));list->setViewMode(QListView::IconMode);list->setFlow(QListView::LeftToRight);list->setWrapping(true);
     list->setResizeMode(QListView::Adjust);list->setMovement(QListView::Static);list->setSpacing(12);list->setGridSize(QSize(184,166));
     list->setIconSize(QSize(112,96));list->setWordWrap(true);list->setTextElideMode(Qt::ElideRight);list->setUniformItemSizes(true);
     list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
     if(m_mediaTagIndexBusy){
      list->clear();list->setVisible(true);emptyState->setVisible(false);
      if(resultsLabel)resultsLabel->setText(tr("Reading local artist and album tags in the background…"));
      return;
     }
     QStringList matchingPaths;
      const QString needle=search->text().trimmed();
      const bool artistMode=audioBrowse==QStringLiteral("artists");
      for(const QString &path:audioCandidates){
       const auto tags=m_mediaTagIndex.value(path);
       if(tags.isEmpty())continue;
       const QString groupName=artistMode?tags.artist:tags.album;
       if(groupName.trimmed().isEmpty())continue;
       const QString searchable=artistMode?tags.artist:(tags.album+QLatin1Char(' ')+tags.artist);
       if(!needle.isEmpty()&&!searchable.contains(needle,Qt::CaseInsensitive)
          &&!tags.title.contains(needle,Qt::CaseInsensitive))continue;
       matchingPaths.append(path);
      }
      auto rows=MediaTagReader::groupLocalFiles(matchingPaths,m_mediaTagIndex,
       artistMode?MediaTagReader::GroupMode::Artist:MediaTagReader::GroupMode::Album);
      const bool descending=sort==QStringLiteral("name-desc");
      std::stable_sort(rows.begin(),rows.end(),[descending](const MediaTagReader::Group &left,const MediaTagReader::Group &right){
       const int order=QString::compare(left.label,right.label,Qt::CaseInsensitive);
       return descending?order>0:order<0;
      });
      list->clear();int groupArtworkChecks=0;
     for(const MediaTagReader::Group &group:rows){
      auto *item=new QListWidgetItem(tr("%1\n%2 · %3 tracks").arg(group.label,artistMode?tr("Artist"):tr("Album")).arg(group.paths.size()),list);
      item->setTextAlignment(Qt::AlignHCenter|Qt::AlignVCenter);item->setSizeHint(QSize(174,154));
      if(groupArtworkChecks<64&&!group.paths.isEmpty()){++groupArtworkChecks;const QIcon groupArtwork=localMediaArtworkIcon(group.paths.first(),QSize(112,96));if(!groupArtwork.isNull())item->setIcon(groupArtwork);}
      item->setToolTip(tr("Open this group to browse and queue its tagged tracks."));
      item->setData(Qt::UserRole,group.label);
      item->setData(Qt::UserRole+1,QStringLiteral("tag-group"));
      item->setData(Qt::UserRole+2,group.paths);
     }
     if(resultsLabel)resultsLabel->setText(artistMode?tr("%1 artist group(s)").arg(rows.size()):tr("%1 album group(s)").arg(rows.size()));
     const bool empty=rows.isEmpty();list->setVisible(!empty);emptyState->setVisible(empty);
     return;
    }
    if(artworkGrid)list->setViewMode(QListView::IconMode);
    else{list->setObjectName(QStringLiteral("masterSearchResults"));list->setViewMode(QListView::ListMode);list->setIconSize(QSize(44,44));}

   if(kind==QStringLiteral("artists")){
     list->setObjectName(QStringLiteral("searchArtistAlbumGroups"));list->setViewMode(QListView::IconMode);list->setFlow(QListView::LeftToRight);list->setWrapping(true);
     list->setResizeMode(QListView::Adjust);list->setMovement(QListView::Static);list->setSpacing(12);list->setGridSize(QSize(184,166));
     list->setIconSize(QSize(112,96));list->setWordWrap(true);list->setTextElideMode(Qt::ElideRight);list->setUniformItemSizes(true);
     list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    ensureMediaTagIndex(accepted);
    if(m_mediaTagIndexBusy){
     list->clear();list->setVisible(true);emptyState->setVisible(false);
     if(resultsLabel)resultsLabel->setText(tr("Reading local artist and album tags in the background…"));
     return;
    }
    QStringList matchingPaths;
     const QString needle=search->text().trimmed();
     for(const QString &path:accepted){
      if(!MediaLibraryQuery::matchesMediaType(path,QStringLiteral("audio")))continue;
      const auto tags=m_mediaTagIndex.value(path);
      if(tags.isEmpty())continue;
      if(!needle.isEmpty()&&!tags.title.contains(needle,Qt::CaseInsensitive)
         &&!tags.artist.contains(needle,Qt::CaseInsensitive)&&!tags.album.contains(needle,Qt::CaseInsensitive))
       continue;
      matchingPaths.append(path);
     }
     auto rows=MediaTagReader::groupLocalFiles(matchingPaths,m_mediaTagIndex,MediaTagReader::GroupMode::ArtistsAndAlbums);
     const bool descending=sort==QStringLiteral("name-desc");
     std::stable_sort(rows.begin(),rows.end(),[descending](const MediaTagReader::Group &left,const MediaTagReader::Group &right){
      const int order=QString::compare(left.label,right.label,Qt::CaseInsensitive);
      return descending?order>0:order<0;
     });
     list->clear();int artistGroups=0,albumGroups=0,searchGroupArtworkChecks=0;
    for(const MediaTagReader::Group &group:rows){
     const bool artistGroup=group.key.startsWith(QStringLiteral("artist|"));if(artistGroup)++artistGroups;else ++albumGroups;
     auto *item=new QListWidgetItem(tr("%1\n%2 · %3 tracks").arg(group.label,artistGroup?tr("Artist"):tr("Album")).arg(group.paths.size()),list);
     item->setTextAlignment(Qt::AlignHCenter|Qt::AlignVCenter);item->setSizeHint(QSize(174,154));
     if(searchGroupArtworkChecks<64&&!group.paths.isEmpty()){++searchGroupArtworkChecks;const QIcon groupArtwork=localMediaArtworkIcon(group.paths.first(),QSize(112,96));if(!groupArtwork.isNull())item->setIcon(groupArtwork);}
     item->setToolTip(tr("Open the group to browse its tagged media tracks."));
     item->setData(Qt::UserRole,group.label);
     item->setData(Qt::UserRole+1,QStringLiteral("tag-group"));
     item->setData(Qt::UserRole+2,group.paths);
    }
    if(resultsLabel)resultsLabel->setText(tr("%1 artist group(s) · %2 album group(s)").arg(artistGroups).arg(albumGroups));
    const bool empty=rows.isEmpty();list->setVisible(!empty);emptyState->setVisible(empty);
    return;
   }
   const QStringList filtered=MediaLibraryQuery::filterItems(accepted,search->text(),kind,sort,folder);
   list->clear();int artworkChecks=0;
   for(const QString &path:filtered){
    const QUrl mediaUrl(path);const bool remoteMedia=mediaUrl.isValid()&&(mediaUrl.scheme().compare(QStringLiteral("http"),Qt::CaseInsensitive)==0||mediaUrl.scheme().compare(QStringLiteral("https"),Qt::CaseInsensitive)==0);
    const QString displayPath=remoteMedia?mediaUrl.path():path;const QFileInfo mediaInfo(displayPath);
    const QString label=mediaInfo.completeBaseName().isEmpty()?(mediaInfo.fileName().isEmpty()?path:mediaInfo.fileName()):mediaInfo.completeBaseName();
    auto *item=new QListWidgetItem(label,list);item->setToolTip(path);item->setData(Qt::UserRole,path);
    if(artworkGrid){item->setTextAlignment(Qt::AlignHCenter|Qt::AlignVCenter);item->setSizeHint(audioGrid?QSize(174,164):QSize(198,144));}
    if(artworkChecks<(artworkGrid?64:8)){
     ++artworkChecks;const QSize target=artworkGrid?(audioGrid?QSize(132,112):QSize(174,98)):QSize(40,40);
     QIcon artwork=localMediaArtworkIcon(path,target);
     if(artwork.isNull()&&artworkGrid)artwork=QApplication::style()->standardIcon(audioGrid?QStyle::SP_MediaVolume:QStyle::SP_FileIcon);
     if(!artwork.isNull())item->setIcon(artwork);
    }else if(artworkGrid){
     item->setIcon(QApplication::style()->standardIcon(audioGrid?QStyle::SP_MediaVolume:QStyle::SP_FileIcon));
    }
   }
   if(resultsLabel)resultsLabel->setText(tr("%1 result(s)").arg(filtered.size()));
   const bool empty=filtered.isEmpty();list->setVisible(!empty);emptyState->setVisible(empty);
  };
  refresh();m_pageRefreshers.append(refresh);connect(search,&QLineEdit::textChanged,this,[refresh]{refresh();});
  if(scopeFilter)connect(scopeFilter,qOverload<int>(&QComboBox::currentIndexChanged),this,[refresh](int){refresh();});
  if(typeChipGroup&&typeFilter)connect(typeChipGroup,&QButtonGroup::idClicked,this,[typeFilter](int id){if(id>=0&&id<typeFilter->count())typeFilter->setCurrentIndex(id);});
  if(typeFilter)connect(typeFilter,qOverload<int>(&QComboBox::currentIndexChanged),this,[refresh,typeChipGroup,scopeFilter,typeFilter](int index){if(typeChipGroup&&typeChipGroup->button(index))typeChipGroup->button(index)->setChecked(true);if(scopeFilter)scopeFilter->setEnabled(typeFilter->itemData(index).toString()!=QStringLiteral("playlists"));refresh();});
  if(sortFilter)connect(sortFilter,qOverload<int>(&QComboBox::currentIndexChanged),this,[refresh](int){refresh();});
  if(folderFilter)connect(folderFilter,qOverload<int>(&QComboBox::currentIndexChanged),this,[refresh](int){refresh();});
   if(audioBrowseFilter)connect(audioBrowseFilter,qOverload<int>(&QComboBox::currentIndexChanged),this,[refresh](int){refresh();});
  connect(list,&QListWidget::itemDoubleClicked,this,[this](QListWidgetItem *item){if(!item)return;if(item->data(Qt::UserRole+1).toString()==QStringLiteral("tag-group")){showMediaTagGroup(item->data(Qt::UserRole).toString(),item->data(Qt::UserRole+2).toStringList());return;}if(item->data(Qt::UserRole+1).toBool())loadNamedPlaylist(item->data(Qt::UserRole).toString(),item->data(Qt::UserRole+2).toBool());else openFile(item->data(Qt::UserRole).toString());});
  auto *actions=new QHBoxLayout;auto *playSelected=new QPushButton(tr("Play selected"),page);auto *favouriteSelected=new QPushButton(tr("Add / remove Favourite"),page);auto *removeSelected=new QPushButton(tr("Remove selected"),page);auto *refreshButton=new QPushButton(tr("Refresh"),page);actions->addWidget(playSelected);actions->addWidget(favouriteSelected);actions->addWidget(removeSelected);actions->addWidget(refreshButton);actions->addStretch();v->addLayout(actions);
  connect(playSelected,&QPushButton::clicked,this,[this,list]{if(!list->currentItem())return;auto *item=list->currentItem();if(item->data(Qt::UserRole+1).toString()==QStringLiteral("tag-group")){showMediaTagGroup(item->data(Qt::UserRole).toString(),item->data(Qt::UserRole+2).toStringList());return;}if(item->data(Qt::UserRole+1).toBool())loadNamedPlaylist(item->data(Qt::UserRole).toString(),item->data(Qt::UserRole+2).toBool());else openFile(item->data(Qt::UserRole).toString());});
  connect(favouriteSelected,&QPushButton::clicked,this,[this,list]{if(!list->currentItem())return;auto *item=list->currentItem();if(item->data(Qt::UserRole+1).toString()==QStringLiteral("tag-group")){QMessageBox::information(this,tr("Artists & Albums"),tr("Open the group to browse its tracks before favouriting individual media."));return;}if(item->data(Qt::UserRole+1).toBool()){QMessageBox::information(this,tr("Saved playlists"),tr("Saved playlists are profile collections and cannot be added as media favourites."));return;}m_library.toggleFavourite(item->data(Qt::UserRole).toString());for(const auto &update:m_pageRefreshers)if(update)update();});
  connect(removeSelected,&QPushButton::clicked,this,[this,list,heading,scopeFilter,refresh]{
   if(!list->currentItem())return;auto *selectedItem=list->currentItem();if(selectedItem->data(Qt::UserRole+1).toString()==QStringLiteral("tag-group")){QMessageBox::information(this,tr("Artists & Albums"),tr("Open the group to manage its individual media tracks."));return;}if(selectedItem->data(Qt::UserRole+1).toBool()){const QString playlistName=selectedItem->data(Qt::UserRole).toString();const bool videoPlaylist=selectedItem->data(Qt::UserRole+2).toBool();const QString playlistType=videoPlaylist?tr("Video"):tr("Audio");if(QMessageBox::question(this,tr("Delete saved playlist"),tr("Delete the %1 playlist “%2” from the active profile?").arg(playlistType,playlistName))!=QMessageBox::Yes)return;if(!m_library.deleteNamedPlaylist(playlistName,videoPlaylist)){QMessageBox::warning(this,tr("Delete saved playlist"),tr("Could not delete the selected playlist."));return;}for(const auto &update:m_pageRefreshers)if(update)update();refresh();return;}const QString location=selectedItem->data(Qt::UserRole).toString();const QString scope=scopeFilter?scopeFilter->currentData().toString():QStringLiteral("all");
   if(heading==tr("Recently Played"))m_library.removeFromHistory(location);
   else if(heading==tr("Favourites"))m_library.removeFavourite(location);
   else if(heading==tr("Master Search")){
    if(scope==QStringLiteral("library"))m_library.removeFromLibrary(location);
    else if(scope==QStringLiteral("recent"))m_library.removeFromHistory(location);
    else if(scope==QStringLiteral("favourites"))m_library.removeFavourite(location);
    else{m_library.removeFromLibrary(location);m_library.removeFromHistory(location);m_library.removeFavourite(location);}
   }else if(heading==tr("Your Library")){m_library.removeFromLibrary(location);m_library.removeFavourite(location);}
   else m_library.removeFromLibrary(location);
   for(const auto &update:m_pageRefreshers)if(update)update();refresh();
  });
  connect(refreshButton,&QPushButton::clicked,this,refresh);
  m_pages->addWidget(page);return page;
 };
 auto *homePage=new QScrollArea(m_pages);homePage->setWidgetResizable(true);homePage->setFrameShape(QFrame::NoFrame);homePage->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);auto *homeContent=new QWidget(homePage);m_auroraBackdrop=new AuroraBackdrop(homeContent);auto *homeLayout=new QVBoxLayout(homeContent);homeLayout->setContentsMargins(18,16,18,18);homeLayout->setSpacing(14);auto *homeTitle=new QLabel(tr("Good day"),homeContent);homeTitle->setObjectName(QStringLiteral("homeTitle"));homeLayout->addWidget(homeTitle);auto *homeSub=new QLabel(tr("Your music, videos and playlists — in a native Windows player."),homeContent);homeSub->setObjectName(QStringLiteral("homeSubtitle"));homeLayout->addWidget(homeSub);
  auto *homePlaylistHeader=new QHBoxLayout;auto *homePlaylistsHeading=new QLabel(tr("Your Saved Playlists"),homeContent);homePlaylistsHeading->setObjectName(QStringLiteral("homeSectionTitle"));homePlaylistHeader->addWidget(homePlaylistsHeading);homePlaylistHeader->addStretch();auto *homeNewPlaylist=new QPushButton(tr("New playlist"),homeContent);homeNewPlaylist->setObjectName(QStringLiteral("homeActionSecondary"));homePlaylistHeader->addWidget(homeNewPlaylist);homeLayout->addLayout(homePlaylistHeader);connect(homeNewPlaylist,&QPushButton::clicked,this,&MainWindow::createNamedPlaylist);
  auto *homeSavedPlaylists=new QListWidget(homeContent);homeSavedPlaylists->setObjectName(QStringLiteral("homeSavedPlaylists"));homeSavedPlaylists->setViewMode(QListView::ListMode);homeSavedPlaylists->setFlow(QListView::LeftToRight);homeSavedPlaylists->setWrapping(false);homeSavedPlaylists->setMovement(QListView::Static);homeSavedPlaylists->setSpacing(6);homeSavedPlaylists->setIconSize(QSize(30,30));homeSavedPlaylists->setMinimumHeight(68);homeSavedPlaylists->setMaximumHeight(76);homeSavedPlaylists->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);homeSavedPlaylists->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);homeSavedPlaylists->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);homeLayout->addWidget(homeSavedPlaylists);const QVector<QPair<QString,QString>> homeMoods{{QStringLiteral("Energize"),QStringLiteral("Rock")},{QStringLiteral("Feel good"),QStringLiteral("Pop")},{QStringLiteral("Relax"),QStringLiteral("Classical")},{QStringLiteral("Workout"),QStringLiteral("Bass Boost")},{QStringLiteral("Sad"),QStringLiteral("Night Mode")},{QStringLiteral("Party"),QStringLiteral("Bass Boost")},{QStringLiteral("Focus"),QStringLiteral("Flat")},{QStringLiteral("Romance"),QStringLiteral("Vocal")},{QStringLiteral("Sleep"),QStringLiteral("Night Mode")}};
 auto *homeDailyMix=new QPushButton(tr("Daily Mix · Play"),homeContent);homeDailyMix->setObjectName(QStringLiteral("homeDailyMix"));homeDailyMix->setText(tr("Play Daily Mix"));homeDailyMix->setMinimumHeight(42);homeDailyMix->setStyleSheet(QStringLiteral("QPushButton{font-weight:800;padding:8px 18px;border-radius:14px;background:palette(highlight);color:palette(highlighted-text);}QPushButton:hover{border:1px solid palette(highlighted-text);}"));connect(homeDailyMix,&QPushButton::clicked,this,&MainWindow::playDailyMix);
 
 auto *continueButton=new QPushButton(tr("Continue Listening / Watching"),homeContent);continueButton->setObjectName(QStringLiteral("homeContinue"));m_continueButton=continueButton;continueButton->setVisible(false);continueButton->setMinimumHeight(58);connect(continueButton,&QPushButton::clicked,this,&MainWindow::continueLastPlayback);
 auto *homeFeatures=new QHBoxLayout;homeFeatures->setObjectName(QStringLiteral("homeFeatureLayout"));homeFeatures->setSpacing(12);
 auto *homeDailyCard=new QFrame(homeContent);homeDailyCard->setObjectName(QStringLiteral("homeFeatureDailyMix"));homeDailyCard->setMinimumHeight(190);
 auto *homeDailyLayout=new QHBoxLayout(homeDailyCard);homeDailyLayout->setContentsMargins(18,16,18,16);homeDailyLayout->setSpacing(12);
 auto *homeDailyText=new QWidget(homeDailyCard);auto *homeDailyTextLayout=new QVBoxLayout(homeDailyText);homeDailyTextLayout->setContentsMargins(0,0,0,0);homeDailyTextLayout->setSpacing(6);
 auto *homeDailyEyebrow=new QLabel(tr("PLAYLIST OF THE DAY"),homeDailyText);homeDailyEyebrow->setObjectName(QStringLiteral("homeFeatureEyebrow"));
 auto *homeDailyTitle=new QLabel(tr("Daily Mix"),homeDailyText);homeDailyTitle->setObjectName(QStringLiteral("homeFeatureTitle"));
 auto *homeDailySummary=new QLabel(tr("A shuffled mix from your most-played tracks, favourites and recent music."),homeDailyText);homeDailySummary->setObjectName(QStringLiteral("homeFeatureSubtitle"));homeDailySummary->setWordWrap(true);
 homeDailyTextLayout->addWidget(homeDailyEyebrow);homeDailyTextLayout->addWidget(homeDailyTitle);homeDailyTextLayout->addWidget(homeDailySummary);homeDailyTextLayout->addStretch();homeDailyTextLayout->addWidget(homeDailyMix,0,Qt::AlignLeft);
 auto *homeDailyArtwork=new QWidget(homeDailyCard);homeDailyArtwork->setObjectName(QStringLiteral("homeDailyMixArtwork"));homeDailyArtwork->setFixedWidth(144);
 auto *homeDailyArtworkColumns=new QHBoxLayout(homeDailyArtwork);homeDailyArtworkColumns->setContentsMargins(0,0,0,0);homeDailyArtworkColumns->setSpacing(5);
 QVector<QLabel*> homeDailyArtTiles;
 for(int column=0;column<2;++column){auto *artColumn=new QVBoxLayout;artColumn->setContentsMargins(0,0,0,0);artColumn->setSpacing(5);for(int row=0;row<2;++row){auto *tile=new QLabel(QStringLiteral("♪"),homeDailyArtwork);tile->setObjectName(QStringLiteral("homeDailyMixArtTile"));tile->setAlignment(Qt::AlignCenter);tile->setMinimumSize(60,60);tile->setStyleSheet(QStringLiteral("QLabel#homeDailyMixArtTile{background:rgba(255,255,255,0.10);border:1px solid rgba(255,255,255,0.24);border-radius:14px;color:rgba(255,255,255,0.82);font-size:25px;font-weight:900;}"));artColumn->addWidget(tile,1);homeDailyArtTiles.append(tile);}homeDailyArtworkColumns->addLayout(artColumn,1);}
 homeDailyLayout->addWidget(homeDailyText,1);homeDailyLayout->addWidget(homeDailyArtwork,0);
 homeFeatures->addWidget(homeDailyCard,3);
 auto *homeResumeCard=new QFrame(homeContent);homeResumeCard->setObjectName(QStringLiteral("homeFeatureResume"));homeResumeCard->setMinimumHeight(190);
 auto *homeResumeLayout=new QHBoxLayout(homeResumeCard);homeResumeLayout->setContentsMargins(18,16,18,16);homeResumeLayout->setSpacing(12);
 auto *homeResumeText=new QWidget(homeResumeCard);auto *homeResumeTextLayout=new QVBoxLayout(homeResumeText);homeResumeTextLayout->setContentsMargins(0,0,0,0);homeResumeTextLayout->setSpacing(6);
 auto *homeResumeEyebrow=new QLabel(tr("PICK UP WHERE YOU LEFT OFF"),homeResumeText);homeResumeEyebrow->setObjectName(QStringLiteral("homeFeatureEyebrow"));
 auto *homeResumeTitle=new QLabel(tr("Continue listening / watching"),homeResumeText);homeResumeTitle->setObjectName(QStringLiteral("homeFeatureTitle"));
 auto *homeResumeSummary=new QLabel(tr("Your last saved playback position appears here when available."),homeResumeText);homeResumeSummary->setObjectName(QStringLiteral("homeFeatureSubtitle"));homeResumeSummary->setWordWrap(true);auto *homeResumeProgress=new QProgressBar(homeResumeText);homeResumeProgress->setObjectName(QStringLiteral("homeResumeProgress"));homeResumeProgress->setRange(0,1000);homeResumeProgress->setValue(0);homeResumeProgress->setTextVisible(false);homeResumeProgress->setFixedHeight(6);homeResumeProgress->setStyleSheet(QStringLiteral("QProgressBar#homeResumeProgress{background:rgba(127,127,127,0.20);border:0;border-radius:3px;}QProgressBar#homeResumeProgress::chunk{background:palette(highlight);border-radius:3px;}"));homeResumeProgress->setVisible(false);
 homeResumeTextLayout->addWidget(homeResumeEyebrow);homeResumeTextLayout->addWidget(homeResumeTitle);homeResumeTextLayout->addWidget(homeResumeSummary);homeResumeTextLayout->addWidget(homeResumeProgress);homeResumeTextLayout->addStretch();homeResumeTextLayout->addWidget(continueButton);
 auto *homeResumeArtwork=new QLabel(QStringLiteral("▶"),homeResumeCard);homeResumeArtwork->setObjectName(QStringLiteral("homeResumeArtwork"));homeResumeArtwork->setAlignment(Qt::AlignCenter);homeResumeArtwork->setFixedSize(128,128);
 homeResumeLayout->addWidget(homeResumeText,1);homeResumeLayout->addWidget(homeResumeArtwork,0);homeFeatures->addWidget(homeResumeCard,4);homeLayout->addLayout(homeFeatures);
 auto *mostPlayedTitle=new QLabel(tr("Most played"),homeContent);mostPlayedTitle->setObjectName(QStringLiteral("homeSectionTitle"));homeLayout->addWidget(mostPlayedTitle);
 auto *homeMostPlayed=new QListWidget(homeContent);homeMostPlayed->setObjectName(QStringLiteral("homeMostPlayed"));homeMostPlayed->setViewMode(QListView::IconMode);homeMostPlayed->setFlow(QListView::LeftToRight);homeMostPlayed->setWrapping(false);homeMostPlayed->setResizeMode(QListView::Adjust);homeMostPlayed->setMovement(QListView::Static);homeMostPlayed->setSpacing(10);homeMostPlayed->setGridSize(QSize(148,142));homeMostPlayed->setIconSize(QSize(112,84));homeMostPlayed->setMaximumHeight(178);homeMostPlayed->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);homeMostPlayed->setVisible(false);mostPlayedTitle->setVisible(false);homeLayout->addWidget(homeMostPlayed);
 auto *homeLists=new QVBoxLayout;
  auto *addedColumn=new QVBoxLayout;
  auto *recentlyAddedTitle=new QLabel(tr("Recently added"),homeContent);
  addedColumn->addWidget(recentlyAddedTitle);
  auto *homeAdded=new QListWidget(homeContent);
  homeAdded->setObjectName(QStringLiteral("homeRecentlyAdded"));
  homeAdded->setViewMode(QListView::IconMode);
  homeAdded->setFlow(QListView::LeftToRight);
  homeAdded->setWrapping(false);
  homeAdded->setResizeMode(QListView::Adjust);
  homeAdded->setMovement(QListView::Static);
  homeAdded->setSpacing(10);
  homeAdded->setGridSize(QSize(148,142));
  homeAdded->setIconSize(QSize(112,84));
  homeAdded->setFrameShape(QFrame::NoFrame);
  homeAdded->setMinimumHeight(0);
  homeAdded->setMaximumHeight(178);
  homeAdded->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
  homeAdded->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  homeAdded->setVisible(false);
  recentlyAddedTitle->setVisible(false);
  addedColumn->addWidget(homeAdded);
  auto *recentColumn=new QVBoxLayout;
  auto *recentlyPlayedTitle=new QLabel(tr("Recently played"),homeContent);
  recentColumn->addWidget(recentlyPlayedTitle);
  auto *homeRecent=new QListWidget(homeContent);
  homeRecent->setObjectName(QStringLiteral("homeRecentlyPlayed"));
  homeRecent->setFrameShape(QFrame::NoFrame);
  homeRecent->setAlternatingRowColors(false);
  homeRecent->setIconSize(QSize(42,42));
  homeRecent->setMinimumHeight(0);
  homeRecent->setMaximumHeight(210);
  homeRecent->setVisible(false);
  recentlyPlayedTitle->setVisible(false);
  recentColumn->addWidget(homeRecent);
  homeLists->addLayout(addedColumn);
  homeLists->addLayout(recentColumn);
  homeLayout->addLayout(homeLists);auto *homeImportTitle=new QLabel(tr("Import"),homeContent);homeImportTitle->setObjectName(QStringLiteral("homeSectionTitle"));homeLayout->addWidget(homeImportTitle);auto *homeImportActions=new QHBoxLayout;auto *homeAddFile=new QPushButton(tr("Add File"),homeContent);auto *homeAddFolder=new QPushButton(tr("Add Folder"),homeContent);auto *homePlayAll=new QPushButton(tr("Audio chalao"),homeContent);homePlayAll->setToolTip(tr("Play All Audio"));for(QPushButton *action:{homeAddFile,homeAddFolder,homePlayAll}){action->setObjectName(QStringLiteral("homeActionSecondary"));action->setMinimumHeight(40);}homeImportActions->addWidget(homeAddFile);homeImportActions->addWidget(homeAddFolder);homeImportActions->addWidget(homePlayAll);homeImportActions->addStretch();homeLayout->addLayout(homeImportActions);connect(homeAddFile,&QPushButton::clicked,this,&MainWindow::chooseFile);connect(homeAddFolder,&QPushButton::clicked,this,&MainWindow::addFolderToLibrary);connect(homePlayAll,&QPushButton::clicked,this,&MainWindow::playAllAudio);auto *homeImportedFolders=new QListWidget(homeContent);homeImportedFolders->setObjectName(QStringLiteral("homeImportedFolders"));homeImportedFolders->setMaximumHeight(104);homeImportedFolders->setIconSize(QSize(18,18));homeImportedFolders->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);homeImportedFolders->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);homeImportedFolders->setVisible(false);homeLayout->addWidget(homeImportedFolders);auto refreshHomeFolders=[this,homeImportedFolders]{homeImportedFolders->clear();const QString folderKey=ProfileStateStore::settingsKey(m_library.activeProfile(),QStringLiteral("library/folders"));const QStringList importedFolders=QSettings().value(folderKey).toStringList();for(const QString &folder:importedFolders){const QFileInfo folderInfo(folder);auto *folderItem=new QListWidgetItem(style()->standardIcon(QStyle::SP_DirIcon),folderInfo.fileName().isEmpty()?folder:folderInfo.fileName(),homeImportedFolders);folderItem->setToolTip(folder);folderItem->setData(Qt::UserRole,folder);}homeImportedFolders->setVisible(!importedFolders.isEmpty());};auto *homeFoldersManager=new QPushButton(tr("Manage folders…"),homeContent);homeFoldersManager->setObjectName(QStringLiteral("homeActionSecondary"));homeFoldersManager->setMinimumHeight(36);homeLayout->addWidget(homeFoldersManager,0,Qt::AlignLeft);connect(homeFoldersManager,&QPushButton::clicked,this,[this,refreshHomeFolders]{manageLibraryFolders();QTimer::singleShot(0,this,refreshHomeFolders);});auto *homePlaylistSectionHeader=new QHBoxLayout;auto *homePlaylistTitle=new QLabel(tr("Playlists"),homeContent);homePlaylistTitle->setObjectName(QStringLiteral("homeSectionTitle"));auto *homeSavePlaylist=new QPushButton(tr("Save queue as…"),homeContent);auto *homeManagePlaylists=new QPushButton(tr("Saved playlists"),homeContent);for(QPushButton *action:{homeSavePlaylist,homeManagePlaylists})action->setObjectName(QStringLiteral("homeActionSecondary"));homePlaylistSectionHeader->addWidget(homePlaylistTitle);homePlaylistSectionHeader->addStretch();homePlaylistSectionHeader->addWidget(homeSavePlaylist);homePlaylistSectionHeader->addWidget(homeManagePlaylists);homeLayout->addLayout(homePlaylistSectionHeader);connect(homeSavePlaylist,&QPushButton::clicked,this,&MainWindow::saveQueueAsNamedPlaylist);connect(homeManagePlaylists,&QPushButton::clicked,this,&MainWindow::showSavedPlaylistManager);auto *homePlaylistCards=new QListWidget(homeContent);homePlaylistCards->setObjectName(QStringLiteral("homePlaylistCards"));homePlaylistCards->setViewMode(QListView::ListMode);homePlaylistCards->setFlow(QListView::LeftToRight);homePlaylistCards->setWrapping(false);homePlaylistCards->setResizeMode(QListView::Adjust);homePlaylistCards->setMovement(QListView::Static);homePlaylistCards->setSelectionMode(QAbstractItemView::SingleSelection);homePlaylistCards->setEditTriggers(QAbstractItemView::NoEditTriggers);homePlaylistCards->setSpacing(6);homePlaylistCards->setGridSize(QSize(210,42));homePlaylistCards->setIconSize(QSize(18,18));homePlaylistCards->setMaximumHeight(58);homePlaylistCards->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);homePlaylistCards->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);homePlaylistCards->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);homeLayout->addWidget(homePlaylistCards);auto refreshHome=[this,homeTitle,homeRecent,homeAdded,homeSavedPlaylists,homeMostPlayed,homeDailyArtTiles,homeMoods,homeResumeSummary,homeResumeArtwork,homeResumeProgress,homePlaylistCards,refreshHomeFolders,mostPlayedTitle,continueButton,recentlyAddedTitle,recentlyPlayedTitle]{const int hour=QDateTime::currentDateTime().time().hour();homeTitle->setText(hour<12?tr("Good morning"):hour<17?tr("Good afternoon"):tr("Good evening"));homeRecent->clear();homeAdded->clear();homeRecent->setVisible(false);homeAdded->setVisible(false);recentlyPlayedTitle->setVisible(false);recentlyAddedTitle->setVisible(false);homeSavedPlaylists->clear();homePlaylistCards->clear();homeMostPlayed->clear();int homeArtworkCount=0;const QStringList library=m_library.libraryItems(),history=m_library.historyItems(),favourites=m_library.favouriteItems();refreshHomeFolders();QStringList dailyArtworkPaths;auto appendDailyArtwork=[&](const QStringList &items){for(const QString &path:items){if(dailyArtworkPaths.size()>=homeDailyArtTiles.size())break;if(!MediaLibraryQuery::matchesMediaType(path,QStringLiteral("audio"))||dailyArtworkPaths.contains(path))continue;const QUrl mediaUrl(path);const QString localPath=mediaUrl.isLocalFile()?mediaUrl.toLocalFile():path;const QFileInfo info(localPath);if(info.exists()&&info.isFile())dailyArtworkPaths.append(localPath);}};appendDailyArtwork(m_library.mostPlayedItems(12));appendDailyArtwork(favourites);appendDailyArtwork(history);appendDailyArtwork(library);for(int index=0;index<homeDailyArtTiles.size();++index){QLabel *tile=homeDailyArtTiles.at(index);tile->setPixmap(QPixmap());tile->setText(QStringLiteral("♪"));tile->setToolTip(tr("Add audio tracks to build your Daily Mix artwork."));if(index<dailyArtworkPaths.size()&&homeArtworkCount<8){const QString path=dailyArtworkPaths.at(index);++homeArtworkCount;const QIcon artwork=localMediaArtworkIcon(path,QSize(72,72));const QPixmap pixmap=artwork.pixmap(QSize(72,72));if(!pixmap.isNull()){tile->setText(QString());tile->setPixmap(pixmap);}tile->setToolTip(QFileInfo(path).fileName());}}
 QStringList topPlayed;for(const QString &path:m_library.mostPlayedItems(100)){if(!MediaLibraryQuery::matchesMediaType(path,QStringLiteral("audio")))continue;const QUrl mediaUrl(path);const bool local=mediaUrl.isLocalFile()||mediaUrl.scheme().isEmpty();const QString localPath=mediaUrl.isLocalFile()?mediaUrl.toLocalFile():path;if(local&&!QFileInfo::exists(localPath))continue;topPlayed.append(path);if(topPlayed.size()>=3)break;}
 const bool hasMostPlayed=!topPlayed.isEmpty();mostPlayedTitle->setVisible(hasMostPlayed);homeMostPlayed->setVisible(hasMostPlayed);
 for(const QString &path:topPlayed){const QString title=QFileInfo(path).completeBaseName().isEmpty()?QFileInfo(path).fileName():QFileInfo(path).completeBaseName();auto *item=new QListWidgetItem(QStringLiteral("%1\n%2 plays").arg(title).arg(m_library.playbackCount(path)),homeMostPlayed);item->setTextAlignment(Qt::AlignHCenter|Qt::AlignVCenter);item->setSizeHint(QSize(140,132));const QIcon artwork=localMediaArtworkIcon(path,QSize(112,84));item->setIcon(artwork.isNull()?QApplication::style()->standardIcon(QStyle::SP_FileIcon):artwork);item->setToolTip(path);item->setData(Qt::UserRole,path);}QSettings resumeSettings;const QString resumeLocation=resumeSettings.value(ProfileStateStore::settingsKey(m_library.activeProfile(),QStringLiteral("resume/location"))).toString();const qint64 resumePosition=resumeSettings.value(ProfileStateStore::settingsKey(m_library.activeProfile(),QStringLiteral("resume/positionMs")),0).toLongLong();const qint64 resumeDuration=resumeSettings.value(ProfileStateStore::settingsKey(m_library.activeProfile(),QStringLiteral("resume/durationMs")),0).toLongLong();const QUrl resumeUrl(resumeLocation);const bool resumeLocal=resumeUrl.isLocalFile()||(!resumeUrl.scheme().isEmpty()&&resumeUrl.scheme()!=QStringLiteral("http")&&resumeUrl.scheme()!=QStringLiteral("https"));const QString resumeFile=resumeUrl.isLocalFile()?resumeUrl.toLocalFile():resumeLocation;const bool resumeAvailable=!resumeLocation.isEmpty()&&resumePosition>=5000&&resumeDuration>resumePosition+15000&&(!resumeLocal||QFileInfo::exists(resumeFile));continueButton->setVisible(resumeAvailable);homeResumeArtwork->setPixmap(QPixmap());homeResumeArtwork->setText(QStringLiteral("▶"));homeResumeSummary->setText(tr("Your last saved playback position appears here when available."));homeResumeArtwork->setToolTip(tr("No resume artwork available"));homeResumeProgress->setValue(0);homeResumeProgress->setVisible(false);continueButton->setIcon(QIcon());if(resumeAvailable){const QString title=QFileInfo(resumeFile).fileName().isEmpty()?resumeLocation:QFileInfo(resumeFile).fileName();continueButton->setText(tr("Continue · %1 (%2 / %3)").arg(title,timeText(resumePosition),timeText(resumeDuration)));homeResumeSummary->setText(tr("%1 · %2 of %3").arg(title,timeText(resumePosition),timeText(resumeDuration)));homeResumeProgress->setValue(qBound(0,qRound(static_cast<qreal>(resumePosition)*1000.0/static_cast<qreal>(resumeDuration)),1000));homeResumeProgress->setVisible(true);if(homeArtworkCount<8){++homeArtworkCount;const QIcon artwork=localMediaArtworkIcon(resumeFile,QSize(128,128));const QPixmap pixmap=artwork.pixmap(QSize(128,128));if(!pixmap.isNull()){homeResumeArtwork->setText(QString());homeResumeArtwork->setPixmap(pixmap);}homeResumeArtwork->setToolTip(title);}}int savedPlaylistCards=0;for(const bool video:{false,true}){if(savedPlaylistCards>=20)break;for(const QString &name:m_library.savedPlaylistNames(video)){if(savedPlaylistCards>=20)break;++savedPlaylistCards;const QJsonArray savedEntries=m_library.savedPlaylistEntries(name,video);const int count=savedEntries.size();const QIcon customCover=savedPlaylistArtworkIcon(m_library.activeProfile(),name,video);auto *item=new QListWidgetItem(QStringLiteral("%1 · %2 (%3)").arg(video?tr("Video"):tr("Audio"),name).arg(count),homeSavedPlaylists);if(!customCover.isNull())item->setIcon(customCover);else if(!savedEntries.isEmpty()){const QJsonValue first=savedEntries.first();const QString mediaPath=first.isString()?first.toString():first.toObject().value(QStringLiteral("url")).toString();if(homeArtworkCount<8){++homeArtworkCount;const QIcon artwork=localMediaArtworkIcon(mediaPath,QSize(40,40));if(!artwork.isNull())item->setIcon(artwork);}}QIcon playlistIcon=customCover;if(playlistIcon.isNull())playlistIcon=style()->standardIcon(video?QStyle::SP_MediaPlay:QStyle::SP_MediaVolume);auto *playlistCard=new QListWidgetItem(playlistIcon,QStringLiteral("%1 (%2)").arg(name).arg(count),homePlaylistCards);playlistCard->setSizeHint(QSize(198,40));playlistCard->setToolTip(tr("%1 playlist · %2 tracks").arg(video?tr("Video"):tr("Audio")).arg(count));playlistCard->setData(Qt::UserRole,name);playlistCard->setData(Qt::UserRole+1,video);item->setData(Qt::UserRole,name);item->setData(Qt::UserRole+1,video);}}auto *createPlaylistChip=new QListWidgetItem(QStringLiteral("＋ Create Playlist"),homeSavedPlaylists);createPlaylistChip->setData(Qt::UserRole+2,QStringLiteral("create"));createPlaylistChip->setToolTip(tr("Create a new saved playlist"));for(const auto &mood:homeMoods){auto *moodChip=new QListWidgetItem(QStringLiteral("✦ %1").arg(mood.first),homeSavedPlaylists);moodChip->setData(Qt::UserRole+2,QStringLiteral("mood"));moodChip->setData(Qt::UserRole+3,mood.second);moodChip->setToolTip(tr("Apply %1 audio preset").arg(mood.second));}for(auto it=library.crbegin();it!=library.crend()&&homeAdded->count()<12;++it){const QString &path=*it;auto *item=new QListWidgetItem(QFileInfo(path).completeBaseName().isEmpty()?(QFileInfo(path).fileName().isEmpty()?path:QFileInfo(path).fileName()):QFileInfo(path).completeBaseName(),homeAdded);item->setTextAlignment(Qt::AlignHCenter|Qt::AlignVCenter);item->setSizeHint(QSize(140,132));if(homeArtworkCount<8){++homeArtworkCount;const QIcon artwork=localMediaArtworkIcon(path,QSize(112,84));if(!artwork.isNull())item->setIcon(artwork);else item->setIcon(QApplication::style()->standardIcon(QStyle::SP_FileIcon));}item->setToolTip(path);item->setData(Qt::UserRole,path);}for(const QString &path:history){if(homeRecent->count()>=12)break;auto *item=new QListWidgetItem(QFileInfo(path).fileName().isEmpty()?path:QFileInfo(path).fileName(),homeRecent);if(homeArtworkCount<8){++homeArtworkCount;const QIcon artwork=localMediaArtworkIcon(path,QSize(42,42));if(!artwork.isNull())item->setIcon(artwork);}item->setToolTip(path);item->setData(Qt::UserRole,path);}const bool hasRecentlyAdded=homeAdded->count()>0;const bool hasRecentlyPlayed=homeRecent->count()>0;recentlyAddedTitle->setVisible(hasRecentlyAdded);homeAdded->setVisible(hasRecentlyAdded);recentlyPlayedTitle->setVisible(hasRecentlyPlayed);homeRecent->setVisible(hasRecentlyPlayed);};refreshHome();m_pageRefreshers.append(refreshHome);connect(homeRecent,&QListWidget::itemDoubleClicked,this,[this](QListWidgetItem *item){if(item)openFile(item->data(Qt::UserRole).toString());});connect(homeAdded,&QListWidget::itemDoubleClicked,this,[this](QListWidgetItem *item){if(item)openFile(item->data(Qt::UserRole).toString());});connect(homeMostPlayed,&QListWidget::itemDoubleClicked,this,[this](QListWidgetItem *item){if(item)openFile(item->data(Qt::UserRole).toString());});connect(homePlaylistCards,&QListWidget::itemClicked,this,[this](QListWidgetItem *item){if(item)loadNamedPlaylist(item->data(Qt::UserRole).toString(),item->data(Qt::UserRole+1).toBool());});connect(homeSavedPlaylists,&QListWidget::itemClicked,this,[this](QListWidgetItem *item){if(!item)return;const QString action=item->data(Qt::UserRole+2).toString();if(action==QStringLiteral("create")){createNamedPlaylist();return;}if(action==QStringLiteral("mood")){const QString mood=item->text().mid(2);const QString preset=item->data(Qt::UserRole+3).toString();applyMusicPreset(preset);if(mood==QStringLiteral("Sleep")&&m_sleepTimer)m_sleepTimer->start(30*60*1000);m_status->setText(tr("Mood preset: %1").arg(mood));return;}loadNamedPlaylist(item->data(Qt::UserRole).toString(),item->data(Qt::UserRole+1).toBool());});homePage->setWidget(homeContent);m_pages->addWidget(homePage);
 auto *searchPage=makeMediaListPage(tr("Master Search"),[this]{QStringList all=m_library.libraryItems();for(const QString &p:m_library.historyItems())if(!all.contains(p))all.append(p);for(const QString &p:m_library.favouriteItems())if(!all.contains(p))all.append(p);return all;},[](const QString &){return true;});
 auto *audioPage=makeMediaListPage(tr("Audio Library"),[this]{return m_library.libraryItems();},[](const QString &p){return MediaLibraryQuery::matchesMediaType(p,QStringLiteral("audio"));});
 auto *videoPage=makeMediaListPage(tr("Video Library"),[this]{return m_library.libraryItems();},[](const QString &p){return MediaLibraryQuery::matchesMediaType(p,QStringLiteral("video"));});
 Q_UNUSED(searchPage);Q_UNUSED(audioPage);Q_UNUSED(videoPage);
 auto *savedPlaylistsPage=new QWidget(m_pages);auto *savedPlaylistsLayout=new QVBoxLayout(savedPlaylistsPage);
 auto *savedPlaylistsHeading=new QLabel(tr("Saved Playlists"),savedPlaylistsPage);savedPlaylistsHeading->setStyleSheet(QStringLiteral("font-size:24px;font-weight:800;"));savedPlaylistsLayout->addWidget(savedPlaylistsHeading);
 savedPlaylistsLayout->addWidget(new QLabel(tr("Your profile-scoped Audio and Video collections. Save the current queue or load, rename and delete a saved playlist."),savedPlaylistsPage));
 auto *savedPlaylistType=new QComboBox(savedPlaylistsPage);savedPlaylistType->addItem(tr("Audio playlists"),false);savedPlaylistType->addItem(tr("Video playlists"),true);savedPlaylistsLayout->addWidget(savedPlaylistType);
 auto *savedPlaylistSearch=new QLineEdit(savedPlaylistsPage);savedPlaylistSearch->setPlaceholderText(tr("Search saved playlists…"));savedPlaylistsLayout->addWidget(savedPlaylistSearch);
 auto *savedPlaylistList=new QListWidget(savedPlaylistsPage);savedPlaylistList->setAlternatingRowColors(true);savedPlaylistsLayout->addWidget(savedPlaylistList,1);
 auto refreshSavedPlaylists=[this,savedPlaylistList,savedPlaylistType,savedPlaylistSearch]{
  savedPlaylistList->clear();const bool video=savedPlaylistType->currentData().toBool();const QString query=savedPlaylistSearch->text().trimmed();
  for(const QString &name:m_library.savedPlaylistNames(video)){const QJsonArray entries=m_library.savedPlaylistEntries(name,video);const QString count=tr("%1 tracks").arg(entries.size());if(!query.isEmpty()&&!name.contains(query,Qt::CaseInsensitive))continue;const QIcon cover=savedPlaylistArtworkIcon(m_library.activeProfile(),name,video);auto *item=new QListWidgetItem(cover,QStringLiteral("%1  ·  %2").arg(name,count),savedPlaylistList);item->setData(Qt::UserRole,name);item->setData(Qt::UserRole+1,video);}
 };
 refreshSavedPlaylists();m_pageRefreshers.append(refreshSavedPlaylists);
 connect(savedPlaylistType,qOverload<int>(&QComboBox::currentIndexChanged),this,[refreshSavedPlaylists](int){refreshSavedPlaylists();});
 connect(savedPlaylistSearch,&QLineEdit::textChanged,this,[refreshSavedPlaylists]{refreshSavedPlaylists();});
 auto *savedPlaylistActions=new QHBoxLayout;auto *savedPlaylistCreate=new QPushButton(tr("New playlist"),savedPlaylistsPage);auto *savedPlaylistLoad=new QPushButton(tr("Load"),savedPlaylistsPage);auto *savedPlaylistAddFiles=new QPushButton(tr("Add files"),savedPlaylistsPage);auto *savedPlaylistSave=new QPushButton(tr("Save current queue…"),savedPlaylistsPage);auto *savedPlaylistRename=new QPushButton(tr("Rename"),savedPlaylistsPage);auto *savedPlaylistDelete=new QPushButton(tr("Delete"),savedPlaylistsPage);auto *savedPlaylistExport=new QPushButton(tr("Export M3U8"),savedPlaylistsPage);auto *savedPlaylistManage=new QPushButton(tr("Manage…"),savedPlaylistsPage);
 savedPlaylistActions->addWidget(savedPlaylistCreate);savedPlaylistActions->addWidget(savedPlaylistLoad);savedPlaylistActions->addWidget(savedPlaylistAddFiles);savedPlaylistActions->addWidget(savedPlaylistSave);savedPlaylistActions->addWidget(savedPlaylistRename);savedPlaylistActions->addWidget(savedPlaylistDelete);savedPlaylistActions->addWidget(savedPlaylistExport);savedPlaylistActions->addWidget(savedPlaylistManage);savedPlaylistsLayout->addLayout(savedPlaylistActions);
 auto *savedPlaylistArtworkActions=new QHBoxLayout;auto *savedPlaylistSetCover=new QPushButton(tr("Set playlist cover…"),savedPlaylistsPage);savedPlaylistSetCover->setObjectName(QStringLiteral("savedPlaylistSetCoverButton"));auto *savedPlaylistResetCover=new QPushButton(tr("Reset cover"),savedPlaylistsPage);savedPlaylistResetCover->setObjectName(QStringLiteral("savedPlaylistResetCoverButton"));savedPlaylistArtworkActions->addWidget(savedPlaylistSetCover);savedPlaylistArtworkActions->addWidget(savedPlaylistResetCover);savedPlaylistArtworkActions->addStretch();savedPlaylistsLayout->addLayout(savedPlaylistArtworkActions);
 connect(savedPlaylistSetCover,&QPushButton::clicked,this,[this,savedPlaylistList,savedPlaylistType,refreshSavedPlaylists]{if(!savedPlaylistList->currentItem())return;const QString name=savedPlaylistList->currentItem()->data(Qt::UserRole).toString();const bool video=savedPlaylistType->currentData().toBool();const QString file=QFileDialog::getOpenFileName(this,tr("Choose playlist cover"),QString(),tr("Images (*.png *.jpg *.jpeg *.webp *.bmp *.gif)"));if(file.isEmpty())return;if(!saveSavedPlaylistArtwork(file,m_library.activeProfile(),name,video)){QMessageBox::warning(this,tr("Playlist cover"),tr("Choose a valid image no larger than 8 MiB, 8192 pixels per edge and 20 megapixels."));return;}refreshSavedPlaylists();for(const auto &refresh:m_pageRefreshers)if(refresh)refresh();});
 connect(savedPlaylistResetCover,&QPushButton::clicked,this,[this,savedPlaylistList,savedPlaylistType,refreshSavedPlaylists]{if(!savedPlaylistList->currentItem())return;const QString name=savedPlaylistList->currentItem()->data(Qt::UserRole).toString();const bool video=savedPlaylistType->currentData().toBool();resetSavedPlaylistArtwork(m_library.activeProfile(),name,video);refreshSavedPlaylists();for(const auto &refresh:m_pageRefreshers)if(refresh)refresh();});
 connect(savedPlaylistLoad,&QPushButton::clicked,this,[this,savedPlaylistList]{if(!savedPlaylistList->currentItem())return;loadNamedPlaylist(savedPlaylistList->currentItem()->data(Qt::UserRole).toString(),savedPlaylistList->currentItem()->data(Qt::UserRole+1).toBool());});
 connect(savedPlaylistList,&QListWidget::itemDoubleClicked,this,[this](QListWidgetItem *item){if(item)loadNamedPlaylist(item->data(Qt::UserRole).toString(),item->data(Qt::UserRole+1).toBool());});
 connect(savedPlaylistCreate,&QPushButton::clicked,this,&MainWindow::createNamedPlaylist);
 connect(savedPlaylistAddFiles,&QPushButton::clicked,this,[this,savedPlaylistList,savedPlaylistType,refreshSavedPlaylists]{if(!savedPlaylistList->currentItem())return;addFilesToNamedPlaylist(savedPlaylistList->currentItem()->data(Qt::UserRole).toString(),savedPlaylistType->currentData().toBool());refreshSavedPlaylists();});
 connect(savedPlaylistSave,&QPushButton::clicked,this,&MainWindow::saveQueueAsNamedPlaylist);
 connect(savedPlaylistExport,&QPushButton::clicked,this,[this,savedPlaylistList,savedPlaylistType]{if(!savedPlaylistList->currentItem())return;exportNamedPlaylist(savedPlaylistList->currentItem()->data(Qt::UserRole).toString(),savedPlaylistType->currentData().toBool());});
 connect(savedPlaylistRename,&QPushButton::clicked,this,[this,savedPlaylistList,savedPlaylistType,refreshSavedPlaylists]{
  if(!savedPlaylistList->currentItem())return;const QString oldName=savedPlaylistList->currentItem()->data(Qt::UserRole).toString();bool ok=false;const QString newName=QInputDialog::getText(this,tr("Rename playlist"),tr("New playlist name:"),QLineEdit::Normal,oldName,&ok).trimmed();if(!ok||newName.isEmpty())return;
  const bool video=savedPlaylistType->currentData().toBool();if(!m_library.renameNamedPlaylist(oldName,newName,video))QMessageBox::warning(this,tr("Rename playlist"),tr("Could not rename this playlist. The new name may already exist or be invalid."));else{renameSavedPlaylistArtwork(m_library.activeProfile(),oldName,newName,video);refreshSavedPlaylists();for(const auto &update:m_pageRefreshers)if(update)update();}
 });
 connect(savedPlaylistDelete,&QPushButton::clicked,this,[this,savedPlaylistList,savedPlaylistType,refreshSavedPlaylists]{
  if(!savedPlaylistList->currentItem())return;const QString name=savedPlaylistList->currentItem()->data(Qt::UserRole).toString();if(QMessageBox::question(this,tr("Delete saved playlist"),tr("Delete “%1”?").arg(name))!=QMessageBox::Yes)return;
  const bool video=savedPlaylistType->currentData().toBool();if(!m_library.deleteNamedPlaylist(name,video))QMessageBox::warning(this,tr("Delete saved playlist"),tr("Could not delete this playlist."));else{resetSavedPlaylistArtwork(m_library.activeProfile(),name,video);refreshSavedPlaylists();for(const auto &update:m_pageRefreshers)if(update)update();}
 });
 connect(savedPlaylistManage,&QPushButton::clicked,this,&MainWindow::showSavedPlaylistManager);
 m_pages->addWidget(savedPlaylistsPage);
 auto *libraryPage=makeMediaListPage(tr("Your Library"),[this]{QStringList all=m_library.libraryItems();for(const QString &p:m_library.favouriteItems())if(!all.contains(p))all.append(p);return all;},[](const QString &){return true;});
 Q_UNUSED(libraryPage);
 auto *historyPage=makeMediaListPage(tr("Recently Played"),[this]{return m_library.historyItems();},[](const QString &){return true;});
 auto *favouritesPage=makeMediaListPage(tr("Favourites"),[this]{return m_library.favouriteItems();},[](const QString &){return true;});
 Q_UNUSED(historyPage);Q_UNUSED(favouritesPage);
 auto *eqPage=new QWidget(m_pages);auto *eqLayout=new QVBoxLayout(eqPage);auto *eqTitle=new QLabel(tr("Equalizer & Audio Effects"),eqPage);eqTitle->setStyleSheet(QStringLiteral("font-size:24px;font-weight:800;"));eqLayout->addWidget(eqTitle);auto *openEq=new QPushButton(m_media->hasTwentyBandAudioEngine()?tr("Open 20-band Equalizer"):tr("Open 10-band VLC fallback Equalizer"),eqPage);eqLayout->addWidget(openEq);connect(openEq,&QPushButton::clicked,this,&MainWindow::openEqualizer);auto *viz=new QCheckBox(m_media->hasTwentyBandAudioEngine()?tr("Enable live 20-band FFT spectrum"):tr("Enable VLC Spectrum Visualizer for next track"),eqPage);viz->setChecked(QSettings().value("audio/visualizerEnabled",false).toBool());m_media->setVisualizerEnabled(viz->isChecked());m_visualizerToggles.append(viz);connect(viz,&QCheckBox::toggled,this,&MainWindow::setSpectrumVisualizerEnabled);eqLayout->addWidget(viz);auto *spectrum=new SpectrumAnalyzerWidget(eqPage);m_spectrumWidget=spectrum;spectrum->setNativeFftSupported(m_media->hasTwentyBandAudioEngine());spectrum->setActive(viz->isChecked());connect(m_media,&MediaController::spectrumFrameReady,spectrum,[spectrum](const QVector<float> &levels){spectrum->setLevels(levels);},Qt::QueuedConnection);eqLayout->addWidget(spectrum);eqLayout->addStretch();m_pages->addWidget(eqPage);
 auto *settingsPage=new QWidget(m_pages);auto *settingsPageLayout=new QVBoxLayout(settingsPage);auto *settingsTabs=new QTabWidget(settingsPage);settingsTabs->setObjectName(QStringLiteral("settingsTabs"));settingsPageLayout->addWidget(settingsTabs);auto *generalSettingsPage=new QWidget(settingsTabs);auto *settingsLayout=new QVBoxLayout(generalSettingsPage);settingsTabs->addTab(generalSettingsPage,tr("General"));auto *decoderSettingsPage=new QWidget(settingsTabs);auto *decoderLayout=new QVBoxLayout(decoderSettingsPage);settingsTabs->addTab(decoderSettingsPage,tr("Video Decoder"));auto *settingsTitle=new QLabel(tr("Settings"),generalSettingsPage);settingsTitle->setStyleSheet(QStringLiteral("font-size:24px;font-weight:800;"));settingsLayout->addWidget(settingsTitle);settingsLayout->addWidget(new QLabel(tr("Appearance"),settingsPage));auto *themeBox=new QComboBox(settingsPage);themeBox->addItem(tr("Dark"),"dark");themeBox->addItem(tr("Light"),"light");themeBox->setCurrentIndex(themeBox->findData(QSettings().value("appearance/theme","dark").toString()));settingsLayout->addWidget(themeBox);connect(themeBox,qOverload<int>(&QComboBox::activated),this,[this,themeBox](int i){QSettings().setValue("appearance/theme",themeBox->itemData(i).toString());applyNativeTheme();});settingsLayout->addWidget(new QLabel(tr("Glass surface"),settingsPage));auto *glassBox=new QComboBox(settingsPage);glassBox->addItem(tr("Full glass"),"full");glassBox->addItem(tr("Reduced transparency"),"reduced");glassBox->addItem(tr("Solid panels"),"solid");glassBox->setCurrentIndex(qMax(0,glassBox->findData(QSettings().value("appearance/glass","full").toString())));settingsLayout->addWidget(glassBox);connect(glassBox,qOverload<int>(&QComboBox::activated),this,[this,glassBox](int i){QSettings().setValue("appearance/glass",glassBox->itemData(i).toString());applyNativeTheme();});settingsLayout->addWidget(new QLabel(tr("Accent color"),settingsPage));auto *accentBox=new QComboBox(settingsPage);accentBox->addItem(tr("Aurora Purple"),"purple");accentBox->addItem(tr("Mint"),"mint");accentBox->addItem(tr("Rose"),"pink");accentBox->setCurrentIndex(qMax(0,accentBox->findData(QSettings().value("appearance/accent","purple").toString())));settingsLayout->addWidget(accentBox);connect(accentBox,qOverload<int>(&QComboBox::activated),this,[this,accentBox](int i){QSettings settings;settings.setValue("appearance/accent",accentBox->itemData(i).toString());settings.remove("appearance/customAccent");settings.remove("appearance/customAccentCompanion");applyNativeTheme();});auto *customAccentButton=new QPushButton(tr("Choose custom accent colour…"),generalSettingsPage);settingsLayout->addWidget(customAccentButton);connect(customAccentButton,&QPushButton::clicked,this,[this]{const QColor initial(QSettings().value(QStringLiteral("appearance/customAccent"),QStringLiteral("#A78BFA")).toString());const QColor picked=QColorDialog::getColor(initial,this,tr("Custom accent colour"));if(!picked.isValid())return;QSettings().setValue(QStringLiteral("appearance/customAccent"),picked.name(QColor::HexRgb));applyNativeTheme();});auto *companionAccentButton=new QPushButton(tr("Choose companion accent colour…"),generalSettingsPage);settingsLayout->addWidget(companionAccentButton);connect(companionAccentButton,&QPushButton::clicked,this,[this]{const QColor initial(QSettings().value(QStringLiteral("appearance/customAccentCompanion"),QStringLiteral("#65E6C4")).toString());const QColor picked=QColorDialog::getColor(initial,this,tr("Companion accent colour"));if(!picked.isValid())return;QSettings().setValue(QStringLiteral("appearance/customAccentCompanion"),picked.name(QColor::HexRgb));applyNativeTheme();});
  settingsLayout->addWidget(new QLabel(tr("Quick Hue Harmony · Accent Pair"),generalSettingsPage));auto *accentHue=new QSlider(Qt::Horizontal,generalSettingsPage);accentHue->setRange(0,359);const QColor initialAccent(QSettings().value(QStringLiteral("appearance/customAccent"),QStringLiteral("#A78BFA")).toString());accentHue->setValue(initialAccent.isValid()?qMax(0,initialAccent.hsvHue()):265);accentHue->setToolTip(tr("Generate a matching primary and companion accent pair from one hue."));settingsLayout->addWidget(accentHue);connect(accentHue,&QSlider::valueChanged,this,[this](int hue){const QColor primary=QColor::fromHsv(hue,185,235);const QColor companion=QColor::fromHsv((hue+48)%360,165,230);QSettings settings;settings.setValue(QStringLiteral("appearance/customAccent"),primary.name(QColor::HexRgb));settings.setValue(QStringLiteral("appearance/customAccentCompanion"),companion.name(QColor::HexRgb));settings.setValue(QStringLiteral("appearance/accent"),QStringLiteral("purple"));applyNativeTheme();});auto *backgroundColourButton=new QPushButton(tr("Choose custom background colour…"),generalSettingsPage);settingsLayout->addWidget(backgroundColourButton);connect(backgroundColourButton,&QPushButton::clicked,this,[this]{const QColor initial(QSettings().value(QStringLiteral("appearance/customBackground"),QStringLiteral("#0b0d16")).toString());const QColor picked=QColorDialog::getColor(initial,this,tr("Custom background colour"));if(!picked.isValid())return;QSettings().setValue(QStringLiteral("appearance/customBackground"),picked.name(QColor::HexRgb));applyNativeTheme();});auto *backgroundSurfaceButton=new QPushButton(tr("Choose background surface colour…"),generalSettingsPage);settingsLayout->addWidget(backgroundSurfaceButton);connect(backgroundSurfaceButton,&QPushButton::clicked,this,[this]{const QColor initial(QSettings().value(QStringLiteral("appearance/customBackgroundSurface"),QStringLiteral("#161A26")).toString());const QColor picked=QColorDialog::getColor(initial,this,tr("Background surface colour"));if(!picked.isValid())return;QSettings().setValue(QStringLiteral("appearance/customBackgroundSurface"),picked.name(QColor::HexRgb));applyNativeTheme();});
  settingsLayout->addWidget(new QLabel(tr("Quick Hue Harmony · Background Gradient"),generalSettingsPage));auto *backgroundHue=new QSlider(Qt::Horizontal,generalSettingsPage);backgroundHue->setRange(0,359);backgroundHue->setValue(QSettings().value(QStringLiteral("appearance/backgroundHue"),230).toInt());backgroundHue->setToolTip(tr("Generate a coordinated dark background and lighter surface colour."));settingsLayout->addWidget(backgroundHue);connect(backgroundHue,&QSlider::valueChanged,this,[this](int hue){const QColor primary=QColor::fromHsv(hue,155,72);const QColor surface=QColor::fromHsv((hue+38)%360,135,105);QSettings settings;settings.setValue(QStringLiteral("appearance/backgroundHue"),hue);settings.setValue(QStringLiteral("appearance/customBackground"),primary.name(QColor::HexRgb));settings.setValue(QStringLiteral("appearance/customBackgroundSurface"),surface.name(QColor::HexRgb));applyNativeTheme();});auto *wallpaperButton=new QPushButton(tr("Choose wallpaper image…"),generalSettingsPage);settingsLayout->addWidget(wallpaperButton);connect(wallpaperButton,&QPushButton::clicked,this,[this]{const QString path=QFileDialog::getOpenFileName(this,tr("Choose app wallpaper"),QString(),tr("Images (*.png *.jpg *.jpeg *.webp *.bmp)"));if(path.isEmpty())return;const QFileInfo info(path);if(!info.isFile()||info.size()<=0||info.size()>20*1024*1024){QMessageBox::warning(this,tr("Wallpaper"),tr("Choose an image file no larger than 20 MB."));return;}QImageReader reader(path);const QSize size=reader.size();if(!size.isValid()||size.width()<=0||size.height()<=0||size.width()>8192||size.height()>8192||static_cast<qint64>(size.width())*size.height()>20000000){QMessageBox::warning(this,tr("Wallpaper"),tr("This image has unsupported or oversized dimensions. Maximum: 8192 × 8192 and 20 megapixels."));return;}QSettings().setValue(QStringLiteral("appearance/backgroundImage"),info.absoluteFilePath());applyNativeTheme();});auto *resetBackgroundButton=new QPushButton(tr("Reset background"),generalSettingsPage);settingsLayout->addWidget(resetBackgroundButton);connect(resetBackgroundButton,&QPushButton::clicked,this,[this]{QSettings settings;settings.remove(QStringLiteral("appearance/customBackground"));settings.remove(QStringLiteral("appearance/customBackgroundSurface"));settings.remove(QStringLiteral("appearance/backgroundImage"));settings.remove(QStringLiteral("appearance/backgroundHue"));applyNativeTheme();});settingsLayout->addWidget(new QLabel(tr("Visual effects"),settingsPage));auto *visualizerBox=new QCheckBox(tr("Audio spectrum visualizer"),settingsPage);visualizerBox->setToolTip(tr("Enable spectrum visualization for the next audio track"));visualizerBox->setChecked(QSettings().value("audio/visualizerEnabled",false).toBool());m_media->setVisualizerEnabled(visualizerBox->isChecked());m_visualizerToggles.append(visualizerBox);connect(visualizerBox,&QCheckBox::toggled,this,&MainWindow::setSpectrumVisualizerEnabled);settingsLayout->addWidget(visualizerBox);
  settingsLayout->addWidget(new QLabel(tr("Motion & Wave Animation"),generalSettingsPage));
  auto *motionBox=new QComboBox(generalSettingsPage);motionBox->addItem(tr("Full"),QStringLiteral("full"));motionBox->addItem(tr("Subtle"),QStringLiteral("subtle"));motionBox->addItem(tr("Off"),QStringLiteral("off"));motionBox->setCurrentIndex(qMax(0,motionBox->findData(QSettings().value(QStringLiteral("appearance/motion"),QStringLiteral("full")).toString())));settingsLayout->addWidget(motionBox);connect(motionBox,qOverload<int>(&QComboBox::activated),this,[this,motionBox](int index){const QString mode=motionBox->itemData(index).toString();QSettings().setValue(QStringLiteral("appearance/motion"),mode);if(m_seek)m_seek->setMotionMode(mode);if(m_bottomSeek)m_bottomSeek->setMotionMode(mode);if(m_auroraBackdrop)m_auroraBackdrop->setMotionMode(mode);});
  settingsLayout->addWidget(new QLabel(tr("UI Click Sound"),generalSettingsPage));auto *clickSoundBox=new QComboBox(generalSettingsPage);clickSoundBox->addItem(tr("On"),true);clickSoundBox->addItem(tr("Off"),false);clickSoundBox->setCurrentIndex(QSettings().value(QStringLiteral("appearance/uiClickSound"),true).toBool()?0:1);settingsLayout->addWidget(clickSoundBox);connect(clickSoundBox,qOverload<int>(&QComboBox::activated),this,[clickSoundBox](int index){QSettings().setValue(QStringLiteral("appearance/uiClickSound"),clickSoundBox->itemData(index).toBool());});
  auto *decoderTitle=new QLabel(tr("Codec-specific decode preferences"),decoderSettingsPage);decoderTitle->setStyleSheet(QStringLiteral("font-size:20px;font-weight:800;"));decoderLayout->addWidget(decoderTitle);
 decoderLayout->addWidget(new QLabel(tr("Choose how Infinity Player should decode media encoded with each video codec."),decoderSettingsPage));
 auto *decoderForm=new QFormLayout;
 auto *h264Mode=new QComboBox(decoderSettingsPage);h264Mode->addItem(tr("Automatic · use GPU when supported"),QStringLiteral("auto"));h264Mode->addItem(tr("Software decoding only"),QStringLiteral("software"));
 auto *hevcMode=new QComboBox(decoderSettingsPage);hevcMode->addItem(tr("Automatic · use GPU when supported"),QStringLiteral("auto"));hevcMode->addItem(tr("Software decoding only"),QStringLiteral("software"));
 const QString legacyDecodeMode=QSettings().value(QStringLiteral("video/decodeMode"),QStringLiteral("auto")).toString();
 const QString savedH264Mode=QSettings().value(QStringLiteral("video/h264DecodeMode"),legacyDecodeMode).toString();
 const QString savedHevcMode=QSettings().value(QStringLiteral("video/hevcDecodeMode"),legacyDecodeMode).toString();
 h264Mode->setCurrentIndex(qMax(0,h264Mode->findData(savedH264Mode)));
 hevcMode->setCurrentIndex(qMax(0,hevcMode->findData(savedHevcMode)));
 decoderForm->addRow(tr("H.264 / AVC"),h264Mode);decoderForm->addRow(tr("H.265 / HEVC"),hevcMode);decoderLayout->addLayout(decoderForm);
 auto *decoderStatus=new QLabel(decoderSettingsPage);decoderStatus->setWordWrap(true);decoderStatus->setObjectName(QStringLiteral("decoderPolicyStatus"));decoderLayout->addWidget(decoderStatus);
 auto *decoderInfo=new QLabel(tr("The codec is built into the video file or stream. These settings choose the decode method; they do not convert H.264 video into H.265 or H.265 into H.264. Changes apply to media opened after the setting is changed. On NVIDIA GT 710 (Kepler), H.265/HEVC hardware decode is unsupported, so Automatic uses software decoding for HEVC."),decoderSettingsPage);decoderInfo->setWordWrap(true);decoderLayout->addWidget(decoderInfo);
 auto *codecHardwareNote=new QLabel(tr("libVLC 3 uses one shared hardware-decoding switch for its video codecs. If either codec is set to Software only, Infinity Player uses software decoding for both H.264 and H.265. Choose Automatic for both to let the GPU decode supported formats and fall back to the CPU when the GPU cannot decode that codec/profile."),decoderSettingsPage);codecHardwareNote->setWordWrap(true);decoderLayout->addWidget(codecHardwareNote);
 auto applyCodecDecodePreferences=[this,h264Mode,hevcMode,decoderStatus]{
  const QString h264=h264Mode->currentData().toString();const QString hevc=hevcMode->currentData().toString();
  const bool softwareOnly=h264==QStringLiteral("software")||hevc==QStringLiteral("software");
  QSettings settings;settings.setValue(QStringLiteral("video/h264DecodeMode"),h264);settings.setValue(QStringLiteral("video/hevcDecodeMode"),hevc);settings.setValue(QStringLiteral("video/decodeMode"),softwareOnly?QStringLiteral("software"):QStringLiteral("auto"));
  if(m_media)m_media->setHardwareDecodingEnabled(!softwareOnly);
  const QString policy=softwareOnly?tr("Selected policy: Software decoding for both H.264 and H.265. At least one codec is set to Software only."):tr("Selected policy: Automatic hardware decoding for both codecs, with software fallback when unsupported.");
  decoderStatus->setText(policy+QStringLiteral("\n")+tr("Restart Infinity Player after changing these preferences so the shared libVLC instance policy is re-created. Current playback is not restarted automatically."));
 };
 connect(h264Mode,qOverload<int>(&QComboBox::activated),this,[applyCodecDecodePreferences](int){applyCodecDecodePreferences();});
 connect(hevcMode,qOverload<int>(&QComboBox::activated),this,[applyCodecDecodePreferences](int){applyCodecDecodePreferences();});
 applyCodecDecodePreferences();decoderLayout->addStretch();settingsLayout->addWidget(new QLabel(tr("Audio output device"),settingsPage));auto *audioDeviceRow=new QHBoxLayout;auto *audioDeviceBox=new QComboBox(settingsPage);auto *refreshAudioDevices=new QPushButton(tr("Refresh devices"),settingsPage);audioDeviceRow->addWidget(audioDeviceBox,1);audioDeviceRow->addWidget(refreshAudioDevices);settingsLayout->addLayout(audioDeviceRow);auto refreshOutputDevices=[this,audioDeviceBox]{const QString preferred=QSettings().value(QStringLiteral("audio/outputDevice")).toString();QSignalBlocker blocker(audioDeviceBox);audioDeviceBox->clear();audioDeviceBox->addItem(tr("System default"),QString());for(const auto &device:m_media->audioOutputDevices())audioDeviceBox->addItem(device.second,device.first);int index=audioDeviceBox->findData(preferred);if(index<0)index=0;audioDeviceBox->setCurrentIndex(index);m_media->setAudioOutputDevice(audioDeviceBox->currentData().toString());};refreshOutputDevices();connect(refreshAudioDevices,&QPushButton::clicked,this,refreshOutputDevices);connect(audioDeviceBox,qOverload<int>(&QComboBox::activated),this,[this,audioDeviceBox]{const QString id=audioDeviceBox->currentData().toString();if(m_media->setAudioOutputDevice(id)){QSettings().setValue(QStringLiteral("audio/outputDevice"),id);m_status->setText(id.isEmpty()?tr("Audio output: system default requested."):tr("Audio output device selection requested."));}});settingsLayout->addWidget(new QLabel(tr("Select the Windows output device for playback. Refresh after connecting or disconnecting Bluetooth/USB headphones."),settingsPage));settingsLayout->addWidget(new QLabel(tr("Network / IPTV buffering"),settingsPage));auto *cacheBox=new QComboBox(settingsPage);cacheBox->addItem(tr("Low latency · 2 seconds"),2000);cacheBox->addItem(tr("Balanced · 4 seconds"),4000);cacheBox->addItem(tr("Stable · 8 seconds"),8000);cacheBox->setCurrentIndex(qMax(0,cacheBox->findData(QSettings().value(QStringLiteral("network/bufferMs"),4000).toInt())));m_media->setNetworkCaching(cacheBox->currentData().toInt());connect(cacheBox,qOverload<int>(&QComboBox::activated),this,[this,cacheBox](int i){const int milliseconds=cacheBox->itemData(i).toInt();QSettings().setValue(QStringLiteral("network/bufferMs"),milliseconds);m_media->setNetworkCaching(milliseconds);});settingsLayout->addWidget(cacheBox);settingsLayout->addWidget(new QLabel(tr("Buffer changes apply to newly opened network streams. Higher buffering can reduce interruptions but adds startup delay."),settingsPage));settingsLayout->addWidget(new QLabel(tr("Player settings such as volume, equalizer, playlist and window layout are saved automatically."),settingsPage));auto *diagnosticsButton=new QPushButton(tr("Open playback diagnostics log"),settingsPage);diagnosticsButton->setToolTip(tr("Opens the private local libVLC warning/error log. Review and redact signed URLs or account tokens before sharing it."));connect(diagnosticsButton,&QPushButton::clicked,this,[this]{QDesktopServices::openUrl(QUrl::fromLocalFile(m_media->diagnosticsLogPath()));});settingsLayout->addWidget(diagnosticsButton);settingsLayout->addStretch();m_pages->addWidget(settingsPage);
 auto *musicSettingsPage=new QWidget(settingsTabs);auto *musicLayout=new QVBoxLayout(musicSettingsPage);auto *musicTitle=new QLabel(tr("Music Settings"),musicSettingsPage);musicTitle->setStyleSheet(QStringLiteral("font-size:24px;font-weight:800;"));musicLayout->addWidget(musicTitle);musicLayout->addWidget(new QLabel(tr("Native audio processing controls."),musicSettingsPage));musicLayout->addWidget(new QLabel(tr("Default equalizer preset"),musicSettingsPage));auto *musicPreset=new QComboBox(musicSettingsPage);for(const QString &name:{QStringLiteral("Custom"),QStringLiteral("Flat"),QStringLiteral("Bass Boost"),QStringLiteral("Vocal"),QStringLiteral("Rock"),QStringLiteral("Pop"),QStringLiteral("Classical"),QStringLiteral("Night Mode")})musicPreset->addItem(name,name);const QString savedMusicPreset=QSettings().value(QStringLiteral("audio/defaultPreset"),QStringLiteral("Custom")).toString();musicPreset->setCurrentIndex(qMax(0,musicPreset->findData(savedMusicPreset)));musicLayout->addWidget(musicPreset);connect(musicPreset,qOverload<int>(&QComboBox::activated),this,[this,musicPreset](int index){const QString name=musicPreset->itemData(index).toString();QSettings().setValue(QStringLiteral("audio/defaultPreset"),name);if(name!=QStringLiteral("Custom"))this->applyMusicPreset(name);});if(savedMusicPreset!=QStringLiteral("Custom"))this->applyMusicPreset(savedMusicPreset);musicLayout->addWidget(new QLabel(tr("Sleep timer"),musicSettingsPage));auto *sleepTimerBox=new QComboBox(musicSettingsPage);sleepTimerBox->addItem(tr("Off"),0);sleepTimerBox->addItem(tr("15 minutes"),15);sleepTimerBox->addItem(tr("30 minutes"),30);sleepTimerBox->addItem(tr("60 minutes"),60);sleepTimerBox->addItem(tr("90 minutes"),90);musicLayout->addWidget(sleepTimerBox);m_sleepTimer=new QTimer(this);m_sleepTimer->setSingleShot(true);connect(m_sleepTimer,&QTimer::timeout,this,[this]{m_media->stop();if(m_eqTestSignalActive)cleanupEqualizerTestSignal(500);if(m_status)m_status->setText(tr("Sleep timer stopped playback."));});connect(sleepTimerBox,qOverload<int>(&QComboBox::activated),this,[this,sleepTimerBox](int index){const int minutes=sleepTimerBox->itemData(index).toInt();m_sleepTimer->stop();if(minutes>0)m_sleepTimer->start(minutes*60*1000);});musicLayout->addWidget(new QLabel(tr("Sleep timer applies to the current app session. Crossfade and advanced pitch controls are not exposed until the native engine can guarantee their behavior."),musicSettingsPage));musicLayout->addStretch();auto *bassTitle=new QLabel(m_media->hasTwentyBandAudioEngine()?tr("Sub-Bass Boost · 50 Hz"):tr("Sub-Bass Boost · 60 Hz"),musicSettingsPage);musicLayout->addWidget(bassTitle);auto *bassValue=new QLabel(musicSettingsPage);const double savedBass=qBound(0.0,QSettings().value(QStringLiteral("audio/subBassBoostDb"),0.0).toDouble(),12.0);bassValue->setText(QStringLiteral("%1 dB").arg(savedBass,0,'f',1));auto *bassSlider=new QSlider(Qt::Horizontal,musicSettingsPage);bassSlider->setRange(0,24);bassSlider->setValue(qRound(savedBass*2.0));musicLayout->addWidget(bassValue);musicLayout->addWidget(bassSlider);connect(bassSlider,&QSlider::valueChanged,this,[this,bassValue](int value){const float db=static_cast<float>(value)/2.0f;const QString label=QStringLiteral("%1 dB").arg(db,0,'f',1);bassValue->setText(label);QSettings().setValue(QStringLiteral("audio/subBassBoostDb"),db);if(m_media)m_media->setSubBassBoost(db);});
  musicLayout->addWidget(new QLabel(tr("Stereo Balance"),musicSettingsPage));
  auto *balanceValue=new QLabel(musicSettingsPage);
  auto *balanceSlider=new QSlider(Qt::Horizontal,musicSettingsPage);
  balanceSlider->setRange(-100,100);
  const float savedBalance=qBound(-1.0f,QSettings().value(QStringLiteral("audio/stereoBalance"),0.0).toFloat(),1.0f);
  balanceSlider->setValue(qRound(savedBalance*100.0f));
  const auto balanceText=[](int value){
   if(value==0)return QStringLiteral("Center");
   if(value<0)return QStringLiteral("Left %1%").arg(-value);
   return QStringLiteral("Right %1%").arg(value);
  };
  balanceValue->setText(balanceText(balanceSlider->value()));
  musicLayout->addWidget(balanceValue);
  musicLayout->addWidget(balanceSlider);
  balanceSlider->setEnabled(m_media&&m_media->hasTwentyBandAudioEngine());
  if(!balanceSlider->isEnabled())balanceSlider->setToolTip(tr("Stereo balance requires the native PCM audio engine; the ten-band libVLC fallback does not provide this processing path."));
  connect(balanceSlider,&QSlider::valueChanged,this,[this,balanceValue,balanceText](int value){
   balanceValue->setText(balanceText(value));
   const float balance=static_cast<float>(value)/100.0f;
   QSettings().setValue(QStringLiteral("audio/stereoBalance"),balance);
   if(m_media)m_media->setStereoBalance(balance);
  });
  auto *onlineArtworkBox=new QCheckBox(tr("Look up missing album art online (iTunes)"),musicSettingsPage);
  onlineArtworkBox->setToolTip(tr("When a local audio track has no embedded or sidecar cover, search the iTunes catalog using its title and artist. The lookup is optional and sends those tags to Apple."));
  onlineArtworkBox->setChecked(QSettings().value(QStringLiteral("music/onlineAlbumArt"),false).toBool());
  musicLayout->addWidget(onlineArtworkBox);
  connect(onlineArtworkBox,&QCheckBox::toggled,this,[this](bool enabled){
   QSettings().setValue(QStringLiteral("music/onlineAlbumArt"),enabled);
   if(enabled&&!m_currentMediaLocation.isEmpty()&&m_artworkLabel&&!m_artworkLabel->text().isEmpty()){
    const QString location=m_currentMediaLocation;
    QTimer::singleShot(3800,this,[this,location]{
     if(m_currentMediaLocation==location&&m_artworkLabel&&!m_artworkLabel->text().isEmpty())
      lookupOnlineAlbumArtwork(location);
    });
   }
  });
  auto *pitchBox=new QCheckBox(tr("Preserve pitch when playback speed changes"),musicSettingsPage);pitchBox->setChecked(QSettings().value(QStringLiteral("audio/preservePitch"),true).toBool());musicLayout->addWidget(pitchBox);connect(pitchBox,&QCheckBox::toggled,this,[this](bool enabled){QSettings().setValue(QStringLiteral("audio/preservePitch"),enabled);if(m_status)m_status->setText(tr("Pitch preservation preference saved. Restart Infinity Player to recreate the VLC audio engine."));});musicLayout->addWidget(new QLabel(tr("Pitch preservation uses VLC audio time-stretching and takes effect after restarting the app. Overlapping crossfade and true gapless transitions are not exposed until the native engine can guarantee their timing."),musicSettingsPage));
  settingsTabs->insertTab(1,musicSettingsPage,tr("Music Settings"));
  auto *profileSettingsPage=new QWidget(settingsTabs);auto *profileLayout=new QVBoxLayout(profileSettingsPage);auto *profileHeading=new QLabel(tr("Offline Profile"),profileSettingsPage);profileHeading->setStyleSheet(QStringLiteral("font-size:20px;font-weight:800;"));profileLayout->addWidget(profileHeading);auto *profileNameLabel=new QLabel(profileSettingsPage);profileNameLabel->setStyleSheet(QStringLiteral("font-size:16px;font-weight:800;"));profileLayout->addWidget(profileNameLabel);auto *profileBioLabel=new QLabel(profileSettingsPage);profileBioLabel->setWordWrap(true);profileLayout->addWidget(profileBioLabel);auto refreshProfileSummary=[this,profileNameLabel,profileBioLabel]{const QString active=m_library.activeProfile();QSettings metadata;metadata.beginGroup(QStringLiteral("profiles/metadata/")+active);const QString display=metadata.value(QStringLiteral("displayName"),active).toString().trimmed();const QString bio=metadata.value(QStringLiteral("bio")).toString().trimmed();metadata.endGroup();profileNameLabel->setText(display.isEmpty()?active:display+QStringLiteral("  ·  ")+active);profileBioLabel->setText(bio.isEmpty()?tr("No profile bio is set. This profile and its Library data are stored locally on this PC."):bio);};refreshProfileSummary();connect(profileBox,&QComboBox::currentTextChanged,this,[refreshProfileSummary](const QString &){refreshProfileSummary();});auto *profileActions=new QHBoxLayout;auto *manageProfilesButton=new QPushButton(tr("Manage profiles & backups"),profileSettingsPage);auto *manageFoldersButton=new QPushButton(tr("Manage Library folders"),profileSettingsPage);auto *addFolderButton=new QPushButton(tr("Add folder & scan"),profileSettingsPage);profileActions->addWidget(manageProfilesButton);profileActions->addWidget(manageFoldersButton);profileActions->addWidget(addFolderButton);profileActions->addStretch();profileLayout->addLayout(profileActions);connect(manageProfilesButton,&QPushButton::clicked,this,[newProfile,refreshProfileSummary]{newProfile->click();refreshProfileSummary();});connect(manageFoldersButton,&QPushButton::clicked,this,&MainWindow::manageLibraryFolders);connect(addFolderButton,&QPushButton::clicked,this,&MainWindow::addFolderToLibrary);profileLayout->addWidget(new QLabel(tr("Profile switching, editing, avatar and bio changes, and .ipprofile export/import are available in the profile manager. Folder registrations are isolated per profile; forgetting a folder never deletes the underlying media files."),profileSettingsPage));
  auto *privacyHeading=new QLabel(tr("Privacy & Storage"),profileSettingsPage);privacyHeading->setStyleSheet(QStringLiteral("font-size:17px;font-weight:850;padding-top:8px;"));profileLayout->addWidget(privacyHeading);
  auto *rememberRecent=new QCheckBox(tr("Remember recent media in this profile"),profileSettingsPage);const QString rememberRecentKey=ProfileStateStore::settingsKey(m_library.activeProfile(),QStringLiteral("privacy/rememberRecent"));rememberRecent->setChecked(QSettings().value(rememberRecentKey,true).toBool());profileLayout->addWidget(rememberRecent);connect(rememberRecent,&QCheckBox::toggled,this,[this](bool enabled){QSettings().setValue(ProfileStateStore::settingsKey(m_library.activeProfile(),QStringLiteral("privacy/rememberRecent")),enabled);});auto refreshRememberRecent=[this,rememberRecent]{QSignalBlocker blocker(rememberRecent);rememberRecent->setChecked(QSettings().value(ProfileStateStore::settingsKey(m_library.activeProfile(),QStringLiteral("privacy/rememberRecent")),true).toBool());};m_pageRefreshers.append(refreshRememberRecent);
  auto *clearActivityButton=new QPushButton(tr("Clear history, play counts & favourites…"),profileSettingsPage);profileLayout->addWidget(clearActivityButton);connect(clearActivityButton,&QPushButton::clicked,this,[this]{if(QMessageBox::question(this,tr("Clear personal activity"),tr("Clear recent history, play counts and favourites for the active profile? Your Library files and original media will not be deleted."))!=QMessageBox::Yes)return;m_library.clearPersonalActivity();for(const auto &refresh:m_pageRefreshers)if(refresh)refresh();if(m_status)m_status->setText(tr("History, play counts and favourites cleared for this profile."));});
  auto *storageSummary=new QLabel(profileSettingsPage);storageSummary->setWordWrap(true);auto updateStorageSummary=[storageSummary]{const QString root=QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);qint64 bytes=0;QDirIterator iterator(root,QDir::Files,QDirIterator::Subdirectories);while(iterator.hasNext()){const QFileInfo info(iterator.next());if(info.isFile())bytes+=info.size();}storageSummary->setText(QObject::tr("Infinity Player app data: %1 MB. Media files remain in their original folders; the native app indexes locations and does not copy or delete the source media.").arg(static_cast<double>(bytes)/(1024.0*1024.0),0,'f',2));};updateStorageSummary();profileLayout->addWidget(storageSummary);auto *refreshStorage=new QPushButton(tr("Refresh storage usage"),profileSettingsPage);profileLayout->addWidget(refreshStorage);connect(refreshStorage,&QPushButton::clicked,this,updateStorageSummary);
  profileLayout->addStretch();settingsTabs->insertTab(2,profileSettingsPage,tr("Profile & Folders"));
 settingsTabs->setDocumentMode(true);settingsTabs->setMovable(false);settingsTabs->setUsesScrollButtons(true);
 auto wrapSettingsPage=[settingsTabs](QWidget *page,const QString &tabName,const QString &objectName){
  if(!page)return;
  const int tabIndex=settingsTabs->indexOf(page);if(tabIndex<0)return;
  if(page->layout())page->layout()->activate();
  const int contentHeight=qMax(page->sizeHint().height(),page->minimumHeight());
  page->setMinimumHeight(contentHeight);
  settingsTabs->removeTab(tabIndex);
  auto *scroll=new QScrollArea(settingsTabs);scroll->setObjectName(objectName);scroll->setWidgetResizable(true);scroll->setFrameShape(QFrame::NoFrame);
  scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
  scroll->setWidget(page);
  settingsTabs->insertTab(tabIndex,scroll,tabName);
 };
 wrapSettingsPage(generalSettingsPage,tr("General & Appearance"),QStringLiteral("settingsGeneralScroll"));
 wrapSettingsPage(musicSettingsPage,tr("Music Settings"),QStringLiteral("settingsMusicScroll"));
 wrapSettingsPage(profileSettingsPage,tr("Profile & Folders"),QStringLiteral("settingsProfileScroll"));
 wrapSettingsPage(decoderSettingsPage,tr("Video Decoder"),QStringLiteral("settingsDecoderScroll"));
 m_playlist=new QListWidget(this);
 m_playlist->setAlternatingRowColors(true);
 m_playlist->setIconSize(QSize(56,40));
 m_playlist->setDragDropMode(QAbstractItemView::InternalMove);
 m_playlist->setDefaultDropAction(Qt::MoveAction);
 auto *iptvPage=new QWidget(m_pages);iptvPage->setObjectName(QStringLiteral("iptvManagementPage"));
 auto *iptvLayout=new QVBoxLayout(iptvPage);iptvLayout->setContentsMargins(20,18,20,20);iptvLayout->setSpacing(12);
 auto *iptvHeader=new QHBoxLayout;auto *iptvTitle=new QLabel(tr("IPTV"),iptvPage);iptvTitle->setObjectName(QStringLiteral("pageHeading"));iptvHeader->addWidget(iptvTitle);iptvHeader->addStretch();
 auto *iptvShow=new QPushButton(tr("Open player queue"),iptvPage);iptvShow->setObjectName(QStringLiteral("homeActionSecondary"));iptvHeader->addWidget(iptvShow);iptvLayout->addLayout(iptvHeader);
 auto *iptvDescription=new QLabel(tr("Import and manage M3U / M3U8 channel lists. Select a channel to play it in the native player; XMLTV guide data can be loaded separately."),iptvPage);iptvDescription->setObjectName(QStringLiteral("pageDescription"));iptvDescription->setWordWrap(true);iptvLayout->addWidget(iptvDescription);
 auto *iptvCard=new QFrame(iptvPage);iptvCard->setObjectName(QStringLiteral("iptvManagementCard"));auto *iptvCardLayout=new QVBoxLayout(iptvCard);iptvCardLayout->setContentsMargins(16,14,16,14);iptvCardLayout->setSpacing(10);
 auto *iptvActions=new QHBoxLayout;iptvActions->setObjectName(QStringLiteral("iptvActionLayout"));
 auto *iptvImport=new QPushButton(tr("Import M3U file"),iptvPage);auto *iptvUrl=new QLineEdit(iptvPage);iptvUrl->setObjectName(QStringLiteral("iptvPlaylistUrl"));iptvUrl->setClearButtonEnabled(true);iptvUrl->setPlaceholderText(tr("https://server.example/live/playlist.m3u8"));auto *iptvFetch=new QPushButton(tr("Import URL"),iptvPage);auto *iptvOpen=new QPushButton(tr("Play URL"),iptvPage);
 iptvActions->addWidget(iptvImport);iptvActions->addWidget(iptvUrl,1);iptvActions->addWidget(iptvFetch);iptvActions->addWidget(iptvOpen);iptvCardLayout->addLayout(iptvActions);
 auto *iptvChannelHeader=new QHBoxLayout;auto *iptvChannelTitle=new QLabel(tr("Channels in current queue"),iptvPage);iptvChannelTitle->setObjectName(QStringLiteral("homeSectionTitle"));auto *iptvChannelCount=new QLabel(iptvPage);iptvChannelCount->setObjectName(QStringLiteral("mediaResultsSummary"));iptvChannelHeader->addWidget(iptvChannelTitle);iptvChannelHeader->addStretch();iptvChannelHeader->addWidget(iptvChannelCount);auto *iptvExportSelected=new QPushButton(tr("Export selected"),iptvPage);iptvExportSelected->setObjectName(QStringLiteral("iptvExportSelected"));iptvChannelHeader->addWidget(iptvExportSelected);iptvCardLayout->addLayout(iptvChannelHeader);
 auto *iptvChannelSearch=new QLineEdit(iptvPage);iptvChannelSearch->setObjectName(QStringLiteral("iptvChannelSearch"));iptvChannelSearch->setClearButtonEnabled(true);iptvChannelSearch->setPlaceholderText(tr("Search channels and playlist entries…"));iptvCardLayout->addWidget(iptvChannelSearch);
 auto *iptvChannelProxy=new QSortFilterProxyModel(iptvPage);iptvChannelProxy->setSourceModel(m_playlist->model());iptvChannelProxy->setFilterKeyColumn(0);iptvChannelProxy->setFilterRole(Qt::DisplayRole);iptvChannelProxy->setFilterCaseSensitivity(Qt::CaseInsensitive);iptvChannelProxy->setDynamicSortFilter(true);
 auto *iptvChannelView=new QListView(iptvPage);iptvChannelView->setObjectName(QStringLiteral("iptvChannelBrowser"));iptvChannelView->setModel(iptvChannelProxy);iptvChannelView->setAlternatingRowColors(true);iptvChannelView->setIconSize(QSize(64,44));iptvChannelView->setMinimumHeight(220);iptvChannelView->setSelectionMode(QAbstractItemView::ExtendedSelection);iptvChannelView->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);iptvCardLayout->addWidget(iptvChannelView,1);
 auto updateIptvChannelCount=[iptvChannelProxy,iptvChannelCount]{iptvChannelCount->setText(QObject::tr("%1 channel(s)").arg(iptvChannelProxy->rowCount()));};
 connect(iptvChannelSearch,&QLineEdit::textChanged,iptvChannelProxy,&QSortFilterProxyModel::setFilterFixedString);
 connect(iptvChannelSearch,&QLineEdit::textChanged,this,[updateIptvChannelCount](const QString&){updateIptvChannelCount();});
 connect(m_playlist->model(),&QAbstractItemModel::rowsInserted,this,[updateIptvChannelCount]{updateIptvChannelCount();});
 connect(m_playlist->model(),&QAbstractItemModel::rowsRemoved,this,[updateIptvChannelCount]{updateIptvChannelCount();});
 connect(m_playlist->model(),&QAbstractItemModel::modelReset,this,updateIptvChannelCount);updateIptvChannelCount();
 connect(iptvChannelView,&QListView::clicked,this,[this,iptvChannelProxy](const QModelIndex &proxyIndex){const QModelIndex sourceIndex=iptvChannelProxy->mapToSource(proxyIndex);if(sourceIndex.isValid())m_playlist->setCurrentRow(sourceIndex.row());});
 connect(iptvChannelView,&QListView::doubleClicked,this,[this,iptvChannelProxy](const QModelIndex &proxyIndex){const QModelIndex sourceIndex=iptvChannelProxy->mapToSource(proxyIndex);if(sourceIndex.isValid())playPlaylistRow(sourceIndex.row());});
 connect(iptvExportSelected,&QPushButton::clicked,this,[this,iptvChannelProxy,iptvChannelView]{
  const QModelIndexList selectedRows=iptvChannelView->selectionModel()->selectedRows();
  if(selectedRows.isEmpty()){QMessageBox::information(this,tr("Export selected IPTV items"),tr("Select one or more channels to export."));return;}
  const QString path=QFileDialog::getSaveFileName(this,tr("Export selected IPTV items"),QStringLiteral("Infinity-Selected-Channels.m3u"),tr("M3U playlist (*.m3u);;M3U8 playlist (*.m3u8)"));
  if(path.isEmpty())return;
  QSaveFile file(path);
  if(!file.open(QIODevice::WriteOnly|QIODevice::Text)){QMessageBox::warning(this,tr("Export selected IPTV items"),tr("Could not write the selected file."));return;}
  QTextStream stream(&file);
  stream << "#EXTM3U\n";
  QSet<int> exportedRows;
  auto cleanAttribute=[](QString value){value.remove(QLatin1Char('"'));value.replace(QLatin1Char('\r'),QLatin1Char(' '));value.replace(QLatin1Char('\n'),QLatin1Char(' '));return value;};
  int exported=0;
  for(const QModelIndex &proxyIndex:selectedRows){
   const QModelIndex sourceIndex=iptvChannelProxy->mapToSource(proxyIndex);
   const int row=sourceIndex.row();
   if(!sourceIndex.isValid()||row<0||row>=m_playlistPaths.size()||exportedRows.contains(row))continue;
   exportedRows.insert(row);
   QString title=row<m_playlistTitles.size()?m_playlistTitles.at(row):QString();
   if(title.isEmpty())title=QFileInfo(m_playlistPaths.at(row)).fileName();
   QString group=row<m_playlistGroups.size()?m_playlistGroups.at(row):QString();
   QString logo=row<m_playlistLogos.size()?m_playlistLogos.at(row):QString();
   QString tvgId=row<m_playlistTvgIds.size()?m_playlistTvgIds.at(row):QString();
   title=cleanAttribute(title);group=cleanAttribute(group);logo=cleanAttribute(logo);tvgId=cleanAttribute(tvgId);
   QString url=m_playlistPaths.at(row);url.remove(QLatin1Char('\r'));url.remove(QLatin1Char('\n'));
   stream << "#EXTINF:-1";
   if(!group.isEmpty())stream << " group-title=\"" << group << '"';
   if(!logo.isEmpty())stream << " tvg-logo=\"" << logo << '"';
   if(!tvgId.isEmpty())stream << " tvg-id=\"" << tvgId << '"';
   stream << ',' << title << '\n' << url << '\n';
   ++exported;
  }
  if(exported==0){file.cancelWriting();QMessageBox::information(this,tr("Export selected IPTV items"),tr("No valid queue entries were selected."));return;}
  stream.flush();
  if(stream.status()!=QTextStream::Ok){file.cancelWriting();QMessageBox::warning(this,tr("Export selected IPTV items"),tr("Could not write the selected playlist data."));return;}
  if(!file.commit()){QMessageBox::warning(this,tr("Export selected IPTV items"),tr("Could not finish writing the playlist."));return;}
  m_status->setText(tr("Exported %1 selected IPTV item(s): %2").arg(exported).arg(path));
 });
 iptvCardLayout->addWidget(new QLabel(tr("Channel actions use the shared Now Playing queue. The EPG panel below imports local or remote XMLTV guides."),iptvPage));iptvLayout->addWidget(iptvCard,1);
 auto *epgCard=new QFrame(iptvPage);epgCard->setObjectName(QStringLiteral("epgImportCard"));auto *epgLayout=new QVBoxLayout(epgCard);epgLayout->setContentsMargins(16,12,16,12);epgLayout->setSpacing(8);
 auto *epgTitle=new QLabel(tr("TV Guide · XMLTV / EPG"),epgCard);epgTitle->setObjectName(QStringLiteral("homeSectionTitle"));epgLayout->addWidget(epgTitle);
 auto *epgActions=new QHBoxLayout;epgActions->setObjectName(QStringLiteral("iptvActionLayout"));auto *epgImport=new QPushButton(tr("Import local EPG file"),epgCard);auto *epgUrl=new QLineEdit(epgCard);epgUrl->setClearButtonEnabled(true);epgUrl->setPlaceholderText(tr("XMLTV feed URL · https://server.example/guide.xml"));auto *epgRefresh=new QPushButton(tr("Import / Refresh URL"),epgCard);epgActions->addWidget(epgImport);epgActions->addWidget(epgUrl,1);epgActions->addWidget(epgRefresh);epgLayout->addLayout(epgActions);iptvLayout->addWidget(epgCard);
 connect(epgImport,&QPushButton::clicked,this,&MainWindow::importXmltvEpg);connect(epgRefresh,&QPushButton::clicked,this,[this,epgUrl]{importXmltvEpgUrl(epgUrl->text());});
 connect(iptvImport,&QPushButton::clicked,this,&MainWindow::addPlaylistFiles);connect(iptvFetch,&QPushButton::clicked,this,[this,iptvUrl]{importM3uUrl(iptvUrl->text());});connect(iptvOpen,&QPushButton::clicked,this,[this,iptvUrl]{if(!iptvUrl->text().trimmed().isEmpty())openFile(iptvUrl->text().trimmed());});connect(iptvShow,&QPushButton::clicked,this,[this]{showNowPlaying();m_playlistDock->show();});m_pages->addWidget(iptvPage);
 auto *onlinePage=new QWidget(m_pages);onlinePage->setObjectName(QStringLiteral("onlineVideoPage"));auto *onlineLayout=new QVBoxLayout(onlinePage);onlineLayout->setContentsMargins(20,18,20,20);onlineLayout->setSpacing(12);
 auto *onlineTitle=new QLabel(tr("Online Video"),onlinePage);onlineTitle->setObjectName(QStringLiteral("pageHeading"));onlineLayout->addWidget(onlineTitle);
 auto *onlineDescription=new QLabel(tr("Play direct media links or resolve public YouTube videos and playlists natively. No browser or WebView is embedded; captions are handled separately from local subtitles."),onlinePage);onlineDescription->setObjectName(QStringLiteral("pageDescription"));onlineDescription->setWordWrap(true);onlineLayout->addWidget(onlineDescription);
 auto *onlineCard=new QFrame(onlinePage);onlineCard->setObjectName(QStringLiteral("onlineVideoCard"));auto *onlineCardLayout=new QVBoxLayout(onlineCard);onlineCardLayout->setContentsMargins(16,14,16,14);onlineCardLayout->setSpacing(10);
 auto *onlineUrl=new QLineEdit(onlinePage);onlineUrl->setObjectName(QStringLiteral("onlineVideoUrl"));onlineUrl->setClearButtonEnabled(true);onlineUrl->setPlaceholderText(tr("YouTube video / playlist URL or direct HTTP(S), HLS and RTSP media URL"));onlineCardLayout->addWidget(onlineUrl);
 auto *onlineRow=new QHBoxLayout;onlineRow->setObjectName(QStringLiteral("onlineActionLayout"));auto *quality=new QComboBox(onlinePage);quality->addItem(tr("Best available"),0);quality->addItem(QStringLiteral("360p"),360);quality->addItem(QStringLiteral("480p"),480);quality->addItem(QStringLiteral("720p"),720);quality->addItem(QStringLiteral("1080p"),1080);quality->addItem(QStringLiteral("1440p"),1440);quality->addItem(QStringLiteral("2160p / 4K"),2160);quality->setCurrentIndex(qMax(0,quality->findData(m_youtubeMaxHeight)));quality->setToolTip(tr("Maximum YouTube video resolution; applies to the next resolved video."));
 connect(quality,qOverload<int>(&QComboBox::currentIndexChanged),this,[this,quality](int){m_youtubeMaxHeight=quality->currentData().toInt();QSettings().setValue(QStringLiteral("online/youtubeMaxHeight"),m_youtubeMaxHeight);});
 auto *onlinePlay=new QPushButton(tr("Play video"),onlinePage);auto *onlinePlaylist=new QPushButton(tr("Import YouTube playlist"),onlinePage);auto *onlineShow=new QPushButton(tr("Show queue"),onlinePage);onlineRow->addWidget(quality);onlineRow->addWidget(onlinePlay);onlineRow->addWidget(onlinePlaylist);onlineRow->addWidget(onlineShow);onlineCardLayout->addLayout(onlineRow);
 auto *captionsBox=new QCheckBox(tr("Auto captions · prefer Hindi, then English"),onlinePage);captionsBox->setChecked(m_youtubeCaptionsEnabled);captionsBox->setToolTip(tr("Fetch subtitle text only; no video file is downloaded."));connect(captionsBox,&QCheckBox::toggled,this,[this](bool enabled){m_youtubeCaptionsEnabled=enabled;QSettings().setValue(QStringLiteral("online/youtubeCaptions"),enabled);});onlineCardLayout->addWidget(captionsBox);onlineLayout->addWidget(onlineCard,0);
 auto *onlineHelp=new QLabel(tr("Import YouTube playlist adds up to 500 entries to the shared queue and saves a profile-scoped video playlist. Find it under Playlists → Video; use Show queue to review the imported entries."),onlinePage);onlineHelp->setObjectName(QStringLiteral("pageDescription"));onlineHelp->setWordWrap(true);onlineLayout->addWidget(onlineHelp);onlineLayout->addStretch();
 connect(onlinePlay,&QPushButton::clicked,this,[this,onlineUrl]{if(!onlineUrl->text().trimmed().isEmpty())openFile(onlineUrl->text().trimmed());});
 connect(onlinePlaylist,&QPushButton::clicked,this,[this,onlineUrl]{const QString link=onlineUrl->text().trimmed();if(link.isEmpty()){QMessageBox::information(this,tr("YouTube playlist"),tr("Paste a YouTube playlist URL first."));return;}resolveYouTubePlaylist(link);});
 connect(onlineShow,&QPushButton::clicked,this,[this]{showNowPlaying();m_playlistDock->show();});m_pages->addWidget(onlinePage);
 auto *appShell=new QWidget(this);
  appShell->setObjectName(QStringLiteral("appShell"));
  auto *appShellLayout=new QVBoxLayout(appShell);
  appShellLayout->setContentsMargins(12,10,12,10);
  appShellLayout->setSpacing(10);
  auto *globalTopbar=new QWidget(appShell);
  globalTopbar->setObjectName(QStringLiteral("globalTopbar"));
  auto *globalTopbarLayout=new QHBoxLayout(globalTopbar);
  globalTopbarLayout->setContentsMargins(4,0,4,0);
  globalTopbarLayout->setSpacing(10);
  auto *globalMasterSearch=new QLineEdit(globalTopbar);
  globalMasterSearch->setObjectName(QStringLiteral("globalMasterSearch"));
  globalMasterSearch->setClearButtonEnabled(true);
  globalMasterSearch->setPlaceholderText(tr("Master Search"));
  globalMasterSearch->setMinimumHeight(44);
  globalTopbarLayout->addWidget(globalMasterSearch,1);
  auto *globalThemeToggle=new QToolButton(globalTopbar);
  globalThemeToggle->setObjectName(QStringLiteral("globalThemeToggle"));
  globalThemeToggle->setText(QStringLiteral("◐"));
  globalThemeToggle->setToolTip(tr("Toggle Light / Dark theme"));
  globalThemeToggle->setAccessibleName(tr("Toggle Light / Dark theme"));
  globalThemeToggle->setMinimumSize(48,44);
  globalTopbarLayout->addWidget(globalThemeToggle);
  globalTopbarLayout->addWidget(profileBox);
  globalTopbarLayout->addWidget(newProfile);
  connect(globalThemeToggle,&QToolButton::clicked,this,[this,globalThemeToggle]{
    const bool currentlyLight=QSettings().value(QStringLiteral("appearance/theme"),QStringLiteral("dark")).toString()==QStringLiteral("light");
    QSettings().setValue(QStringLiteral("appearance/theme"),currentlyLight?QStringLiteral("dark"):QStringLiteral("light"));
    globalThemeToggle->setText(currentlyLight?QStringLiteral("◐"):QStringLiteral("☼"));
    applyNativeTheme();
  });
  connect(globalMasterSearch,&QLineEdit::textChanged,this,[this](const QString &text){
    if(!m_navigation||!m_pages||m_pages->count()<3)return;
    if(m_navigation->currentRow()!=1)m_navigation->setCurrentRow(1);
    QWidget *searchPage=m_pages->widget(2);
    if(auto *searchInput=searchPage->findChild<QLineEdit*>(QStringLiteral("pageSearch")))searchInput->setText(text);
  });
  connect(globalMasterSearch,&QLineEdit::returnPressed,this,[this]{if(m_navigation)m_navigation->setCurrentRow(1);});
  auto *contentRow=new QWidget(appShell);
  contentRow->setObjectName(QStringLiteral("mainContentRow"));
  auto *contentRowLayout=new QHBoxLayout(contentRow);
  contentRowLayout->setContentsMargins(0,0,0,0);
  contentRowLayout->setSpacing(12);
  contentRowLayout->addWidget(m_pages,1);

  auto *wideRecentRail=new QWidget(contentRow);
  wideRecentRail->setObjectName(QStringLiteral("wideRecentRail"));
  wideRecentRail->setMinimumWidth(280);
  wideRecentRail->setMaximumWidth(300);
  wideRecentRail->setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Expanding);
  auto *wideRecentLayout=new QVBoxLayout(wideRecentRail);
  wideRecentLayout->setContentsMargins(0,0,0,0);
  wideRecentLayout->setSpacing(12);

  auto *wideRecentCard=new QFrame(wideRecentRail);
  wideRecentCard->setObjectName(QStringLiteral("wideRecentCard"));
  auto *wideRecentCardLayout=new QVBoxLayout(wideRecentCard);
  wideRecentCardLayout->setContentsMargins(12,12,12,12);
  wideRecentCardLayout->setSpacing(9);
  auto *wideRecentHeader=new QHBoxLayout;
  wideRecentHeader->setContentsMargins(2,0,2,0);
  auto *wideRecentTitle=new QLabel(tr("Recent Played"),wideRecentCard);
  wideRecentTitle->setObjectName(QStringLiteral("wideRecentTitle"));
  auto *wideRecentClear=new QPushButton(tr("Clear"),wideRecentCard);
  wideRecentClear->setObjectName(QStringLiteral("wideRecentClear"));
  wideRecentHeader->addWidget(wideRecentTitle);
  wideRecentHeader->addStretch();
  wideRecentHeader->addWidget(wideRecentClear);
  wideRecentCardLayout->addLayout(wideRecentHeader);
  auto *rightRecent=new QListWidget(wideRecentCard);
  rightRecent->setObjectName(QStringLiteral("wideRecentList"));
  rightRecent->setFrameShape(QFrame::NoFrame);
  rightRecent->setIconSize(QSize(44,44));
  rightRecent->setWordWrap(true);
  rightRecent->setSelectionMode(QAbstractItemView::SingleSelection);
  rightRecent->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
  rightRecent->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  rightRecent->setMinimumHeight(0);
  wideRecentCardLayout->addWidget(rightRecent,1);
  wideRecentLayout->addWidget(wideRecentCard,1);

  auto *wideNativeInfoCard=new QFrame(wideRecentRail);
  wideNativeInfoCard->setObjectName(QStringLiteral("wideNativeInfoCard"));
  auto *wideNativeInfoLayout=new QVBoxLayout(wideNativeInfoCard);
  wideNativeInfoLayout->setContentsMargins(16,16,16,16);
  wideNativeInfoLayout->setSpacing(6);
  auto *wideNativeInfoTitle=new QLabel(tr("Infinity Player"),wideNativeInfoCard);
  wideNativeInfoTitle->setObjectName(QStringLiteral("wideNativeInfoTitle"));
  auto *wideNativeInfoText=new QLabel(tr("Native Windows edition\nYour library, playlists and playback history stay in your local profile."),wideNativeInfoCard);
  wideNativeInfoText->setObjectName(QStringLiteral("wideNativeInfoText"));
  wideNativeInfoText->setWordWrap(true);
  wideNativeInfoLayout->addWidget(wideNativeInfoTitle);
  wideNativeInfoLayout->addWidget(wideNativeInfoText);
  wideRecentLayout->addWidget(wideNativeInfoCard,0);

  contentRowLayout->addWidget(wideRecentRail);
  wideRecentRail->setVisible(width()>=1280);
  auto refreshWideRecent=[this,rightRecent]{
    rightRecent->clear();
    const QStringList history=m_library.historyItems();
    for(int index=0;index<history.size()&&rightRecent->count()<24;++index){
      const QString path=history.at(index);
      const QUrl mediaUrl(path);
      const QString displayPath=mediaUrl.isLocalFile()?mediaUrl.toLocalFile():((mediaUrl.scheme()==QStringLiteral("http")||mediaUrl.scheme()==QStringLiteral("https"))?mediaUrl.path():path);
      const QFileInfo info(displayPath.isEmpty()?path:displayPath);
      QString title=info.completeBaseName();
      if(title.isEmpty())title=info.fileName();
      if(title.isEmpty())title=path;
      QString subtitle=info.dir().dirName();
      if(subtitle.isEmpty())subtitle=mediaUrl.host();
      if(!subtitle.isEmpty())title+=QStringLiteral("\n")+subtitle;
      auto *item=new QListWidgetItem(title,rightRecent);
      item->setToolTip(title);
      item->setData(Qt::UserRole,path);
      item->setSizeHint(QSize(0,58));
      const QIcon artwork=localMediaArtworkIcon(path,QSize(44,44));
      item->setIcon(artwork.isNull()?style()->standardIcon(QStyle::SP_FileIcon):artwork);
    }
    if(rightRecent->count()==0){
      auto *empty=new QListWidgetItem(tr("No recent playback"),rightRecent);
      empty->setFlags(Qt::NoItemFlags);
    }
  };
  refreshWideRecent();
  m_pageRefreshers.append(refreshWideRecent);
  connect(rightRecent,&QListWidget::itemDoubleClicked,this,[this](QListWidgetItem *item){
    if(item&&item->flags()!=Qt::NoItemFlags)openFile(item->data(Qt::UserRole).toString());
  });
  connect(wideRecentClear,&QPushButton::clicked,this,[this]{
    m_library.clearHistory();
    for(const auto &refresh:m_pageRefreshers)if(refresh)refresh();
  });

  appShellLayout->addWidget(globalTopbar);
  appShellLayout->addWidget(contentRow,1);
  setCentralWidget(appShell);
 auto *transport=new QToolBar(tr("Playback"),appShell);
  transport->setObjectName(QStringLiteral("transportBar"));
  transport->setMovable(false);
  transport->setFloatable(false);
  transport->setContentsMargins(0,0,0,0);
  transport->setMinimumHeight(76);
  transport->setMaximumHeight(86);
  transport->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
  appShellLayout->addWidget(transport);

  auto *miniSurface=new QWidget(transport);
  miniSurface->setObjectName(QStringLiteral("miniPlayerSurface"));
  auto *miniSurfaceLayout=new QHBoxLayout(miniSurface);
  miniSurfaceLayout->setContentsMargins(12,8,12,8);
  miniSurfaceLayout->setSpacing(14);
  auto *trackInfo=new QWidget(miniSurface);
  auto *trackInfoLayout=new QHBoxLayout(trackInfo);
  trackInfoLayout->setContentsMargins(0,0,0,0);
  trackInfoLayout->setSpacing(10);
  m_bottomArtwork=new QLabel(trackInfo);
  m_bottomArtwork->setObjectName(QStringLiteral("miniArtwork"));
  m_bottomArtwork->setFixedSize(48,48);
  m_bottomArtwork->setAlignment(Qt::AlignCenter);
  m_bottomArtwork->setText(QStringLiteral("♫"));
  trackInfoLayout->addWidget(m_bottomArtwork);
  auto *trackText=new QVBoxLayout;
  trackText->setContentsMargins(0,0,0,0);
  trackText->setSpacing(2);
  m_bottomTitle=new QLabel(tr("No media selected"),trackInfo);
  m_bottomTitle->setObjectName(QStringLiteral("miniTrackTitle"));
  m_bottomTitle->setMinimumWidth(110);
  m_bottomTitle->setMaximumWidth(250);
  m_bottomTitle->setToolTip(tr("Currently selected media"));
  trackText->addWidget(m_bottomTitle);
  auto *trackSubtitle=new QLabel(tr("Infinity Player"),trackInfo);
  trackSubtitle->setObjectName(QStringLiteral("miniTrackSubtitle"));
  trackText->addWidget(trackSubtitle);
  trackInfoLayout->addLayout(trackText,1);
  miniSurfaceLayout->addWidget(trackInfo,2);

  auto *controlsPanel=new QWidget(miniSurface);
  auto *controlsLayout=new QVBoxLayout(controlsPanel);
  controlsLayout->setContentsMargins(0,0,0,0);
  controlsLayout->setSpacing(3);
  auto *transportButtonsWidget=new QWidget(controlsPanel);
  auto *transportButtonsLayout=new QHBoxLayout(transportButtonsWidget);
  transportButtonsLayout->setContentsMargins(0,0,0,0);
  transportButtonsLayout->setSpacing(5);
  auto makeTransportButton=[this,transportButtonsWidget,transportButtonsLayout](QStyle::StandardPixmap pixmap,const QString &tooltip,const QString &objectName){
    auto *button=new QToolButton(transportButtonsWidget);
    button->setObjectName(objectName);
    button->setIcon(style()->standardIcon(pixmap));
    button->setIconSize(QSize(19,19));
    button->setToolTip(tooltip);
    button->setAccessibleName(tooltip);
    button->setAutoRaise(true);
    button->setFocusPolicy(Qt::StrongFocus);
    transportButtonsLayout->addWidget(button);
    return button;
  };
  auto *barPrevious=makeTransportButton(QStyle::SP_MediaSkipBackward,tr("Previous"),QStringLiteral("miniTransportButton"));
  auto *barBack10=makeTransportButton(QStyle::SP_MediaSeekBackward,tr("Back 10 seconds"),QStringLiteral("miniTransportButton"));
  m_bottomPlayButton=makeTransportButton(QStyle::SP_MediaPlay,tr("Play / Pause"),QStringLiteral("miniPlayButton"));
  auto *barForward10=makeTransportButton(QStyle::SP_MediaSeekForward,tr("Forward 10 seconds"),QStringLiteral("miniTransportButton"));
  auto *barNext=makeTransportButton(QStyle::SP_MediaSkipForward,tr("Next"),QStringLiteral("miniTransportButton"));
  auto *moreButton=makeTransportButton(QStyle::SP_TitleBarMenuButton,tr("More playback controls"),QStringLiteral("miniMoreButton"));
  controlsLayout->addWidget(transportButtonsWidget,0,Qt::AlignHCenter);
  auto *seekRow=new QHBoxLayout;
  seekRow->setContentsMargins(0,0,0,0);
  seekRow->setSpacing(8);
  m_bottomSeek=new WaveSeekSlider(Qt::Horizontal,controlsPanel);
  m_bottomSeek->setObjectName(QStringLiteral("miniSeekSlider"));
  m_bottomSeek->setMotionMode(QSettings().value(QStringLiteral("appearance/motion"),QStringLiteral("full")).toString());
  m_bottomSeek->setRange(0,1000);
  seekRow->addWidget(m_bottomSeek,1);
  m_bottomTime=new QLabel(QStringLiteral("00:00 / 00:00"),controlsPanel);
  m_bottomTime->setObjectName(QStringLiteral("miniTimeLabel"));
  m_bottomTime->setMinimumWidth(82);
  seekRow->addWidget(m_bottomTime);
  controlsLayout->addLayout(seekRow);
  miniSurfaceLayout->addWidget(controlsPanel,5);

  auto *volumePanel=new QWidget(miniSurface);
  auto *volumeLayout=new QHBoxLayout(volumePanel);
  volumeLayout->setContentsMargins(0,0,0,0);
  volumeLayout->setSpacing(7);
  auto *muteButton=new QToolButton(volumePanel);
  muteButton->setObjectName(QStringLiteral("miniTransportButton"));
  muteButton->setIcon(style()->standardIcon(QStyle::SP_MediaVolume));
  muteButton->setToolTip(tr("Mute / Unmute"));
  muteButton->setAccessibleName(tr("Mute / Unmute"));
  muteButton->setAutoRaise(true);
  volumeLayout->addWidget(muteButton);
  auto *barVolume=new QSlider(Qt::Horizontal,volumePanel);
  barVolume->setObjectName(QStringLiteral("miniVolumeSlider"));
  barVolume->setRange(0,100);
  barVolume->setValue(m_currentVolume);
  barVolume->setMinimumWidth(72);
  barVolume->setMaximumWidth(112);
  volumeLayout->addWidget(barVolume,1);
  miniSurfaceLayout->addWidget(volumePanel,2);
  m_volumeSliders.append(barVolume);
  setMasterVolume(barVolume->value());

  auto *moreMenu=new QMenu(moreButton);
  moreButton->setMenu(moreMenu);
  moreButton->setPopupMode(QToolButton::InstantPopup);
  auto *favouriteAction=moreMenu->addAction(tr("Favourite"));
  favouriteAction->setCheckable(true);
  favouriteAction->setEnabled(false);
  connect(moreMenu,&QMenu::aboutToShow,this,[this,favouriteAction]{
    const bool hasMedia=!m_currentMediaLocation.isEmpty();
    favouriteAction->setEnabled(hasMedia);
    const QSignalBlocker blocker(favouriteAction);
    favouriteAction->setChecked(hasMedia&&m_library.isFavourite(m_currentMediaLocation));
  });
  connect(favouriteAction,&QAction::triggered,this,[this,favouriteAction]{
    if(m_currentMediaLocation.isEmpty())return;
    const bool added=m_library.toggleFavourite(m_currentMediaLocation);
    {const QSignalBlocker blocker(favouriteAction);favouriteAction->setChecked(added);}
    if(m_favouriteButton)m_favouriteButton->setText(added?tr("★ Favourited"):tr("☆ Favourite"));
    for(const auto &refresh:m_pageRefreshers)if(refresh)refresh();
  });
  auto *shuffleAction=moreMenu->addAction(tr("Shuffle"));
  shuffleAction->setCheckable(true);
  shuffleAction->setChecked(m_shufflePlaylist);
  connect(shuffleAction,&QAction::toggled,this,[this](bool enabled){m_shufflePlaylist=enabled;QSettings().setValue(QStringLiteral("playlist/shuffle"),enabled);});
  auto *repeatAction=moreMenu->addAction(tr("Repeat playlist"));
  repeatAction->setCheckable(true);
  repeatAction->setChecked(m_repeatPlaylist);
  connect(repeatAction,&QAction::toggled,this,[this](bool enabled){m_repeatPlaylist=enabled;QSettings().setValue(QStringLiteral("playlist/repeat"),enabled);});
  moreMenu->addSeparator();
  auto *equalizerAction=moreMenu->addAction(tr("Equalizer"));
  connect(equalizerAction,&QAction::triggered,this,[this]{openEqualizer();});
  auto *queueAction=moreMenu->addAction(tr("Show queue"));
  connect(queueAction,&QAction::triggered,this,[this]{if(m_playlistDock){m_playlistDock->show();m_playlistDock->raise();}});
  auto *stopAction=moreMenu->addAction(tr("Stop playback"));
  connect(stopAction,&QAction::triggered,this,[this]{m_reconnectSuppressed=true;if(m_reconnectTimer)m_reconnectTimer->stop();m_reconnectAttempts=3;m_media->stop();if(m_eqTestSignalActive)cleanupEqualizerTestSignal(500);});

  auto *transportAction=new QWidgetAction(transport);
  transportAction->setDefaultWidget(miniSurface);
  transport->addAction(transportAction);
  auto seekBy=[this](qint64 delta){if(!m_media)return;const qint64 duration=m_media->duration();const qint64 target=qMax<qint64>(0,m_media->currentTime()+delta);m_media->seek(duration>0?qMin(duration,target):target);};
  connect(barPrevious,&QToolButton::clicked,this,&MainWindow::playPreviousPlaylistItem);
  connect(barBack10,&QToolButton::clicked,this,[seekBy]{seekBy(-10000);});
  connect(m_bottomPlayButton,&QToolButton::clicked,this,[this]{if(m_media->isPlaying())m_media->pause();else m_media->play();});
  connect(barForward10,&QToolButton::clicked,this,[seekBy]{seekBy(10000);});
  connect(barNext,&QToolButton::clicked,this,&MainWindow::playNextPlaylistItem);
  connect(muteButton,&QToolButton::clicked,this,[this]{setMasterVolume(m_currentVolume>0?0:m_lastNonZeroVolume);});
  connect(barVolume,&QSlider::valueChanged,this,&MainWindow::setMasterVolume);
  connect(m_bottomSeek,&QSlider::sliderPressed,this,[this]{m_bottomSeeking=true;});
  connect(m_bottomSeek,&QSlider::sliderReleased,this,[this]{if(m_media->duration()>0)m_media->seek(m_media->duration()*m_bottomSeek->value()/1000);m_bottomSeeking=false;});
  m_fullscreenControls.append(transport);
  transport->setMouseTracking(true);
  transport->installEventFilter(this);
  for(QWidget *child:transport->findChildren<QWidget*>()){child->setMouseTracking(true);child->installEventFilter(this);}
auto *navigationDock=new QDockWidget(tr("Infinity Player"),this);
  m_navigationDock=navigationDock;
  navigationDock->setObjectName(QStringLiteral("navigationDock"));
  navigationDock->setAllowedAreas(Qt::LeftDockWidgetArea);
  navigationDock->setFeatures(QDockWidget::NoDockWidgetFeatures);
  navigationDock->setMinimumWidth(245);
  navigationDock->setMaximumWidth(280);
  auto *hiddenDockTitle=new QWidget(navigationDock);
  hiddenDockTitle->setFixedHeight(0);
  navigationDock->setTitleBarWidget(hiddenDockTitle);

  auto *navigationPanel=new QWidget(navigationDock);
  navigationPanel->setObjectName(QStringLiteral("navigationPanel"));
  auto *navigationPanelLayout=new QVBoxLayout(navigationPanel);
  navigationPanelLayout->setContentsMargins(4,4,4,4);
  navigationPanelLayout->setSpacing(10);
  auto *navigationCard=new QFrame(navigationPanel);
  navigationCard->setObjectName(QStringLiteral("sidebarNavigationCard"));
  auto *navigationCardLayout=new QVBoxLayout(navigationCard);
  navigationCardLayout->setContentsMargins(14,14,14,12);
  navigationCardLayout->setSpacing(8);
  auto *brandRow=new QHBoxLayout;
  brandRow->setContentsMargins(2,2,2,8);
  brandRow->setSpacing(9);
  auto *sidebarLogo=new QLabel(navigationCard);
  sidebarLogo->setPixmap(QIcon(QStringLiteral(":/icons/infinity-player-logo.svg")).pixmap(30,30));
  brandRow->addWidget(sidebarLogo);
  auto *sidebarBrandText=new QVBoxLayout;
  sidebarBrandText->setContentsMargins(0,0,0,0);
  sidebarBrandText->setSpacing(0);
  auto *sidebarBrand=new QLabel(tr("Infinity Player"),navigationCard);
  sidebarBrand->setObjectName(QStringLiteral("sidebarBrand"));
  sidebarBrandText->addWidget(sidebarBrand);
  auto *sidebarVersion=new QLabel(tr("v1.0"),navigationCard);
  sidebarVersion->setObjectName(QStringLiteral("sidebarVersion"));
  sidebarBrandText->addWidget(sidebarVersion);
  brandRow->addLayout(sidebarBrandText,1);
  navigationCardLayout->addLayout(brandRow);

  auto *navigation=new QListWidget(navigationCard);
  m_navigation=navigation;
  navigation->setObjectName(QStringLiteral("sidebarNavigation"));
  navigation->setFrameShape(QFrame::NoFrame);
  navigation->setSelectionMode(QAbstractItemView::SingleSelection);
  navigation->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  navigation->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
  navigation->addItem(tr("Home"));
  navigation->addItem(tr("Search"));
  navigation->addItem(tr("Audio"));
  navigation->addItem(tr("Video"));
  navigation->addItem(tr("Playlists"));
  navigation->addItem(tr("Now Playing"));
  navigation->addItem(tr("Library"));
  navigation->addItem(tr("History"));
  navigation->addItem(tr("Favourites"));
  navigation->addItem(tr("Equalizer"));
  navigation->addItem(tr("Settings"));
  navigation->addItem(tr("Music Settings"));
  navigation->addItem(tr("IPTV"));
  navigation->addItem(tr("Online Video"));
  const QStyle::StandardPixmap navIcons[]={QStyle::SP_DirHomeIcon,QStyle::SP_FileDialogContentsView,QStyle::SP_MediaVolume,QStyle::SP_FileIcon,QStyle::SP_DirIcon,QStyle::SP_MediaPlay,QStyle::SP_DirOpenIcon,QStyle::SP_DialogApplyButton,QStyle::SP_DialogYesButton,QStyle::SP_MediaVolume,QStyle::SP_FileDialogDetailedView,QStyle::SP_MediaVolume,QStyle::SP_DirOpenIcon,QStyle::SP_MediaPlay};
  for(int index=0;index<navigation->count();++index){
    navigation->item(index)->setIcon(style()->standardIcon(navIcons[index]));
    navigation->item(index)->setSizeHint(QSize(0,39));
  }
  navigationCardLayout->addWidget(navigation,1);
  navigationPanelLayout->addWidget(navigationCard,3);

  auto *libraryCard=new QFrame(navigationPanel);
  libraryCard->setObjectName(QStringLiteral("sidebarLibraryCard"));
  auto *libraryCardLayout=new QVBoxLayout(libraryCard);
  libraryCardLayout->setContentsMargins(14,12,14,12);
  libraryCardLayout->setSpacing(8);
  auto *libraryHeading=new QLabel(tr("Your Library"),libraryCard);
  libraryHeading->setObjectName(QStringLiteral("sidebarLibraryHeading"));
  libraryCardLayout->addWidget(libraryHeading);
  auto *libraryFilters=new QHBoxLayout;
  libraryFilters->setContentsMargins(0,0,0,0);
  libraryFilters->setSpacing(7);
  auto *audioFilter=new QPushButton(tr("Audio"),libraryCard);
  auto *videoFilter=new QPushButton(tr("Video"),libraryCard);
  for(QPushButton *filter:{audioFilter,videoFilter}){
    filter->setObjectName(QStringLiteral("sidebarLibraryFilter"));
    filter->setCheckable(true);
    filter->setMinimumHeight(29);
  }
  auto *libraryFilterGroup=new QButtonGroup(libraryCard);
  libraryFilterGroup->setExclusive(true);
  libraryFilterGroup->addButton(audioFilter);
  libraryFilterGroup->addButton(videoFilter);
  audioFilter->setChecked(true);
  libraryFilters->addWidget(audioFilter);
  libraryFilters->addWidget(videoFilter);
  libraryCardLayout->addLayout(libraryFilters);
  auto *sidebarLibraryItems=new QListWidget(libraryCard);
  sidebarLibraryItems->setObjectName(QStringLiteral("sidebarLibraryItems"));
  sidebarLibraryItems->setFrameShape(QFrame::NoFrame);
  sidebarLibraryItems->setIconSize(QSize(34,34));
  sidebarLibraryItems->setSelectionMode(QAbstractItemView::SingleSelection);
  sidebarLibraryItems->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  sidebarLibraryItems->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
  libraryCardLayout->addWidget(sidebarLibraryItems,1);
  auto *sidebarNewPlaylist=new QPushButton(tr("＋ New playlist"),libraryCard);
  sidebarNewPlaylist->setObjectName(QStringLiteral("sidebarNewPlaylist"));
  sidebarNewPlaylist->setMinimumHeight(38);
  libraryCardLayout->addWidget(sidebarNewPlaylist);
  navigationPanelLayout->addWidget(libraryCard,2);
  navigationDock->setWidget(navigationPanel);
  addDockWidget(Qt::LeftDockWidgetArea,navigationDock);

  auto refreshSidebarLibrary=[this,sidebarLibraryItems,audioFilter,videoFilter]{
    sidebarLibraryItems->clear();
    const QString type=videoFilter->isChecked()?QStringLiteral("video"):QStringLiteral("audio");
    int added=0;
    const QStringList files=m_library.libraryItems();
    for(auto it=files.crbegin();it!=files.crend()&&added<120;++it){
      const QString &path=*it;
      if(!MediaLibraryQuery::matchesMediaType(path,type))continue;
      const QString title=QFileInfo(path).completeBaseName().isEmpty()?QFileInfo(path).fileName():QFileInfo(path).completeBaseName();
      QIcon artwork=localMediaArtworkIcon(path,QSize(34,34));
      if(artwork.isNull())artwork=style()->standardIcon(videoFilter->isChecked()?QStyle::SP_FileIcon:QStyle::SP_MediaVolume);
      auto *item=new QListWidgetItem(artwork,title,sidebarLibraryItems);
      item->setToolTip(path);
      item->setData(Qt::UserRole,path);
      ++added;
    }
  };
  connect(audioFilter,&QPushButton::toggled,this,[refreshSidebarLibrary](bool checked){if(checked)refreshSidebarLibrary();});
  connect(videoFilter,&QPushButton::toggled,this,[refreshSidebarLibrary](bool checked){if(checked)refreshSidebarLibrary();});
  connect(sidebarLibraryItems,&QListWidget::itemDoubleClicked,this,[this](QListWidgetItem *item){if(item)openFile(item->data(Qt::UserRole).toString());});
  connect(sidebarNewPlaylist,&QPushButton::clicked,this,&MainWindow::createNamedPlaylist);
  refreshSidebarLibrary();
  m_pageRefreshers.append(refreshSidebarLibrary);

  const int pageMap[]={1,2,3,4,5,0,6,7,8,9,10,10,11,12};for(int i=0;i<navigation->count();++i)navigation->item(i)->setData(Qt::UserRole,pageMap[i]);connect(navigation,&QListWidget::currentRowChanged,this,[this,navigation,settingsTabs](int row){if(row<0||!navigation->item(row))return;const int page=navigation->item(row)->data(Qt::UserRole).toInt();m_pages->setCurrentIndex(page);if(page==10)settingsTabs->setCurrentIndex(row==11?1:0);const QString motion=QSettings().value(QStringLiteral("appearance/motion"),QStringLiteral("full")).toString();
    if(page==0||motion==QStringLiteral("off")){if(m_pageAnimations.contains(page))m_pageAnimations.value(page)->stop();if(m_pageOpacityEffects.contains(page))m_pageOpacityEffects.value(page)->setOpacity(1.0);}
    else{
     if(!m_pageOpacityEffects.contains(page)){
      auto *effect=new QGraphicsOpacityEffect(m_pages->widget(page));effect->setOpacity(1.0);m_pages->widget(page)->setGraphicsEffect(effect);m_pageOpacityEffects.insert(page,effect);
      auto *animation=new QPropertyAnimation(effect,"opacity",this);animation->setEasingCurve(QEasingCurve::OutCubic);m_pageAnimations.insert(page,animation);
     }
     auto *effect=m_pageOpacityEffects.value(page);auto *animation=m_pageAnimations.value(page);animation->stop();effect->setOpacity(0.72);animation->setDuration(motion==QStringLiteral("subtle")?110:220);animation->setStartValue(0.72);animation->setEndValue(1.0);animation->start();
    }const int refreshIndex=page-1;if(refreshIndex>=0&&refreshIndex<m_pageRefreshers.size()&&m_pageRefreshers.at(refreshIndex))m_pageRefreshers.at(refreshIndex)();});navigation->setCurrentRow(0);

 m_playlistDock=new QDockWidget(tr("Now Playing / Playlist"),this);m_playlistDock->setObjectName(QStringLiteral("playlistDock"));m_playlistDock->setAllowedAreas(Qt::LeftDockWidgetArea|Qt::RightDockWidgetArea);m_playlistDock->setMinimumWidth(270);m_playlistDock->setMaximumWidth(380);
 auto *playlistPanel=new QWidget(m_playlistDock);auto *playlistLayout=new QVBoxLayout(playlistPanel);playlistLayout->setContentsMargins(8,8,8,8);
 auto *playlistActions=new QHBoxLayout;auto *addTracks=new QPushButton(tr("Add files"),playlistPanel);auto *removeTrack=new QPushButton(tr("Remove"),playlistPanel);auto *clearTracks=new QPushButton(tr("Clear"),playlistPanel);auto *exportTracks=new QPushButton(tr("Export M3U"),playlistPanel);
 connect(addTracks,&QPushButton::clicked,this,&MainWindow::addPlaylistFiles);connect(removeTrack,&QPushButton::clicked,this,&MainWindow::removePlaylistItem);connect(clearTracks,&QPushButton::clicked,this,&MainWindow::clearPlaylist);connect(exportTracks,&QPushButton::clicked,this,&MainWindow::exportPlaylist);
 playlistActions->addWidget(addTracks);playlistActions->addWidget(removeTrack);playlistActions->addWidget(clearTracks);playlistActions->addWidget(exportTracks);playlistLayout->addLayout(playlistActions);auto *savedQueueActions=new QHBoxLayout;auto *saveQueue=new QPushButton(tr("Save queue as…"),playlistPanel);auto *manageSavedQueues=new QPushButton(tr("Saved playlists"),playlistPanel);savedQueueActions->addWidget(saveQueue,1);savedQueueActions->addWidget(manageSavedQueues,1);playlistLayout->addLayout(savedQueueActions);connect(saveQueue,&QPushButton::clicked,this,&MainWindow::saveQueueAsNamedPlaylist);connect(manageSavedQueues,&QPushButton::clicked,this,&MainWindow::showSavedPlaylistManager);
 m_playlist->setParent(playlistPanel);
 connect(m_playlist->model(),&QAbstractItemModel::rowsMoved,this,[this]{m_playlistPaths.clear();m_playlistTitles.clear();m_playlistGroups.clear();m_playlistLogos.clear();m_playlistTvgIds.clear();for(int row=0;row<m_playlist->count();++row){const auto *item=m_playlist->item(row);m_playlistPaths.append(item->data(Qt::UserRole).toString());m_playlistLogos.append(item->data(Qt::UserRole+1).toString());m_playlistTitles.append(item->data(Qt::UserRole+2).toString());m_playlistGroups.append(item->data(Qt::UserRole+3).toString());m_playlistTvgIds.append(item->data(Qt::UserRole+4).toString());}m_currentPlaylistRow=m_playlistPaths.indexOf(m_currentMediaLocation);savePlaylist();});auto *playlistNav=new QHBoxLayout;auto *previousItem=new QPushButton(tr("Previous"),playlistPanel);auto *nextItem=new QPushButton(tr("Next"),playlistPanel);auto *repeat=new QCheckBox(tr("Repeat playlist"),playlistPanel);repeat->setChecked(QSettings().value("playlist/repeat",false).toBool());m_repeatPlaylist=repeat->isChecked();connect(repeat,&QCheckBox::toggled,this,[this](bool enabled){m_repeatPlaylist=enabled;QSettings().setValue("playlist/repeat",enabled);});auto *shuffle=new QCheckBox(tr("Shuffle"),playlistPanel);shuffle->setChecked(QSettings().value("playlist/shuffle",false).toBool());m_shufflePlaylist=shuffle->isChecked();connect(shuffle,&QCheckBox::toggled,this,[this](bool enabled){m_shufflePlaylist=enabled;QSettings().setValue("playlist/shuffle",enabled);});
 connect(previousItem,&QPushButton::clicked,this,&MainWindow::playPreviousPlaylistItem);connect(nextItem,&QPushButton::clicked,this,&MainWindow::playNextPlaylistItem);playlistNav->addWidget(previousItem);playlistNav->addWidget(nextItem);playlistNav->addWidget(repeat);playlistNav->addWidget(shuffle);playlistLayout->addLayout(playlistNav);
 connect(m_playlist,&QListWidget::itemDoubleClicked,this,[this](QListWidgetItem *item){if(item)playPlaylistRow(m_playlist->row(item));});m_playlist->setContextMenuPolicy(Qt::CustomContextMenu);connect(m_playlist,&QListWidget::customContextMenuRequested,this,[this](const QPoint &position){auto *item=m_playlist->itemAt(position);if(!item)return;QMenu menu(m_playlist);QAction *edit=menu.addAction(tr("Edit channel metadata"));QAction *remove=menu.addAction(tr("Remove from playlist"));QAction *chosen=menu.exec(m_playlist->viewport()->mapToGlobal(position));const int row=m_playlist->row(item);if(chosen==remove){m_playlist->setCurrentItem(item);removePlaylistItem();return;}if(chosen!=edit||row<0||row>=m_playlistPaths.size())return;QDialog editor(this);editor.setWindowTitle(tr("Edit playlist entry"));editor.resize(480,260);auto *form=new QFormLayout(&editor);auto *title=new QLineEdit(item->data(Qt::UserRole+2).toString(),&editor);auto *group=new QLineEdit(item->data(Qt::UserRole+3).toString(),&editor);auto *tvgId=new QLineEdit(item->data(Qt::UserRole+4).toString(),&editor);auto *logo=new QLineEdit(item->data(Qt::UserRole+1).toString(),&editor);form->addRow(tr("Channel / media name"),title);form->addRow(tr("Group"),group);form->addRow(tr("TVG ID (XMLTV match)"),tvgId);form->addRow(tr("Logo URL or local path"),logo);auto *buttons=new QDialogButtonBox(QDialogButtonBox::Save|QDialogButtonBox::Cancel,&editor);form->addRow(buttons);connect(buttons,&QDialogButtonBox::accepted,&editor,&QDialog::accept);connect(buttons,&QDialogButtonBox::rejected,&editor,&QDialog::reject);if(editor.exec()!=QDialog::Accepted)return;const QString logoValue=logo->text().trimmed();if(!logoValue.isEmpty()){const QUrl logoUrl(logoValue);if(!logoUrl.isValid()||(!logoUrl.isLocalFile()&&logoUrl.scheme()!=QStringLiteral("http")&&logoUrl.scheme()!=QStringLiteral("https")&&QFileInfo(logoValue).isRelative())){QMessageBox::warning(this,tr("Playlist metadata"),tr("Logo must be an HTTP(S) URL or a local file path."));return;}}m_playlistTitles[row]=title->text().trimmed();m_playlistGroups[row]=group->text().trimmed();m_playlistTvgIds[row]=tvgId->text().trimmed();m_playlistLogos[row]=logoValue;item->setData(Qt::UserRole+2,m_playlistTitles.at(row));item->setData(Qt::UserRole+3,m_playlistGroups.at(row));item->setData(Qt::UserRole+4,m_playlistTvgIds.at(row));item->setData(Qt::UserRole+1,m_playlistLogos.at(row));const QStringList paths=m_playlistPaths,titles=m_playlistTitles,groups=m_playlistGroups,logos=m_playlistLogos,tvgIds=m_playlistTvgIds;const QString playing=m_currentMediaLocation;m_playlist->clear();m_playlistPaths.clear();m_playlistTitles.clear();m_playlistGroups.clear();m_playlistLogos.clear();m_playlistTvgIds.clear();for(int index=0;index<paths.size();++index)addPlaylistEntry(paths.at(index),titles.value(index),groups.value(index),logos.value(index),tvgIds.value(index));m_currentPlaylistRow=m_playlistPaths.indexOf(playing);savePlaylist();});playlistLayout->addWidget(m_playlist);
 m_playlistDock->setWidget(playlistPanel);addDockWidget(Qt::RightDockWidgetArea,m_playlistDock);resizeDocks({navigationDock,m_playlistDock},{250,320},Qt::Horizontal);const QByteArray dockState=windowSettings.value("window/dockState").toByteArray();if(!dockState.isEmpty())restoreState(dockState);else m_playlistDock->hide();loadPlaylist();applyNativeTheme();
 connect(m_media,&MediaController::tracksChanged,this,&MainWindow::refreshTrackMenus);
 connect(m_media,&MediaController::playbackStarted,this,[this]{if(m_media)m_media->setVideoBrightness(m_videoBrightness);if(m_currentPlaybackCounted||m_currentMediaLocation.trimmed().isEmpty()||!m_media||!m_media->isPlaying())return;m_currentPlaybackCounted=true;m_library.recordPlayback(m_currentMediaLocation);for(const auto &refresh:m_pageRefreshers)if(refresh)refresh();});
 connect(m_media,&MediaController::playbackError,this,[this](const QString &msg){const QUrl url(m_currentMediaLocation);if((url.scheme()==QStringLiteral("http")||url.scheme()==QStringLiteral("https"))&&url.path().toLower().endsWith(QStringLiteral(".m3u8"))){scheduleNetworkReconnect(msg);return;}m_status->setText(msg);QMessageBox::warning(this,tr("Playback error"),msg);});
 connect(m_media,&MediaController::playbackEnded,this,[this]{if(m_shufflePlaylist&&m_playlistPaths.size()>1)playNextPlaylistItem();else if(m_currentPlaylistRow>=0&&m_currentPlaylistRow+1<m_playlistPaths.size())playPlaylistRow(m_currentPlaylistRow+1);else if(m_repeatPlaylist&&!m_playlistPaths.isEmpty())playPlaylistRow(0);else m_status->setText(tr("Playback finished"));});
 m_refreshTimer=new QTimer(this);connect(m_refreshTimer,&QTimer::timeout,this,&MainWindow::refreshPlaybackUi);m_refreshTimer->start(400);
 QSettings saved;for(int i=0;i<m_media->equalizerBandCount();++i)m_media->setEqualizerBand(i,static_cast<float>(saved.value(QString("audio/eq/%1").arg(i),0).toInt()));m_media->setEqualizerPreamp(static_cast<float>(saved.value(QStringLiteral("audio/eqPreamp"),0).toInt()));m_media->setSubBassBoost(saved.value(QStringLiteral("audio/subBassBoostDb"),0.0).toFloat());m_media->setEqualizerEnabled(saved.value("audio/equalizerEnabled",false).toBool());
 if(!m_media->isReady()){
  QString initializationStatus=m_media->initializationError();
  if(initializationStatus.isEmpty())initializationStatus=tr("libVLC runtime not initialized. Check the packaged DLL and VLC plugin folders.");
  if(!m_media->diagnosticsLogPath().isEmpty())initializationStatus+=tr(" · Diagnostics: %1").arg(m_media->diagnosticsLogPath());
  m_status->setText(initializationStatus);
 }
  m_media->setVideoBrightness(m_videoBrightness);qApp->installEventFilter(this);
}
MainWindow::~MainWindow() {
}
void MainWindow::setMasterVolume(int volume){
 m_currentVolume=qBound(0,volume,100);if(m_currentVolume>0)m_lastNonZeroVolume=m_currentVolume;
 QSettings().setValue(QStringLiteral("audio/volume"),m_currentVolume);if(m_media)m_media->setVolume(m_currentVolume);
 for(QSlider *slider:m_volumeSliders){if(!slider)continue;QSignalBlocker blocker(slider);slider->setValue(m_currentVolume);}
}
void MainWindow::setVideoBrightness(int percent){
 m_videoBrightness=qBound(20,percent,180);QSettings().setValue(QStringLiteral("video/brightness"),m_videoBrightness);if(m_media)m_media->setVideoBrightness(m_videoBrightness);
 showGestureHud(tr("Brightness · %1%").arg(m_videoBrightness));
}
void MainWindow::showGestureHud(const QString &message){
 if(!m_gestureHud||!m_videoSurface)return;
 m_gestureHud->setText(message);m_gestureHud->adjustSize();
 const int x=qMax(8,(m_videoViewport->width()-m_gestureHud->width())/2);
 const int y=qMax(8,m_videoViewport->height()-m_gestureHud->height()-24);
 m_gestureHud->move(x,y);m_gestureHud->show();m_gestureHud->raise();if(m_gestureHudTimer)m_gestureHudTimer->start(1100);
}
void MainWindow::playUiClickSound(){
#ifdef Q_OS_WIN
 static const QByteArray wave=[](){
  QByteArray data;data.reserve(44+22050*2/10);auto put16=[&](quint16 value){data.append(static_cast<char>(value&0xff));data.append(static_cast<char>((value>>8)&0xff));};auto put32=[&](quint32 value){for(int shift=0;shift<32;shift+=8)data.append(static_cast<char>((value>>shift)&0xff));};
  constexpr quint32 rate=22050;constexpr quint32 samples=1654;const quint32 bytes=samples*2;
  data.append("RIFF",4);put32(36+bytes);data.append("WAVEfmt ",8);put32(16);put16(1);put16(1);put32(rate);put32(rate*2);put16(2);put16(16);data.append("data",4);put32(bytes);
  constexpr double duration=0.075;for(quint32 i=0;i<samples;++i){const double t=static_cast<double>(i)/rate;const double envelope=(1.0-static_cast<double>(i)/samples)*0.22;constexpr double pi=3.14159265358979323846;const double phase=2.0*pi*(720.0*t+((470.0-720.0)/(2.0*duration))*t*t);const qint16 sample=static_cast<qint16>(qSin(phase)*envelope*32767.0);put16(static_cast<quint16>(sample));}
  return data;
 }();
 PlaySoundA(reinterpret_cast<LPCSTR>(wave.constData()),nullptr,SND_MEMORY|SND_ASYNC|SND_NODEFAULT);
#else
 QApplication::beep();
#endif
}
void MainWindow::applyNativeTheme(){
 const bool light=QSettings().value("appearance/theme","dark").toString()==QStringLiteral("light");
 const QString defaultBackground=light?QStringLiteral("#eef0f8"):QStringLiteral("#0b0d16");
 const QColor customBackground(QSettings().value(QStringLiteral("appearance/customBackground")).toString());
 const QString bg=customBackground.isValid()?customBackground.name(QColor::HexRgb):defaultBackground;
  const QColor customBackgroundSurface(QSettings().value(QStringLiteral("appearance/customBackgroundSurface")).toString());
 const QString fg=light?QStringLiteral("#171923"):QStringLiteral("#f4f5fb");
 const QString glass=QSettings().value("appearance/glass","full").toString();
 const QString panel=glass==QStringLiteral("solid")?(light?QStringLiteral("#ffffff"):QStringLiteral("#161a26")):glass==QStringLiteral("reduced")?(light?QStringLiteral("rgba(255,255,255,0.94)"):QStringLiteral("rgba(22,26,38,0.96)")):(light?QStringLiteral("rgba(255,255,255,0.80)"):QStringLiteral("rgba(22,26,38,0.82)"));
 const QString defaultSurface=glass==QStringLiteral("solid")?(light?QStringLiteral("#ffffff"):QStringLiteral("#202538")):glass==QStringLiteral("reduced")?(light?QStringLiteral("rgba(255,255,255,0.86)"):QStringLiteral("rgba(255,255,255,0.08)")):(light?QStringLiteral("rgba(255,255,255,0.64)"):QStringLiteral("rgba(255,255,255,0.05)"));
  const QString surface=customBackgroundSurface.isValid()?customBackgroundSurface.name(QColor::HexRgb):defaultSurface;
 const QString backgroundStyle=customBackgroundSurface.isValid()?QStringLiteral("qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 %1,stop:1 %2)").arg(bg,surface):bg;
 const QString border=light?QStringLiteral("#cfd4e2"):QStringLiteral("#3a4059");
 const QString hover=light?QStringLiteral("#e0e5f2"):QStringLiteral("#343b55");
 const QString accentName=QSettings().value("appearance/accent","purple").toString();
 const QColor customAccent(QSettings().value(QStringLiteral("appearance/customAccent")).toString());
 const QString accent=customAccent.isValid()?customAccent.name(QColor::HexRgb):(accentName==QStringLiteral("mint")?QStringLiteral("#65E6C4"):accentName==QStringLiteral("pink")?QStringLiteral("#FF5C93"):(light?QStringLiteral("#8b75e6"):QStringLiteral("#A78BFA")));
  const QColor customCompanion(QSettings().value(QStringLiteral("appearance/customAccentCompanion")).toString());
  const QString defaultCompanion=accentName==QStringLiteral("mint")||accentName==QStringLiteral("pink")?QStringLiteral("#A78BFA"):QStringLiteral("#65E6C4");
 const QString companionAccent=customCompanion.isValid()?customCompanion.name(QColor::HexRgb):defaultCompanion;
 if(m_auroraBackdrop)m_auroraBackdrop->setAccentColours(QColor(accent),QColor(companionAccent));
 const QString wallpaperPath=QSettings().value(QStringLiteral("appearance/backgroundImage")).toString();
 if(!wallpaperPath.isEmpty()&&QFileInfo::exists(wallpaperPath)){
  const QString wallpaperUrl=QUrl::fromLocalFile(wallpaperPath).toString(QUrl::FullyEncoded);
  m_pages->setStyleSheet(QStringLiteral("QStackedWidget#nativePages{border-image:url(%1) 0 0 0 0 stretch stretch;}").arg(wallpaperUrl));
 }else m_pages->setStyleSheet(QString());
 const QString style=QStringLiteral(
  "QMainWindow{background:%1;color:%2;}"
   "QWidget#appShell{background:transparent;}"
   "QWidget#globalTopbar{background:transparent;border:0;}"
   "QLineEdit#globalMasterSearch{background:%5;border:1px solid %4;border-radius:23px;padding:10px 18px;min-height:22px;font-size:14px;}"
   "QToolButton#globalThemeToggle{background:%3;border:1px solid %4;border-radius:22px;color:%2;font-size:21px;font-weight:800;}"
   "QToolButton#globalThemeToggle:hover{background:%6;border-color:%7;}"
   "QDockWidget#navigationDock{background:transparent;border:0;}"
   "QDockWidget#navigationDock::title{height:0;padding:0;margin:0;border:0;}"
   "QFrame#sidebarNavigationCard,QFrame#sidebarLibraryCard{background:%3;border:1px solid %4;border-radius:22px;}"
   "QFrame#wideRecentCard{background:%3;border:1px solid %4;border-radius:22px;}"
   "QLabel#wideRecentTitle{font-size:15px;font-weight:850;}"
   "QPushButton#wideRecentClear{background:transparent;border:0;color:%7;padding:4px 7px;font-size:12px;font-weight:750;}"
   "QListWidget#wideRecentList{background:transparent;border:0;padding:2px;}"
   "QListWidget#wideRecentList::item{padding:7px;border-radius:13px;min-height:48px;}"
   "QListWidget#wideRecentList::item:hover{background:%6;}"
   "QFrame#wideNativeInfoCard{background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 %3,stop:1 %5);border:1px solid %4;border-radius:22px;}"
   "QLabel#wideNativeInfoTitle{font-size:15px;font-weight:850;}"
   "QLabel#wideNativeInfoText{color:palette(mid);font-size:12px;}"
   "QLabel#sidebarBrand{font-size:18px;font-weight:900;letter-spacing:-0.3px;}"
   "QLabel#sidebarVersion{color:palette(mid);font-size:10px;font-weight:700;}"
   "QLabel#sidebarLibraryHeading{font-size:15px;font-weight:800;padding:0 3px;}"
   "QListWidget#sidebarNavigation,QListWidget#sidebarLibraryItems{background:transparent;border:0;padding:2px;outline:0;}"
   "QListWidget#sidebarNavigation::item{padding:10px 11px;border-radius:13px;font-weight:650;min-height:20px;}"
   "QListWidget#sidebarNavigation::item:selected{background:%7;color:#10131a;font-weight:850;}"
   "QListWidget#sidebarNavigation::item:hover{background:%6;}"
   "QPushButton#sidebarLibraryFilter{background:%5;border:1px solid %4;border-radius:999px;padding:5px 10px;font-size:12px;font-weight:750;}"
   "QPushButton#sidebarLibraryFilter:checked{background:%7;color:#10131a;border-color:%7;}"
   "QListWidget#sidebarLibraryItems::item{padding:6px;border-radius:11px;min-height:34px;}"
   "QListWidget#sidebarLibraryItems::item:hover{background:%6;}"
   "QListWidget#sidebarLibraryItems::item:selected{background:%7;color:#10131a;}"
   "QPushButton#sidebarNewPlaylist{background:%7;color:#10131a;border:0;border-radius:999px;padding:8px 14px;font-weight:850;}"
   "QWidget#miniPlayerSurface{background:%3;border:1px solid %4;border-radius:24px;}"
   "QLabel#miniArtwork{background:%5;border:1px solid %4;border-radius:14px;font-size:21px;font-weight:900;}"
   "QLabel#miniTrackTitle{font-size:14px;font-weight:850;}"
   "QLabel#miniTrackSubtitle,QLabel#miniTimeLabel{color:palette(mid);font-size:11px;font-weight:650;}"
   "QToolButton#miniTransportButton{background:transparent;border:0;border-radius:18px;padding:7px;}"
   "QToolButton#miniTransportButton:hover{background:%6;}"
   "QToolButton#miniPlayButton{background:%7;color:#10131a;border:0;border-radius:22px;padding:7px;}"
   "QToolButton#miniMoreButton{background:%5;border:1px solid %4;border-radius:15px;padding:7px;}"
   "QSlider#miniVolumeSlider::groove:horizontal{height:4px;background:%4;border-radius:2px;}"
   "QSlider#miniVolumeSlider::handle:horizontal{background:%7;width:12px;margin:-5px 0;border-radius:6px;}"
  "QWidget{color:%2;font-family:\"Figtree\",\"Segoe UI\";background:transparent;}"
  "QWidget#videoViewport{background:#05060a;border:1px solid %4;border-radius:22px;}QWidget#videoSurface{background:#05060a;border:0;border-radius:0;}"
  "QLabel#brand{color:%7;font-size:21px;font-weight:900;letter-spacing:1px;padding:3px 8px;}"
  "QLabel#status{color:%2;padding:6px 8px;}"
  "QDockWidget{background:%3;border:1px solid %4;border-radius:20px;}"
  "QDockWidget::title{background:%3;padding:12px 14px;font-size:14px;font-weight:800;border-bottom:1px solid %4;}"
  "QToolBar#transportBar{background:%3;border:1px solid %4;border-radius:18px;spacing:7px;padding:6px;}"
  "QPushButton{background:%5;color:%2;border:1px solid %4;border-radius:14px;padding:9px 14px;font-weight:700;}"
  "QPushButton:hover{background:%6;border-color:%7;}"
  "QPushButton:pressed{background:%7;color:#10131a;padding-top:11px;padding-bottom:7px;}"
  "QComboBox,QLineEdit{background:%5;color:%2;border:1px solid %4;border-radius:14px;padding:9px 12px;selection-background-color:%7;}"
  "QComboBox QAbstractItemView{background:%3;color:%2;border:1px solid %4;selection-background-color:%6;}"
  "QListWidget{background:%5;border:1px solid %4;border-radius:16px;padding:6px;outline:0;}"
  "QListWidget::item{padding:9px 10px;border-radius:10px;}"
  "QListWidget::item:hover{background:%6;}"
  "QListWidget::item:selected{background:%7;color:#10131a;}"
  "QLabel#pageHeading{font-size:26px;font-weight:900;letter-spacing:0.1px;padding:7px 2px 4px;}"
  "QLineEdit#pageSearch{background:%5;border:1px solid %4;border-radius:18px;padding:11px 16px;font-size:14px;min-height:24px;}"
  "QLineEdit#pageSearch:focus{border:1px solid %7;}"
  "QLabel#mediaResultsSummary{color:palette(mid);font-size:12px;font-weight:700;padding:2px 4px;}"
  "QListWidget#masterSearchResults,QListWidget#audioLibraryResults,QListWidget#videoLibraryResults,QListWidget#recentlyPlayedResults,QListWidget#favouritesResults,QListWidget#libraryResults{background:%5;border:1px solid %4;border-radius:18px;padding:8px;}"
  "QListWidget#audioLibraryResults::item,QListWidget#videoLibraryResults::item{padding:9px;border-radius:14px;}"
  "QListWidget#artistsAlbumGroups,QListWidget#searchArtistAlbumGroups{background:%5;border:1px solid %4;border-radius:18px;padding:8px;}"
  "QListWidget#artistsAlbumGroups::item,QListWidget#searchArtistAlbumGroups::item{padding:9px;border:1px solid %4;border-radius:16px;background:%3;font-weight:750;}"
  "QListWidget#artistsAlbumGroups::item:hover,QListWidget#searchArtistAlbumGroups::item:hover{background:%6;border-color:%7;}"
  "QFrame#homeFeatureDailyMix{background:%3;border:1px solid %7;border-radius:22px;}" 
  "QFrame#homeFeatureResume{background:%5;border:1px solid %4;border-radius:22px;}"
  "QLabel#homeResumeArtwork{background:rgba(127,127,127,0.14);border:1px solid %4;border-radius:18px;color:palette(mid);font-size:30px;font-weight:900;}"
  "QLabel#homeFeatureEyebrow{color:%8;font-size:11px;font-weight:850;letter-spacing:1px;}"
  "QLabel#homeFeatureTitle{font-size:20px;font-weight:900;}"
  "QLabel#homeFeatureSubtitle{color:palette(mid);font-size:12px;}"
  "QTabWidget#settingsTabs::pane{border:1px solid %4;border-radius:16px;top:-1px;background:%5;}"
  "QTabWidget#settingsTabs QTabBar::tab{background:%3;color:%2;border:1px solid %4;border-bottom:0;border-top-left-radius:11px;border-top-right-radius:11px;padding:9px 15px;margin-right:4px;font-weight:700;}"
  "QTabWidget#settingsTabs QTabBar::tab:selected{background:%5;color:%7;border-color:%7;}"
  "QScrollArea#settingsGeneralScroll,QScrollArea#settingsMusicScroll,QScrollArea#settingsProfileScroll,QScrollArea#settingsDecoderScroll{background:transparent;border:0;}"
  "QScrollArea#iptvActionScroll,QScrollArea#onlineActionScroll{background:transparent;border:0;}"
  "QWidget#iptvActionHost,QWidget#onlineActionHost{background:transparent;}"

  "QDialog#profileManagerDialog,QDialog#profileEditorDialog{background:%3;border:1px solid %4;border-radius:20px;}"
  "QListWidget#profileManagerList{background:%5;border:1px solid %4;border-radius:16px;padding:8px;}"
  "QListWidget#profileManagerList::item{padding:10px;margin:3px;min-height:40px;border-radius:12px;font-weight:700;}"
  "QListWidget#profileManagerList::item:selected{background:%7;color:#10131a;}"
  "QPushButton#profileCreateButton{background:%7;border-color:%7;color:#10131a;font-weight:850;}"
  "QPushButton#profileUseButton{border-color:%7;font-weight:850;}"
  "QPushButton#profileDeleteButton{background:%5;border-color:%4;}"
  "QDialog#savedPlaylistManagerDialog{background:%3;border:1px solid %4;border-radius:20px;}"
  "QListWidget#savedPlaylistManagerList{background:%5;border:1px solid %4;border-radius:16px;padding:8px;}"
  "QListWidget#savedPlaylistManagerList::item{padding:10px;margin:3px;min-height:34px;border-radius:12px;font-weight:700;}"
  "QListWidget#savedPlaylistManagerList::item:selected{background:%7;color:#10131a;}"
  "QPushButton#savedPlaylistLoadButton{background:%7;border-color:%7;color:#10131a;font-weight:850;}"
  "QPushButton#savedPlaylistDeleteButton{background:%5;border-color:%4;}"
  "QPushButton#savedPlaylistSetCoverButton{border-color:%7;font-weight:750;}"
  "QPushButton#savedPlaylistResetCoverButton{background:%5;border-color:%4;}"
  "QListWidget#homeMostPlayed{background:%5;border:1px solid %4;border-radius:16px;padding:8px;}"
  "QListWidget#homeMostPlayed::item{padding:8px;border-radius:13px;}"
  "QLabel#homeTitle{font-size:30px;font-weight:900;letter-spacing:0.2px;padding:8px 2px 0;}"
  "QLabel#homeSubtitle{color:palette(mid);font-size:14px;padding:0 2px 6px;}"
  "QLabel#homeSectionTitle{font-size:17px;font-weight:850;padding:8px 2px 2px;}"
  "QPushButton#homeActionSecondary{background:%5;border:1px solid %4;border-radius:14px;padding:10px 15px;font-weight:750;min-height:22px;}"
  "QPushButton#homeActionSecondary:hover{background:%6;border-color:%7;}"
  "QPushButton#moodShortcut{background:%5;border:1px solid %4;border-radius:18px;padding:7px 13px;font-size:12px;font-weight:750;min-height:18px;}"
  "QPushButton#moodShortcut:hover{background:%6;border-color:%8;}"
  "QLabel#homeStat{background:%3;border:1px solid %4;border-radius:14px;padding:10px 14px;font-size:13px;font-weight:850;}"
  "QPushButton#homeContinue{background:%3;border:1px solid %7;border-radius:18px;padding:13px 18px;text-align:left;font-weight:800;}"
  "QPushButton#homeContinue:hover{background:%6;}"
  "QListWidget#homeSavedPlaylists,QListWidget#homePlaylistCards,QListWidget#homeImportedFolders{background:%5;border:1px solid %4;border-radius:16px;padding:6px;}"
   "QListWidget#homeRecentlyPlayed,QListWidget#homeRecentlyAdded{background:transparent;border:0;padding:0;}"
  "QListWidget#homeSavedPlaylists::item{background:%3;border:1px solid %4;border-radius:15px;padding:7px 12px;margin:2px;min-height:30px;font-weight:750;}"
  "QListWidget#homeSavedPlaylists::item:hover{background:%6;border-color:%7;}"
  "QListWidget#homeRecentlyAdded::item,QListWidget#homePlaylistCards::item,QListWidget#homeImportedFolders::item{padding:8px;border-radius:13px;}"
  "QListWidget#homePlaylistCards::item{background:%3;border:1px solid %4;border-radius:999px;padding:7px 12px;margin:2px;min-height:28px;font-weight:750;}"
  "QListWidget#homePlaylistCards::item:hover,QListWidget#homeImportedFolders::item:hover{background:%6;border-color:%7;}"
  "QListWidget#homeRecentlyAdded::item:hover,QListWidget#homeRecentlyPlayed::item:hover,QListWidget#homeSavedPlaylists::item:hover{background:%6;}"
  "QMenu{background:%3;color:%2;border:1px solid %4;padding:6px;}"
  "QMenu::item{padding:8px 24px;border-radius:8px;}"
  "QMenu::item:selected{background:%6;}"
  "QSlider::groove:horizontal{height:5px;background:%4;border-radius:3px;}"
  "QSlider::handle:horizontal{background:%7;width:15px;margin:-5px 0;border-radius:8px;}"
  "QScrollBar:vertical{background:transparent;width:10px;margin:2px;}"
  "QScrollBar::handle:vertical{background:%4;border-radius:5px;min-height:28px;}"
  "QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical{height:0;}"
  "QLabel#lyricsCuePanel{background:%5;border:1px solid %4;border-radius:18px;padding:14px 18px;min-height:84px;}"
  "QLabel#pageDescription{color:palette(mid);font-size:13px;padding:2px 3px 8px;}"
  "QFrame#iptvManagementCard,QFrame#epgImportCard,QFrame#onlineVideoCard{background:%3;border:1px solid %4;border-radius:20px;}"
  "QListView#iptvChannelBrowser{background:%5;border:1px solid %4;border-radius:15px;padding:7px;outline:0;}"
  "QListView#iptvChannelBrowser::item{padding:10px 12px;border-radius:10px;min-height:34px;}"
  "QListView#iptvChannelBrowser::item:hover{background:%6;}"
  "QListView#iptvChannelBrowser::item:selected{background:%7;color:#10131a;}"
  "QLineEdit#iptvChannelSearch,QLineEdit#iptvPlaylistUrl,QLineEdit#onlineVideoUrl{min-height:26px;}"
  "QTabWidget::pane{background:%3;border:1px solid %4;border-radius:16px;top:-1px;}"
  "QTabBar::tab{background:%5;color:%2;border:1px solid %4;border-top-left-radius:10px;border-top-right-radius:10px;padding:9px 15px;margin-right:4px;font-weight:700;}"
  "QTabBar::tab:selected{background:%7;color:#10131a;border-color:%7;}"
  "QProgressBar{background:%5;border:1px solid %4;border-radius:7px;text-align:center;color:%2;min-height:10px;}"
  "QProgressBar::chunk{background:%7;border-radius:6px;}"
  "QToolTip{background:%3;color:%2;border:1px solid %4;padding:5px 8px;border-radius:8px;}"
 ).arg(backgroundStyle,fg,panel,border,surface,hover,accent,companionAccent);
 setStyleSheet(style);
}
void MainWindow::openMiniPlayer(){
 if(m_miniPlayer){m_miniPlayer->showNormal();m_miniPlayer->raise();m_miniPlayer->activateWindow();return;}
 const bool miniPlayerAlwaysOnTop=QSettings().value(QStringLiteral("window/miniPlayerAlwaysOnTop"),true).toBool();Qt::WindowFlags miniPlayerFlags=Qt::Tool;if(miniPlayerAlwaysOnTop)miniPlayerFlags|=Qt::WindowStaysOnTopHint;auto *dialog=new QDialog(this,miniPlayerFlags);m_miniPlayer=dialog;dialog->setWindowTitle(tr("Infinity Player · Mini Player"));dialog->resize(520,360);dialog->setMinimumSize(360,250);
 auto *layout=new QVBoxLayout(dialog);layout->setContentsMargins(10,10,10,10);layout->setSpacing(8);
 auto *heading=new QLabel(m_currentMediaLocation.isEmpty()?tr("Infinity Player"):QFileInfo(m_currentMediaLocation).fileName(),dialog);heading->setObjectName(QStringLiteral("brand"));layout->addWidget(heading);
 auto *surface=new QWidget(dialog);surface->setObjectName(QStringLiteral("videoSurface"));surface->setAttribute(Qt::WA_NativeWindow);surface->setMinimumHeight(160);layout->addWidget(surface,1);m_miniVideoSurface=surface;
 auto seekBy=[this](qint64 delta){if(!m_media)return;const qint64 duration=m_media->duration();const qint64 target=qMax<qint64>(0,m_media->currentTime()+delta);m_media->seek(duration>0?qMin(duration,target):target);};
 auto *controls=new QHBoxLayout;auto *previous=new QPushButton(tr("Previous"),dialog);auto *back10=new QPushButton(tr("-10s"),dialog);auto *play=new QPushButton(tr("Play"),dialog);auto *pause=new QPushButton(tr("Pause"),dialog);auto *forward10=new QPushButton(tr("+10s"),dialog);auto *next=new QPushButton(tr("Next"),dialog);auto *stop=new QPushButton(tr("Stop"),dialog);
 for(QPushButton *button:{previous,back10,play,pause,forward10,next,stop}){button->setMinimumWidth(42);controls->addWidget(button);}
 connect(previous,&QPushButton::clicked,this,&MainWindow::playPreviousPlaylistItem);connect(back10,&QPushButton::clicked,this,[seekBy]{seekBy(-10000);});connect(play,&QPushButton::clicked,m_media,&MediaController::play);connect(pause,&QPushButton::clicked,m_media,&MediaController::pause);connect(forward10,&QPushButton::clicked,this,[seekBy]{seekBy(10000);});connect(next,&QPushButton::clicked,this,&MainWindow::playNextPlaylistItem);connect(stop,&QPushButton::clicked,this,[this]{m_media->stop();if(m_eqTestSignalActive)cleanupEqualizerTestSignal(250);});
 layout->addLayout(controls);auto *miniVolumeRow=new QHBoxLayout;miniVolumeRow->addWidget(new QLabel(tr("Volume"),dialog));auto *miniVolume=new QSlider(Qt::Horizontal,dialog);miniVolume->setRange(0,100);miniVolume->setValue(m_currentVolume);miniVolume->setMinimumWidth(110);miniVolumeRow->addWidget(miniVolume,1);m_volumeSliders.append(miniVolume);connect(miniVolume,&QSlider::valueChanged,this,&MainWindow::setMasterVolume);setMasterVolume(miniVolume->value());
 auto *moreControls=new QToolButton(dialog);moreControls->setText(tr("More"));moreControls->setPopupMode(QToolButton::InstantPopup);moreControls->setToolTip(tr("More mini-player controls"));
 auto *moreMenu=new QMenu(moreControls);moreControls->setMenu(moreMenu);
 auto *favouriteAction=moreMenu->addAction(tr("Favourite"));favouriteAction->setCheckable(true);favouriteAction->setChecked(!m_currentMediaLocation.isEmpty()&&m_library.isFavourite(m_currentMediaLocation));favouriteAction->setEnabled(!m_currentMediaLocation.isEmpty());
 connect(moreMenu,&QMenu::aboutToShow,this,[this,favouriteAction]{
  const bool hasMedia=!m_currentMediaLocation.isEmpty();
  favouriteAction->setEnabled(hasMedia);
  const QSignalBlocker blocker(favouriteAction);
  favouriteAction->setChecked(hasMedia&&m_library.isFavourite(m_currentMediaLocation));
 });
 connect(favouriteAction,&QAction::toggled,this,[this,favouriteAction](bool){
  if(m_currentMediaLocation.isEmpty()){const QSignalBlocker blocker(favouriteAction);favouriteAction->setChecked(false);return;}
  const bool added=m_library.toggleFavourite(m_currentMediaLocation);
  {const QSignalBlocker blocker(favouriteAction);favouriteAction->setChecked(added);}
  if(m_favouriteButton)m_favouriteButton->setText(added?tr("★ Favourited"):tr("☆ Favourite"));
  for(const auto &refresh:m_pageRefreshers)if(refresh)refresh();
 });
 auto *shuffleAction=moreMenu->addAction(tr("Shuffle"));shuffleAction->setCheckable(true);shuffleAction->setChecked(m_shufflePlaylist);
 connect(shuffleAction,&QAction::toggled,this,[this](bool enabled){m_shufflePlaylist=enabled;QSettings().setValue(QStringLiteral("playlist/shuffle"),enabled);});
 auto *repeatAction=moreMenu->addAction(tr("Repeat playlist"));repeatAction->setCheckable(true);repeatAction->setChecked(m_repeatPlaylist);
 connect(repeatAction,&QAction::toggled,this,[this](bool enabled){m_repeatPlaylist=enabled;QSettings().setValue(QStringLiteral("playlist/repeat"),enabled);});
 connect(moreMenu,&QMenu::aboutToShow,this,[this,shuffleAction,repeatAction]{const QSignalBlocker shuffleBlock(shuffleAction);const QSignalBlocker repeatBlock(repeatAction);shuffleAction->setChecked(m_shufflePlaylist);repeatAction->setChecked(m_repeatPlaylist);});
 moreMenu->addSeparator();
 auto *equalizerAction=moreMenu->addAction(tr("Equalizer"));connect(equalizerAction,&QAction::triggered,this,[this]{openEqualizer();});
 auto *queueAction=moreMenu->addAction(tr("Show queue"));connect(queueAction,&QAction::triggered,this,[this]{if(m_playlistDock){m_playlistDock->show();m_playlistDock->raise();}showNormal();raise();activateWindow();});
 auto *pipAction=moreMenu->addAction(tr("Always on top"));pipAction->setCheckable(true);pipAction->setChecked(miniPlayerAlwaysOnTop);
 connect(pipAction,&QAction::toggled,dialog,[this,dialog](bool enabled){QSettings().setValue(QStringLiteral("window/miniPlayerAlwaysOnTop"),enabled);dialog->setWindowFlag(Qt::WindowStaysOnTopHint,enabled);dialog->show();if(m_miniVideoSurface&&m_media)m_media->setVideoWindow(m_miniVideoSurface->winId());});
 miniVolumeRow->addWidget(moreControls);
 auto *returnButton=new QPushButton(tr("Return to main"),dialog);connect(returnButton,&QPushButton::clicked,dialog,[dialog]{dialog->close();});miniVolumeRow->addWidget(returnButton);layout->addLayout(miniVolumeRow);
 connect(dialog,&QDialog::finished,this,[this,dialog,miniVolume]{m_volumeSliders.removeAll(miniVolume);if(m_miniPlayer==dialog){m_miniPlayer=nullptr;m_miniVideoSurface=nullptr;}if(m_videoSurface&&m_media)m_media->setVideoWindow(m_videoSurface->winId());dialog->deleteLater();});
 dialog->show();surface->winId();m_media->setVideoWindow(surface->winId());
}
void MainWindow::toggleFullscreen(){
 if(!isFullScreen()){
  m_navigationWasVisible=m_navigationDock&&m_navigationDock->isVisible();m_playlistWasVisible=m_playlistDock&&m_playlistDock->isVisible();
  showFullScreen();if(m_navigationDock)m_navigationDock->hide();if(m_playlistDock)m_playlistDock->hide();
  for(QWidget *widget:m_fullscreenControls)widget->show();
  if(m_cursorHidden){QApplication::restoreOverrideCursor();m_cursorHidden=false;}m_fullscreenControlsHidden=false;if(m_fullscreenHideTimer)m_fullscreenHideTimer->start(5000);
 }else{
  if(m_fullscreenHideTimer)m_fullscreenHideTimer->stop();for(QWidget *widget:m_fullscreenControls)widget->show();
  if(m_cursorHidden){QApplication::restoreOverrideCursor();m_cursorHidden=false;}m_fullscreenControlsHidden=false;showNormal();
  if(m_navigationDock)m_navigationDock->setVisible(m_navigationWasVisible);if(m_playlistDock)m_playlistDock->setVisible(m_playlistWasVisible);
 }
}
void MainWindow::showFullscreenControls(){if(!isFullScreen())return;for(QWidget *widget:m_fullscreenControls)widget->show();if(m_cursorHidden){QApplication::restoreOverrideCursor();m_cursorHidden=false;}m_fullscreenControlsHidden=false;if(m_fullscreenHideTimer)m_fullscreenHideTimer->start(5000);}
void MainWindow::hideFullscreenControls(){if(!isFullScreen())return;for(QWidget *widget:m_fullscreenControls)widget->hide();if(!m_cursorHidden){QApplication::setOverrideCursor(Qt::BlankCursor);m_cursorHidden=true;}m_fullscreenControlsHidden=true;}
bool MainWindow::eventFilter(QObject *watched,QEvent *event){
 if(auto *button=qobject_cast<QAbstractButton*>(watched);button&&event){
  if(event->type()==QEvent::MouseButtonPress)button->setProperty("_infinityClickSoundPlayed",false);
  else if(event->type()==QEvent::MouseButtonRelease&&QSettings().value(QStringLiteral("appearance/uiClickSound"),true).toBool()&&!button->property("_infinityClickSoundPlayed").toBool()&&button->isEnabled()&&button->isVisible()){
   button->setProperty("_infinityClickSoundPlayed",true);playUiClickSound();
  }
 }
 if(watched==m_videoViewport&&event){
  if(event->type()==QEvent::Resize){applyVideoTransform();applyVideoDisplayMode();if(m_gestureHud&&m_gestureHud->isVisible()){m_gestureHud->adjustSize();m_gestureHud->move(qMax(8,(m_videoViewport->width()-m_gestureHud->width())/2),qMax(8,m_videoViewport->height()-m_gestureHud->height()-24));}}
 }
 if((watched==m_videoSurface||watched==m_videoViewport)&&event){
  if(event->type()==QEvent::MouseButtonDblClick){m_gestureActive=false;toggleFullscreen();return true;}
  if(event->type()==QEvent::MouseButtonPress){
   auto *mouse=static_cast<QMouseEvent*>(event);if(mouse->button()==Qt::LeftButton){m_gestureActive=true;m_gestureStarted=false;m_gestureStartPos=watched==m_videoSurface?m_videoSurface->mapTo(m_videoViewport,mouse->position().toPoint()):mouse->position().toPoint();m_gestureStartVolume=m_currentVolume;m_gestureStartBrightness=m_videoBrightness;m_gestureStartTimeMs=m_media?m_media->currentTime():0;m_gestureMode.clear();}
  }else if(event->type()==QEvent::MouseMove&&m_gestureActive){
   auto *mouse=static_cast<QMouseEvent*>(event);const QPoint current=watched==m_videoSurface?m_videoSurface->mapTo(m_videoViewport,mouse->position().toPoint()):mouse->position().toPoint();const int dx=current.x()-m_gestureStartPos.x(),dy=current.y()-m_gestureStartPos.y();
   if(!m_gestureStarted){if(qAbs(dx)<10&&qAbs(dy)<10)return true;if(qAbs(dx)>qAbs(dy)*1.12)m_gestureMode=QStringLiteral("seek");else if(qAbs(dy)>qAbs(dx)*1.12)m_gestureMode=m_gestureStartPos.x()<m_videoViewport->width()/2?QStringLiteral("brightness"):QStringLiteral("volume");else return true;m_gestureStarted=true;}
   if(m_gestureMode==QStringLiteral("volume")){const int value=qBound(0,m_gestureStartVolume-qRound(static_cast<double>(dy)/qMax(1,m_videoViewport->height())*100.0),100);setMasterVolume(value);showGestureHud(tr("Volume · %1%").arg(value));}
   else if(m_gestureMode==QStringLiteral("brightness")){setVideoBrightness(m_gestureStartBrightness-qRound(static_cast<double>(dy)/qMax(1,m_videoViewport->height())*160.0));}
   else if(m_gestureMode==QStringLiteral("seek")){const qint64 duration=m_media?m_media->duration():0;const qint64 maxSeconds=qBound<qint64>(static_cast<qint64>(30),duration>0?duration/4000:static_cast<qint64>(30),static_cast<qint64>(120));const qint64 delta=qRound64(static_cast<double>(dx)/qMax(1,m_videoViewport->width())*maxSeconds*1000.0);const qint64 target=qBound<qint64>(static_cast<qint64>(0),m_gestureStartTimeMs+delta,duration>0?duration:m_gestureStartTimeMs+delta);if(m_media)m_media->seek(target);showGestureHud(tr("Seek · %1 · %2").arg(delta>=0?QStringLiteral("+%1s").arg(delta/1000):QStringLiteral("%1s").arg(delta/1000),timeText(target)));}
   return true;
  }else if(event->type()==QEvent::MouseButtonRelease&&m_gestureActive){const bool consumed=m_gestureStarted;m_gestureActive=false;m_gestureStarted=false;m_gestureMode.clear();if(consumed)return true;}
  else if(event->type()==QEvent::Wheel){auto *wheel=static_cast<QWheelEvent*>(event);const int step=wheel->angleDelta().y()>0?5:-5;setMasterVolume(m_currentVolume+step);showGestureHud(tr("Volume · %1%").arg(m_currentVolume));return true;}
 }
 if(isFullScreen()&&event&&event->type()==QEvent::MouseMove)showFullscreenControls();
 return QMainWindow::eventFilter(watched,event);
}
void MainWindow::ensureMediaTagIndex(const QStringList &paths){
 const QString profile=m_library.activeProfile();
 if(m_mediaTagIndexBusy)return;
 if(m_mediaTagProfile!=profile){
  m_mediaTagIndex.clear();m_mediaTagStamps.clear();m_pendingMediaTagStamps.clear();m_mediaTagProfile=profile;
 }
 QStringList pending;
 QHash<QString,QString> stamps;
 for(const QString &path:paths){
  const QUrl url(path);
  if(url.scheme().compare(QStringLiteral("http"),Qt::CaseInsensitive)==0
     ||url.scheme().compare(QStringLiteral("https"),Qt::CaseInsensitive)==0)continue;
  const QString localPath=url.isLocalFile()?url.toLocalFile():path;
  const QFileInfo info(localPath);
  if(!info.exists()||!info.isFile()||info.isSymLink())continue;
  const QString stamp=QString::number(info.size())+QLatin1Char(':')
      +QString::number(info.lastModified().toMSecsSinceEpoch());
  if(m_mediaTagStamps.value(path)==stamp)continue;
  pending.append(path);stamps.insert(path,stamp);
  if(pending.size()>=10000)break;
 }
 if(pending.isEmpty())return;
 m_mediaTagIndexBusy=true;m_pendingMediaTagProfile=profile;m_pendingMediaTagStamps=stamps;
 if(m_status)m_status->setText(tr("Reading artist and album tags for %1 local files…").arg(pending.size()));
 m_mediaTagWatcher->setFuture(QtConcurrent::run([pending]{
  QHash<QString,MediaTagReader::Tags> result;
  for(const QString &path:pending){
   const QUrl url(path);const QString localPath=url.isLocalFile()?url.toLocalFile():path;
   MediaTagReader::Tags tags;
   if(MediaTagReader::readLocalFile(localPath,&tags)&&!tags.isEmpty())
    result.insert(path,tags);
  }
  return result;
 }));
}

void MainWindow::showMediaTagGroup(const QString &heading,const QStringList &paths){
 if(paths.isEmpty())return;
 QDialog dialog(this);dialog.setWindowTitle(heading);dialog.resize(640,460);
 auto *layout=new QVBoxLayout(&dialog);
 auto *summary=new QLabel(tr("%1 tagged media file(s) in this group.").arg(paths.size()),&dialog);
 summary->setStyleSheet(QStringLiteral("color:palette(mid);"));layout->addWidget(summary);
 auto *tracks=new QListWidget(&dialog);tracks->setAlternatingRowColors(true);layout->addWidget(tracks,1);
 QStringList ordered=paths;
 std::stable_sort(ordered.begin(),ordered.end(),[this](const QString &left,const QString &right){
  const QString leftTitle=m_mediaTagIndex.value(left).title.isEmpty()?QFileInfo(left).completeBaseName():m_mediaTagIndex.value(left).title;
  const QString rightTitle=m_mediaTagIndex.value(right).title.isEmpty()?QFileInfo(right).completeBaseName():m_mediaTagIndex.value(right).title;
  return QString::compare(leftTitle,rightTitle,Qt::CaseInsensitive)<0;
 });
 for(const QString &path:ordered){
  const auto tags=m_mediaTagIndex.value(path);
  QString label=tags.title.isEmpty()?QFileInfo(path).completeBaseName():tags.title;
  QString details;
  if(!tags.artist.isEmpty())details=tags.artist;
  if(!tags.album.isEmpty())details+=details.isEmpty()?tags.album:QStringLiteral(" · ")+tags.album;
  if(!details.isEmpty())label+=QStringLiteral("  —  ")+details;
  auto *item=new QListWidgetItem(label,tracks);item->setToolTip(path);item->setData(Qt::UserRole,path);
 }
 auto *actions=new QHBoxLayout;
 auto *playSelected=new QPushButton(tr("Play selected"),&dialog);
 auto *playGroup=new QPushButton(tr("Play group"),&dialog);
 auto *addGroup=new QPushButton(tr("Add group to queue"),&dialog);
 auto *close=new QPushButton(tr("Close"),&dialog);
 actions->addWidget(playSelected);actions->addWidget(playGroup);actions->addWidget(addGroup);actions->addStretch();actions->addWidget(close);layout->addLayout(actions);
 auto queueGroup=[this,&dialog,&ordered](bool startPlayback){
  int firstAdded=-1;
  for(const QString &path:ordered){
   if(m_playlistPaths.contains(path))continue;
   const auto tags=m_mediaTagIndex.value(path);
   const QString title=tags.title.isEmpty()?QFileInfo(path).completeBaseName():tags.title;
   const QString group=!tags.album.isEmpty()?tags.album:tags.artist;
   if(firstAdded<0)firstAdded=m_playlistPaths.size();
   addPlaylistEntry(path,title,group);
  }
  savePlaylist();
  if(m_playlistDock)m_playlistDock->show();
  if(startPlayback){
   if(firstAdded<0&&!ordered.isEmpty())firstAdded=m_playlistPaths.indexOf(ordered.first());
   if(firstAdded>=0)playPlaylistRow(firstAdded);
  }
  dialog.accept();
 };
 connect(playSelected,&QPushButton::clicked,&dialog,[this,tracks,&dialog]{
  if(!tracks->currentItem())return;
  const QString path=tracks->currentItem()->data(Qt::UserRole).toString();
  dialog.accept();openFile(path);
 });
 connect(playGroup,&QPushButton::clicked,&dialog,[queueGroup]{queueGroup(true);});
 connect(addGroup,&QPushButton::clicked,&dialog,[queueGroup]{queueGroup(false);});
 connect(close,&QPushButton::clicked,&dialog,&QDialog::reject);
 connect(tracks,&QListWidget::itemDoubleClicked,&dialog,[this,&dialog](QListWidgetItem *item){
  if(!item)return;const QString path=item->data(Qt::UserRole).toString();dialog.accept();openFile(path);
 });
 if(tracks->count()>0)tracks->setCurrentRow(0);
 dialog.exec();
}

void MainWindow::chooseFile(){const QString p=QFileDialog::getOpenFileName(this,tr("Open media"),QString(),tr("Media (*.mp4 *.mkv *.mov *.avi *.mp3 *.flac *.wav *.m3u *.m3u8 *.ts);;All files (*)"));if(!p.isEmpty())openFile(p);}
void MainWindow::addFolderToLibrary(){
 const QString folder=QFileDialog::getExistingDirectory(this,tr("Add folder to Media Library"),QDir::homePath(),QFileDialog::ShowDirsOnly);
 if(folder.isEmpty())return;
 QString savedPath=QDir(folder).canonicalPath();
 if(savedPath.isEmpty())savedPath=QDir::cleanPath(QFileInfo(folder).absoluteFilePath());
 const QString key=ProfileStateStore::settingsKey(m_library.activeProfile(),QStringLiteral("library/folders"));
 QSettings settings;QStringList folders=settings.value(key).toStringList();
 bool alreadySaved=false;
 for(const QString &existing:folders){
#ifdef Q_OS_WIN
  if(existing.compare(savedPath,Qt::CaseInsensitive)==0){alreadySaved=true;break;}
#else
  if(existing==savedPath){alreadySaved=true;break;}
#endif
 }
 if(!alreadySaved){if(folders.size()>=256){QMessageBox::warning(this,tr("Add folder"),tr("A maximum of 256 saved Library folders is supported for each profile."));return;}folders.append(savedPath);settings.setValue(key,folders);}
 scanFolderIntoLibrary(savedPath);
}
void MainWindow::scanFolderIntoLibrary(const QString &folder,QWidget *progressParent){
 QWidget *dialogParent=progressParent?progressParent:this;
 if(!QDir(folder).exists()){QMessageBox::warning(dialogParent,tr("Scan folder"),tr("This folder is no longer available. Remove it from Manage folders or reconnect the drive."));return;}
 const QStringList filters{QStringLiteral("*.mp4"),QStringLiteral("*.m4v"),QStringLiteral("*.mkv"),QStringLiteral("*.mov"),QStringLiteral("*.avi"),QStringLiteral("*.wmv"),QStringLiteral("*.webm"),QStringLiteral("*.ts"),QStringLiteral("*.m2ts"),QStringLiteral("*.mp3"),QStringLiteral("*.m4a"),QStringLiteral("*.aac"),QStringLiteral("*.flac"),QStringLiteral("*.wav"),QStringLiteral("*.ogg"),QStringLiteral("*.opus"),QStringLiteral("*.wma"),QStringLiteral("*.aiff")};
 std::atomic_bool cancelled{false};
 QProgressDialog progress(tr("Scanning media files…"),tr("Cancel"),0,10001,dialogParent);
 progress.setWindowModality(Qt::WindowModal);progress.setMinimumDuration(300);progress.setValue(0);
 QFutureWatcher<QStringList> watcher;
 connect(&progress,&QProgressDialog::canceled,&progress,[&cancelled]{cancelled.store(true);});
 connect(&watcher,&QFutureWatcher<QStringList>::finished,&progress,&QProgressDialog::accept);
 watcher.setFuture(QtConcurrent::run([folder,filters,&cancelled,&progress]{
  QStringList found;
  QDirIterator iterator(folder,filters,QDir::Files|QDir::Readable|QDir::NoSymLinks,QDirIterator::Subdirectories);
  while(iterator.hasNext()&&found.size()<10000&&!cancelled.load()){
   const QString path=iterator.next();found.append(path);
   if(found.size()%100==0){
    const int count=found.size();
    QMetaObject::invokeMethod(&progress,[&progress,count]{progress.setLabelText(QObject::tr("Found %1 media files…").arg(count));progress.setValue(count);},Qt::QueuedConnection);
   }
  }
  return found;
 }));
 progress.exec();
 if(progress.wasCanceled())cancelled.store(true);
 watcher.waitForFinished();
 const QStringList found=watcher.result();
 m_library.addManyToLibrary(found);
 const int indexed=found.size();
 for(const auto &refresh:m_pageRefreshers)if(refresh)refresh();
 if(m_favouriteButton)m_favouriteButton->setText(m_library.isFavourite(m_currentMediaLocation)?tr("★ Favourited"):tr("☆ Favourite"));
 m_status->setText(cancelled.load()?tr("Indexed %1 media files before cancellation from %2").arg(indexed).arg(folder):tr("Indexed %1 media files from %2").arg(indexed).arg(folder));
}
void MainWindow::manageLibraryFolders(){
 QDialog dialog(this);dialog.setWindowTitle(tr("Manage Library Folders"));dialog.resize(680,420);
 auto *layout=new QVBoxLayout(&dialog);
 layout->addWidget(new QLabel(tr("Saved folders belong to the active profile. Rescan updates the Library; Forget removes only the folder registration and never deletes media files or existing Library entries."),&dialog));
 auto *list=new QListWidget(&dialog);layout->addWidget(list,1);
 const QString key=ProfileStateStore::settingsKey(m_library.activeProfile(),QStringLiteral("library/folders"));
 auto refresh=[list,key]{
  list->clear();
  const QStringList folders=QSettings().value(key).toStringList();
  for(const QString &path:folders){
   auto *item=new QListWidgetItem(path,list);
   item->setToolTip(QDir(path).exists()?path:QObject::tr("Folder is currently unavailable"));
   item->setData(Qt::UserRole,path);
  }
 };
 refresh();
 auto *actions=new QHBoxLayout;
 auto *add=new QPushButton(tr("Add & scan…"),&dialog);
 auto *rescan=new QPushButton(tr("Rescan selected"),&dialog);
 auto *forget=new QPushButton(tr("Forget selected"),&dialog);
 auto *close=new QPushButton(tr("Close"),&dialog);
 actions->addWidget(add);actions->addWidget(rescan);actions->addWidget(forget);actions->addStretch();actions->addWidget(close);layout->addLayout(actions);
 connect(add,&QPushButton::clicked,&dialog,[this,&dialog]{dialog.accept();QTimer::singleShot(0,this,[this]{addFolderToLibrary();});});
 connect(rescan,&QPushButton::clicked,&dialog,[this,list,&dialog]{
  if(!list->currentItem())return;
  scanFolderIntoLibrary(list->currentItem()->data(Qt::UserRole).toString(),&dialog);
 });
 connect(forget,&QPushButton::clicked,&dialog,[this,list,key,&refresh]{
  if(!list->currentItem())return;
  const QString path=list->currentItem()->data(Qt::UserRole).toString();
  if(QMessageBox::question(this,tr("Forget folder"),tr("Remove this folder from the active profile's saved folder list? Existing Library entries and files will not be deleted."))!=QMessageBox::Yes)return;
  QStringList folders=QSettings().value(key).toStringList();
  folders.removeAll(path);QSettings().setValue(key,folders);refresh();
  m_status->setText(tr("Folder registration removed; existing Library entries were kept."));
 });
 connect(close,&QPushButton::clicked,&dialog,&QDialog::accept);
 dialog.exec();
}
void MainWindow::openNetworkUrl(){bool ok=false;const QString u=QInputDialog::getText(this,tr("Open network stream"),tr("Enter a full HTTP(S), HLS/M3U8, RTSP or libVLC-supported URL:"),QLineEdit::Normal,QString(),&ok).trimmed();if(!ok||u.isEmpty())return;const QUrl parsed(u);if(!parsed.isValid()||parsed.scheme().isEmpty()){QMessageBox::warning(this,tr("Invalid URL"),tr("Enter a complete URL including its protocol."));return;}openFile(u);}
void MainWindow::chooseSubtitle(){const QString p=QFileDialog::getOpenFileName(this,tr("Load subtitle"),QString(),tr("Subtitles (*.srt *.ass *.ssa *.sub *.vtt);;All files (*)"));if(!p.isEmpty()&&!m_media->loadExternalSubtitle(p))QMessageBox::warning(this,tr("Subtitle"),tr("Could not load selected subtitle."));}
void MainWindow::setSpectrumVisualizerEnabled(bool enabled){
 if(m_media)m_media->setVisualizerEnabled(enabled);
 if(m_spectrumWidget)m_spectrumWidget->setActive(enabled);
 QSettings().setValue(QStringLiteral("audio/visualizerEnabled"),enabled);
 for(QCheckBox *toggle:m_visualizerToggles){
  if(!toggle)continue;
  const QSignalBlocker blocker(toggle);
  toggle->setChecked(enabled);
 }
}

void MainWindow::applyMusicPreset(const QString &name){
 static const QMap<QString,QVector<float>> presets{
  {QStringLiteral("Flat"),{0,0,0,0,0,0,0,0,0,0}},
  {QStringLiteral("Bass Boost"),{6,5,4,2,0,0,0,0,0,0}},
  {QStringLiteral("Vocal"),{-2,-1,0,2,5,5,3,0,-1,-2}},
  {QStringLiteral("Rock"),{5,3,-2,-3,0,3,5,6,6,5}},
  {QStringLiteral("Pop"),{-1,2,4,5,2,-1,-1,0,1,2}},
  {QStringLiteral("Classical"),{4,3,2,1,-1,-1,0,2,3,4}},
  {QStringLiteral("Night Mode"),{3,2,1,0,2,3,2,1,0,-1}}
 };
 const auto preset=presets.constFind(name);if(preset==presets.cend())return;
 m_media->setEqualizerPreamp(0.0f);QSettings().setValue(QStringLiteral("audio/eqPreamp"),0);
 QVector<float> values=preset.value();
 if(m_media->equalizerBandCount()==20&&values.size()==10){
  const int anchors[10]={2,4,6,7,8,10,12,16,17,18};
  QVector<float> expanded(20,values.first());
  for(int i=0;i<20;++i){
   int upper=0;while(upper<9&&anchors[upper]<i)++upper;
   if(upper==0)expanded[i]=values.first();
   else if(upper>=10)expanded[i]=values.last();
   else{
    const int left=upper-1;const float position=static_cast<float>(i-anchors[left])/qMax(1,anchors[upper]-anchors[left]);
    expanded[i]=values[left]+(values[upper]-values[left])*position;
   }
  }
  values=expanded;
 }
 for(int i=0;i<m_media->equalizerBandCount()&&i<values.size();++i){
  m_media->setEqualizerBand(i,values.at(i));
  QSettings().setValue(QStringLiteral("audio/eq/%1").arg(i),qRound(values.at(i)));
 }
 m_media->setEqualizerEnabled(true);QSettings().setValue(QStringLiteral("audio/equalizerEnabled"),true);QSettings().setValue(QStringLiteral("audio/defaultPreset"),name);
}
void MainWindow::savePlaybackResume(bool force){
 if(m_currentMediaLocation.isEmpty()||!m_media)return;
 const qint64 now=QDateTime::currentMSecsSinceEpoch();
 if(!force&&now-m_lastResumeSaveMs<8000)return;
 const qint64 duration=m_media->duration(),position=m_media->currentTime();
 if(duration<=0||position<5000)return;
 QSettings settings;const QString resumeProfile=m_currentMediaProfile.isEmpty()?m_library.activeProfile():m_currentMediaProfile;
 const QString locationKey=ProfileStateStore::settingsKey(resumeProfile,QStringLiteral("resume/location"));
 const QString positionKey=ProfileStateStore::settingsKey(resumeProfile,QStringLiteral("resume/positionMs"));
 const QString durationKey=ProfileStateStore::settingsKey(resumeProfile,QStringLiteral("resume/durationMs"));
 const bool updatesVisibleResume=resumeProfile.compare(m_library.activeProfile(),Qt::CaseInsensitive)==0;
 if(duration-position<=15000){settings.remove(locationKey);settings.remove(positionKey);settings.remove(durationKey);if(m_continueButton&&updatesVisibleResume)m_continueButton->setVisible(false);m_lastResumeSaveMs=now;return;}
 settings.setValue(locationKey,m_currentMediaLocation);
 settings.setValue(positionKey,position);
 settings.setValue(durationKey,duration);
 if(m_continueButton&&updatesVisibleResume){const QString title=QFileInfo(m_currentMediaLocation).fileName().isEmpty()?m_currentMediaLocation:QFileInfo(m_currentMediaLocation).fileName();m_continueButton->setText(tr("Continue · %1 (%2 / %3)").arg(title,timeText(position),timeText(duration)));m_continueButton->setIcon(localMediaArtworkIcon(m_currentMediaLocation,QSize(48,48)));m_continueButton->setVisible(true);}
 m_lastResumeSaveMs=now;
}
void MainWindow::continueLastPlayback(){
 QSettings settings;const QString resumeProfile=m_library.activeProfile();
 const QString location=settings.value(ProfileStateStore::settingsKey(resumeProfile,QStringLiteral("resume/location"))).toString();
 const qint64 position=settings.value(ProfileStateStore::settingsKey(resumeProfile,QStringLiteral("resume/positionMs")),0).toLongLong();
 const qint64 duration=settings.value(ProfileStateStore::settingsKey(resumeProfile,QStringLiteral("resume/durationMs")),0).toLongLong();
 if(location.isEmpty()||position<5000||duration<=position+15000){QMessageBox::information(this,tr("Continue"),tr("There is no saved playback position to resume."));return;}
 const QUrl url(location);
 const bool remote=url.scheme()==QStringLiteral("http")||url.scheme()==QStringLiteral("https");
 if(!remote&&!QFileInfo::exists(url.isLocalFile()?url.toLocalFile():location)){QMessageBox::warning(this,tr("Continue"),tr("The saved media file is no longer available."));return;}
 m_pendingResumeLocation=location;m_pendingResumePositionMs=position;m_pendingResumeSeek=true;if(m_continueButton)m_continueButton->setVisible(false);
 openFile(location);
}

void MainWindow::createNamedPlaylist(){
 bool typeOk=false;
 const QString type=QInputDialog::getItem(this,tr("New playlist"),tr("Playlist type:"),{tr("Audio"),tr("Video")},0,false,&typeOk);
 if(!typeOk)return;
 bool nameOk=false;
 const QString name=QInputDialog::getText(this,tr("New playlist"),tr("Playlist name:"),QLineEdit::Normal,QString(),&nameOk).trimmed();
 if(!nameOk||name.isEmpty())return;
 const bool video=type==tr("Video");
 if(!m_library.saveNamedPlaylist(name,video,QJsonArray{})){
  QMessageBox::warning(this,tr("New playlist"),tr("Could not create this playlist. The name may already exist or the profile playlist limit has been reached."));
  return;
 }
 for(const auto &refresh:m_pageRefreshers)if(refresh)refresh();
 m_status->setText(tr("Created empty %1 playlist: %2. Select it and choose Add files.").arg(video?tr("Video"):tr("Audio"),name));
}
void MainWindow::addFilesToNamedPlaylist(const QString &name,bool video){
 if(name.trimmed().isEmpty())return;
 const QString filter=video
  ?tr("Video files (*.mp4 *.mkv *.mov *.avi *.wmv *.webm *.ts);;All files (*)")
  :tr("Audio files (*.mp3 *.flac *.wav *.aac *.m4a *.ogg *.opus *.wma *.aiff *.alac);;All files (*)");
 const QStringList files=QFileDialog::getOpenFileNames(this,tr("Add files to %1").arg(name),QString(),filter);
 if(files.isEmpty())return;
 QJsonArray entries=m_library.savedPlaylistEntries(name,video);
 QSet<QString> known;
 for(const QJsonValue &value:entries){
  const QString location=value.isString()?value.toString():value.toObject().value(QStringLiteral("url")).toString();
  if(!location.isEmpty())known.insert(location.toCaseFolded());
 }
 int added=0;
 for(const QString &file:files){
  if(!MediaLibraryQuery::matchesMediaType(file,video?QStringLiteral("video"):QStringLiteral("audio")))continue;
  const QString location=QFileInfo(file).absoluteFilePath();
  const QString key=location.toCaseFolded();
  if(known.contains(key))continue;
  if(entries.size()>=10000)break;
  QJsonObject entry;
  entry.insert(QStringLiteral("url"),location);
  entry.insert(QStringLiteral("title"),QFileInfo(location).fileName());
  entries.append(entry);
  known.insert(key);
  ++added;
 }
 if(added==0){
  QMessageBox::information(this,tr("Add files"),tr("No new matching %1 files were selected.").arg(video?tr("video"):tr("audio")));
  return;
 }
 if(!m_library.saveNamedPlaylist(name,video,entries,true)){
  QMessageBox::warning(this,tr("Add files"),tr("Could not update this playlist. Check the file count or playlist data."));
  return;
 }
 for(const auto &refresh:m_pageRefreshers)if(refresh)refresh();
 m_status->setText(tr("Added %1 file(s) to %2.").arg(added).arg(name));
}
void MainWindow::playAllAudio(){
 QStringList tracks;
 QSet<QString> seen;
 for(const QString &path:m_library.libraryItems()){
  if(!MediaLibraryQuery::matchesMediaType(path,QStringLiteral("audio")))continue;
  const QString key=path.toCaseFolded();
  if(seen.contains(key))continue;
  seen.insert(key);
  tracks.append(path);
 }
 if(tracks.isEmpty()){
  QMessageBox::information(this,tr("Play All Audio"),tr("Add audio files to your Library first."));
  return;
 }
 m_media->stop();if(m_eqTestSignalActive)cleanupEqualizerTestSignal(500);m_playlistPaths.clear();m_playlistTitles.clear();m_playlistGroups.clear();m_playlistLogos.clear();m_playlistTvgIds.clear();m_playlist->clear();m_currentPlaylistRow=-1;
 for(const QString &path:tracks)addPlaylistEntry(path,QFileInfo(path).fileName());
 savePlaylist();playPlaylistRow(0);showNowPlaying();if(m_playlistDock)m_playlistDock->show();
 m_status->setText(tr("Play All Audio · %1 tracks").arg(tracks.size()));
}

void MainWindow::playDailyMix(){
 static const QStringList audioExtensions{"mp3","flac","wav","aac","m4a","ogg","opus","wma","aiff","alac"};
 QStringList candidates;
 auto appendAudio=[&](const QStringList &items){for(const QString &path:items){if(candidates.size()>=30)break;const QString suffix=QFileInfo(path).suffix().toLower();if(audioExtensions.contains(suffix)&&!candidates.contains(path))candidates.append(path);}};
 // Reserve a portion of the mix for tracks with genuine play history, then
 // broaden it with favourites, recent items and the rest of the Library.
 appendAudio(m_library.mostPlayedItems(12));
 appendAudio(m_library.favouriteItems());
 appendAudio(m_library.historyItems());
 appendAudio(m_library.libraryItems());
 if(candidates.isEmpty()){QMessageBox::information(this,tr("Daily Mix"),tr("Add a few audio tracks to your Library to create a Daily Mix."));return;}
 for(int i=candidates.size()-1;i>0;--i){const int j=QRandomGenerator::global()->bounded(i+1);candidates.swapItemsAt(i,j);}
 m_media->stop();if(m_eqTestSignalActive)cleanupEqualizerTestSignal(500);m_playlistPaths.clear();m_playlistTitles.clear();m_playlistGroups.clear();m_playlistLogos.clear();m_playlistTvgIds.clear();m_playlist->clear();m_currentPlaylistRow=-1;
 for(const QString &path:candidates)addPlaylistEntry(path,QFileInfo(path).fileName());
 savePlaylist();playPlaylistRow(0);showNowPlaying();m_playlistDock->show();m_status->setText(tr("Daily Mix · %1 tracks").arg(candidates.size()));
}

void MainWindow::cleanupEqualizerTestSignal(int delayMs){
 if(m_eqTestSignalTimer)m_eqTestSignalTimer->stop();
 if(m_media)m_media->stopAuxiliaryTestAudio();
 const QString path=m_eqTestSignalPath;
 m_eqTestSignalPath.clear();
 m_eqTestSignalActive=false;
 if(path.isEmpty())return;
 if(delayMs<=0){QFile::remove(path);return;}
 QTimer::singleShot(delayMs,this,[path]{QFile::remove(path);});
}
void MainWindow::playEqualizerTestSignal(){
 if(!m_media||!m_media->isReady()){
  QMessageBox::warning(this,tr("Live Wave Test"),tr("The libVLC audio engine is not ready."));
  return;
 }
 if(m_eqTestSignalActive){cleanupEqualizerTestSignal(0);m_status->setText(tr("Live Wave Test stopped."));return;}
 if(!m_currentMediaLocation.isEmpty()&&QMessageBox::question(this,tr("Live Wave Test"),tr("A low-volume test sweep will play alongside the current track for about five seconds. The main track will keep its current play/pause state. Continue?"))!=QMessageBox::Yes)return;
 const QString testPath=QDir(QDir::tempPath()).filePath(QStringLiteral("InfinityPlayer-EQ-Test-%1.wav").arg(QUuid::createUuid().toString(QUuid::WithoutBraces)));
 constexpr int sampleRate=44100;
 constexpr int channels=2;
 constexpr int bitsPerSample=16;
 constexpr int framesPerTone=sampleRate/4;
 const QVector<double> frequencies{20.0,31.5,50.0,80.0,125.0,200.0,315.0,500.0,800.0,1250.0,2000.0,3150.0,5000.0,6300.0,8000.0,10000.0,12500.0,16000.0,18000.0,20000.0};
 QByteArray pcm;
 pcm.reserve(frequencies.size()*framesPerTone*channels*bitsPerSample/8);
 QDataStream pcmStream(&pcm,QIODevice::WriteOnly);
 pcmStream.setByteOrder(QDataStream::LittleEndian);
 const qreal fadeFrames=sampleRate*0.012;
 const qreal twoPi=2.0*qAcos(-1.0);
 for(double frequency:frequencies){
  for(int frame=0;frame<framesPerTone;++frame){
   const qreal fadeIn=qBound<qreal>(0.0,frame/fadeFrames,1.0);
   const qreal fadeOut=qBound<qreal>(0.0,(framesPerTone-1-frame)/fadeFrames,1.0);
   const qreal envelope=qMin(fadeIn,fadeOut);
   const qreal sample=0.10*envelope*qSin(twoPi*frequency*frame/sampleRate);
   const qint16 quantized=static_cast<qint16>(qBound<qreal>(-1.0,sample,1.0)*32767.0);
   pcmStream<<quantized<<quantized;
  }
 }
 if(pcmStream.status()!=QDataStream::Ok){
  QMessageBox::warning(this,tr("Live Wave Test"),tr("Could not generate the test signal."));
  return;
 }
 QByteArray header;
 QDataStream headerStream(&header,QIODevice::WriteOnly);
 headerStream.setByteOrder(QDataStream::LittleEndian);
 headerStream.writeRawData("RIFF",4);
 headerStream<<static_cast<quint32>(36+pcm.size());
 headerStream.writeRawData("WAVE",4);
 headerStream.writeRawData("fmt ",4);
 headerStream<<quint32(16)<<quint16(1)<<quint16(channels)<<quint32(sampleRate)
             <<quint32(sampleRate*channels*bitsPerSample/8)
             <<quint16(channels*bitsPerSample/8)<<quint16(bitsPerSample);
 headerStream.writeRawData("data",4);
 headerStream<<static_cast<quint32>(pcm.size());
 if(headerStream.status()!=QDataStream::Ok||header.size()!=44){
  QMessageBox::warning(this,tr("Live Wave Test"),tr("Could not create a valid WAV header."));
  return;
 }
 QSaveFile output(testPath);
 if(!output.open(QIODevice::WriteOnly)||output.write(header)!=header.size()
    ||output.write(pcm)!=pcm.size()||!output.commit()){
  output.cancelWriting();
  QMessageBox::warning(this,tr("Live Wave Test"),tr("Could not save the temporary test signal."));
  return;
 }
 m_eqTestSignalPath=testPath;
 if(!m_media->playAuxiliaryTestAudio(testPath,m_currentVolume)){
  cleanupEqualizerTestSignal(0);
  QMessageBox::warning(this,tr("Live Wave Test"),tr("Could not start the auxiliary test-audio player. The current track was left unchanged."));
  return;
 }
 m_eqTestSignalActive=true;
 if(!m_eqTestSignalTimer){
  m_eqTestSignalTimer=new QTimer(this);
  m_eqTestSignalTimer->setInterval(120);
  connect(m_eqTestSignalTimer,&QTimer::timeout,this,[this]{
   if(!m_eqTestSignalActive||!m_media){if(m_eqTestSignalTimer)m_eqTestSignalTimer->stop();return;}
   if(!m_media->auxiliaryTestAudioFinished())return;
   const bool failed=m_media->auxiliaryTestAudioFailed();
   cleanupEqualizerTestSignal(250);
   if(m_status)m_status->setText(failed?tr("Live Wave Test playback failed."):tr("Live Wave Test complete · main playback was not interrupted."));
  });
 }
 m_eqTestSignalTimer->start();
 const QString activeTestPath=m_eqTestSignalPath;
 QTimer::singleShot(10000,this,[this,activeTestPath]{
  if(!m_eqTestSignalActive||m_eqTestSignalPath!=activeTestPath)return;
  cleanupEqualizerTestSignal(250);
  if(m_status)m_status->setText(tr("Live Wave Test timed out and was stopped; main playback continues."));
 });
 m_status->setText(tr("Live Wave Test · 20 reference frequencies · mixed alongside current playback"));
}
void MainWindow::openEqualizer(){
 QDialog dialog(this);dialog.setWindowTitle(tr("Audio Equalizer"));dialog.setMinimumSize(520,420);dialog.resize(600,740);
 auto *dialogLayout=new QVBoxLayout(&dialog);auto *scroll=new QScrollArea(&dialog);scroll->setObjectName(QStringLiteral("equalizerSettingsScroll"));scroll->setWidgetResizable(true);scroll->setFrameShape(QFrame::NoFrame);auto *content=new QWidget(scroll);auto *layout=new QVBoxLayout(content);scroll->setWidget(content);dialogLayout->addWidget(scroll);auto *bypass=new QCheckBox(tr("Bypass"),content);bypass->setChecked(!QSettings().value("audio/equalizerEnabled",false).toBool());layout->addWidget(bypass);

 auto *preampRow=new QHBoxLayout;auto *preampName=new QLabel(tr("Preamp"),&dialog);preampName->setMinimumWidth(62);
 auto *preampSlider=new QSlider(Qt::Horizontal,&dialog);preampSlider->setRange(-20,20);preampSlider->setValue(QSettings().value(QStringLiteral("audio/eqPreamp"),0).toInt());
 auto *preampValue=new QLabel(QStringLiteral("%1 dB").arg(preampSlider->value()),&dialog);preampValue->setMinimumWidth(52);
 m_media->setEqualizerPreamp(static_cast<float>(preampSlider->value()));
 connect(preampSlider,&QSlider::valueChanged,&dialog,[this,preampValue](int value){preampValue->setText(QStringLiteral("%1 dB").arg(value));m_media->setEqualizerPreamp(static_cast<float>(value));QSettings().setValue(QStringLiteral("audio/eqPreamp"),value);});
 preampRow->addWidget(preampName);preampRow->addWidget(preampSlider,1);preampRow->addWidget(preampValue);layout->addLayout(preampRow);

 const int count=m_media->equalizerBandCount();QVector<int> initialBands(count,0);
 if(count==20){
  QSettings settings;
  if(!settings.contains(QStringLiteral("audio/eq/19"))){
   const int anchors[10]={2,4,6,7,8,10,12,16,17,18};
   QVector<float> legacy(10,0.0f);
   for(int i=0;i<10;++i)legacy[i]=qBound(-20,settings.value(QString("audio/eq/%1").arg(i),0).toInt(),20);
   for(int i=0;i<20;++i){
    int upper=0;while(upper<9&&anchors[upper]<i)++upper;
    float value=legacy.first();
    if(upper>0){
     const int left=upper-1;
     const float position=static_cast<float>(i-anchors[left])/qMax(1,anchors[upper]-anchors[left]);
     value=legacy[left]+(legacy[upper]-legacy[left])*position;
    }else if(i>anchors[9])value=legacy.last();
    initialBands[i]=qBound(-20,qRound(value),20);
   }
   for(int i=0;i<20;++i)settings.setValue(QString("audio/eq/%1").arg(i),initialBands[i]);
  }else{
   for(int i=0;i<20;++i)initialBands[i]=qBound(-20,settings.value(QString("audio/eq/%1").arg(i),0).toInt(),20);
  }
 }else{
  for(int i=0;i<count;++i)initialBands[i]=qBound(-20,QSettings().value(QString("audio/eq/%1").arg(i),0).toInt(),20);
 }
 auto *curve=new EqualizerCurveWidget(&dialog);curve->setObjectName(QStringLiteral("equalizerResponseCurve"));curve->setBandValues(initialBands);layout->addWidget(curve);
 QVector<QSlider*> sliders;
 for(int i=0;i<count;++i){
  auto *row=new QHBoxLayout;auto *name=new QLabel(m_media->equalizerBandName(i),&dialog);name->setMinimumWidth(62);
  auto *slider=new QSlider(Qt::Horizontal,&dialog);slider->setRange(-20,20);slider->setValue(initialBands.value(i,0));
  auto *value=new QLabel(QString("%1 dB").arg(slider->value()),&dialog);value->setMinimumWidth(52);
  m_media->setEqualizerBand(i,static_cast<float>(slider->value()));
  connect(slider,&QSlider::valueChanged,&dialog,[this,i,value,curve](int v){value->setText(QString("%1 dB").arg(v));curve->setBandValue(i,v);m_media->setEqualizerBand(i,static_cast<float>(v));QSettings().setValue(QString("audio/eq/%1").arg(i),v);});
  row->addWidget(name);row->addWidget(slider,1);row->addWidget(value);layout->addLayout(row);sliders.append(slider);
 }
 curve->setEditCallback([sliders](int index,int value){if(index>=0&&index<sliders.size())sliders.at(index)->setValue(value);});
 m_media->setEqualizerEnabled(!bypass->isChecked());connect(bypass,&QCheckBox::toggled,&dialog,[this](bool on){m_media->setEqualizerEnabled(!on);QSettings().setValue("audio/equalizerEnabled",!on);});

 QJsonObject customPresets;
 const QByteArray savedPresetsData=QSettings().value(QStringLiteral("audio/customEqPresets")).toByteArray();
 if(!savedPresetsData.isEmpty()&&savedPresetsData.size()<=128*1024){QJsonParseError parseError;const QJsonDocument document=QJsonDocument::fromJson(savedPresetsData,&parseError);if(parseError.error==QJsonParseError::NoError&&document.isObject())customPresets=document.object();}
 auto *presetRow=new QHBoxLayout;auto *presetLabel=new QLabel(tr("Saved custom presets"),&dialog);auto *presetBox=new QComboBox(&dialog);presetBox->addItem(tr("Select a preset…"),QString());presetRow->addWidget(presetLabel);presetRow->addWidget(presetBox,1);layout->addLayout(presetRow);
 auto refreshPresets=[&](){const QString previous=presetBox->currentData().toString();QSignalBlocker blocker(presetBox);presetBox->clear();presetBox->addItem(tr("Select a preset…"),QString());for(const QString &name:customPresets.keys())presetBox->addItem(name,name);const int index=presetBox->findData(previous);presetBox->setCurrentIndex(index>=0?index:0);};
 refreshPresets();
 connect(presetBox,qOverload<int>(&QComboBox::activated),&dialog,[presetBox,&customPresets,&sliders,preampSlider,bypass](int index){
  const QString name=presetBox->itemData(index).toString();if(name.isEmpty())return;const QJsonValue saved=customPresets.value(name);
  QJsonArray bands;int preamp=0;
  if(saved.isArray())bands=saved.toArray();
  else if(saved.isObject()){const QJsonObject preset=saved.toObject();if(!preset.value(QStringLiteral("bands")).isArray()||!preset.value(QStringLiteral("preamp")).isDouble())return;bands=preset.value(QStringLiteral("bands")).toArray();preamp=preset.value(QStringLiteral("preamp")).toInt();}
  else return;
  if(preamp < -20||preamp > 20)return;
  for(const QJsonValue &band:bands)if(!band.isDouble()||band.toInt() < -20||band.toInt() > 20)return;
  if(bands.size()==10&&sliders.size()==20){
   const int anchors[10]={2,4,6,7,8,10,12,16,17,18};
   QJsonArray expanded;
   for(int i=0;i<20;++i){
    int upper=0;while(upper<9&&anchors[upper]<i)++upper;
    float value=bands.first().toInt();
    if(upper>0){
     const int left=upper-1;
     const float position=static_cast<float>(i-anchors[left])/qMax(1,anchors[upper]-anchors[left]);
     value=bands.at(left).toInt()+(bands.at(upper).toInt()-bands.at(left).toInt())*position;
    }else if(i>anchors[9])value=bands.last().toInt();
    expanded.append(qRound(value));
   }
   bands=expanded;
  }
  if(bands.size()!=sliders.size())return;
  preampSlider->setValue(preamp);bypass->setChecked(false);
  for(int i=0;i<sliders.size();++i)sliders.at(i)->setValue(bands.at(i).toInt());
  QSettings().setValue(QStringLiteral("audio/defaultPreset"),QStringLiteral("Custom"));
 });
 auto *buttons=new QHBoxLayout;auto *liveWaveTest=new QPushButton(tr("Live Wave Test"),&dialog);liveWaveTest->setToolTip(tr("Play a short 20-frequency sweep alongside the current track through the libVLC equalizer. Click again to stop; the current track continues."));connect(liveWaveTest,&QPushButton::clicked,this,&MainWindow::playEqualizerTestSignal);buttons->addWidget(liveWaveTest);auto *reset=new QPushButton(tr("Reset flat"),&dialog);auto *savePreset=new QPushButton(tr("Save preset"),&dialog);auto *deletePreset=new QPushButton(tr("Delete preset"),&dialog);
 connect(reset,&QPushButton::clicked,&dialog,[this,&sliders,preampSlider]{m_media->resetEqualizer();preampSlider->setValue(0);QSettings().setValue(QStringLiteral("audio/eqPreamp"),0);for(int i=0;i<sliders.size();++i){sliders[i]->setValue(0);QSettings().setValue(QString("audio/eq/%1").arg(i),0);}QSettings().setValue(QStringLiteral("audio/defaultPreset"),QStringLiteral("Custom"));});
 connect(savePreset,&QPushButton::clicked,&dialog,[&dialog,&customPresets,&sliders,presetBox,preampSlider,&refreshPresets]{
  bool ok=false;const QString name=QInputDialog::getText(&dialog,tr("Save EQ preset"),tr("Preset name:"),QLineEdit::Normal,QString(),&ok).trimmed();if(!ok||name.isEmpty())return;
  bool invalidName=name.size()>48;for(const QChar character:name)if(character.category() == QChar::Other_Control||character==QLatin1Char('/')||character==QLatin1Char('\\'))invalidName=true;if(invalidName){QMessageBox::warning(&dialog,tr("Save EQ preset"),tr("Use a name up to 48 characters without control characters or path separators."));return;}
  if(customPresets.contains(name)&&QMessageBox::question(&dialog,tr("Overwrite preset"),tr("A preset with this name already exists. Replace it?"))!=QMessageBox::Yes)return;
  if(!customPresets.contains(name)&&customPresets.size()>=32){QMessageBox::warning(&dialog,tr("Save EQ preset"),tr("A maximum of 32 custom presets is supported."));return;}
  QJsonArray bands;for(QSlider *slider:sliders)bands.append(slider->value());customPresets.insert(name,QJsonObject{{QStringLiteral("bands"),bands},{QStringLiteral("preamp"),preampSlider->value()}});QSettings().setValue(QStringLiteral("audio/customEqPresets"),QJsonDocument(customPresets).toJson(QJsonDocument::Compact));QSettings().setValue(QStringLiteral("audio/defaultPreset"),QStringLiteral("Custom"));refreshPresets();const int index=presetBox->findData(name);if(index>=0)presetBox->setCurrentIndex(index);
 });
 connect(deletePreset,&QPushButton::clicked,&dialog,[&dialog,&customPresets,presetBox,&refreshPresets]{
  const QString name=presetBox->currentData().toString();if(name.isEmpty())return;if(QMessageBox::question(&dialog,tr("Delete EQ preset"),tr("Delete the custom preset “%1”?").arg(name))!=QMessageBox::Yes)return;
  customPresets.remove(name);QSettings().setValue(QStringLiteral("audio/customEqPresets"),QJsonDocument(customPresets).toJson(QJsonDocument::Compact));refreshPresets();
 });
 buttons->addWidget(reset);buttons->addWidget(savePreset);buttons->addWidget(deletePreset);buttons->addStretch();auto *close=new QPushButton(tr("Close"),&dialog);connect(close,&QPushButton::clicked,&dialog,&QDialog::accept);buttons->addWidget(close);layout->addLayout(buttons);
 dialog.exec();
}
void MainWindow::findOnlineLyrics(){
 if(!m_network||!m_lyricsLabel)return;
 if(m_currentMediaLocation.trimmed().isEmpty()){QMessageBox::information(this,tr("Find online lyrics"),tr("Start playing a track before searching for its lyrics."));return;}
 const QString mediaLocation=m_currentMediaLocation;
 QUrl mediaUrl(mediaLocation);
 QString defaultQuery=mediaUrl.isLocalFile()
     ?QFileInfo(mediaUrl.toLocalFile()).completeBaseName()
     :QFileInfo(mediaUrl.path()).completeBaseName();
 if(defaultQuery.isEmpty())defaultQuery=mediaLocation.left(240);

 QDialog dialog(this);
 dialog.setWindowTitle(tr("Find online lyrics"));
 dialog.resize(650,460);
 auto *layout=new QVBoxLayout(&dialog);
 auto *queryRow=new QHBoxLayout;
 auto *query=new QLineEdit(defaultQuery,&dialog);
 query->setClearButtonEnabled(true);
 query->setPlaceholderText(tr("Song title, artist or album"));
 auto *searchButton=new QPushButton(tr("Search"),&dialog);
 queryRow->addWidget(query,1);queryRow->addWidget(searchButton);
 layout->addLayout(queryRow);
 auto *results=new QListWidget(&dialog);
 results->setAlternatingRowColors(true);
 layout->addWidget(results,1);
 auto *status=new QLabel(tr("Search LRCLIB for synchronized or plain-text lyrics."),&dialog);
 status->setWordWrap(true);
 layout->addWidget(status);
 auto *actions=new QHBoxLayout;
 auto *fetchButton=new QPushButton(tr("Load selected lyrics"),&dialog);
 fetchButton->setEnabled(false);
 auto *closeButton=new QPushButton(tr("Close"),&dialog);
 actions->addStretch();actions->addWidget(fetchButton);actions->addWidget(closeButton);
 layout->addLayout(actions);

 QPointer<QNetworkReply> activeReply;
 const auto makeRequest=[](const QUrl &url){return OnlineLyricsClient::makeRequest(url);};
  const auto startSearch=[this,&dialog,query,searchButton,fetchButton,results,status,&activeReply,makeRequest](){
  const QString term=query->text().trimmed();
  if(term.isEmpty()){status->setText(tr("Enter a song title or artist first."));return;}
  if(activeReply){activeReply->abort();activeReply->deleteLater();activeReply=nullptr;}
  results->clear();fetchButton->setEnabled(false);
  searchButton->setEnabled(false);status->setText(tr("Searching LRCLIB…"));
  QNetworkReply *reply=m_network->get(makeRequest(OnlineLyricsClient::searchUrl(term)));
  activeReply=reply;
  connect(reply,&QNetworkReply::downloadProgress,reply,[reply](qint64 received,qint64 total){
   if(received>2*1024*1024||total>2*1024*1024){reply->setProperty("lyricsTooLarge",true);reply->abort();}
  });
  connect(reply,&QNetworkReply::finished,&dialog,[reply,&activeReply,results,status,searchButton](){
   if(activeReply!=reply){reply->deleteLater();return;}
   activeReply=nullptr;searchButton->setEnabled(true);
   const int httpStatus=reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
   const QString contentType=reply->header(QNetworkRequest::ContentTypeHeader).toString();
   const bool tooLarge=reply->property("lyricsTooLarge").toBool();
    const bool trustedOrigin=OnlineLyricsClient::isTrustedResponseUrl(reply->url());
   const QByteArray body=reply->read(2*1024*1024+1);
   const QString networkError=reply->errorString();
   const QString retryAfter=QString::fromLatin1(reply->rawHeader("Retry-After"));
   reply->deleteLater();
   if(!trustedOrigin){status->setText(QObject::tr("Lyrics search response came from an untrusted host. No data was loaded."));return;}
    if(tooLarge||body.size()>2*1024*1024){status->setText(QObject::tr("The search response exceeded the 2 MB safety limit."));return;}
   if(httpStatus==429||httpStatus==503){status->setText(QObject::tr("LRCLIB is rate-limiting or temporarily busy. Retry after %1 second(s).").arg(retryAfter.isEmpty()?QStringLiteral("a short wait"):retryAfter));return;}
   if(httpStatus!=200||!contentType.contains(QStringLiteral("json"),Qt::CaseInsensitive)){
    status->setText(QObject::tr("Lyrics search failed (HTTP %1): %2").arg(httpStatus).arg(networkError));return;
   }
   QString parseError;
   const auto matches=OnlineLyricsClient::parseSearchResults(body,&parseError);
   if(!parseError.isEmpty()){status->setText(parseError);return;}
   for(const auto &match:matches){
    QString label=QStringLiteral("%1 — %2").arg(match.trackName,match.artistName);
    if(!match.albumName.isEmpty())label+=QStringLiteral("  ·  ")+match.albumName;
    auto *item=new QListWidgetItem(label,results);
    item->setData(Qt::UserRole,QVariant::fromValue<qlonglong>(match.id));
   }
   status->setText(matches.isEmpty()?QObject::tr("No lyrics records found. Try a different title or artist.")
                                     :QObject::tr("%1 result(s). Select the correct recording, then load its lyrics.").arg(matches.size()));
  });
 };
 connect(searchButton,&QPushButton::clicked,&dialog,startSearch);
 connect(query,&QLineEdit::returnPressed,&dialog,startSearch);
 connect(results,&QListWidget::itemSelectionChanged,&dialog,[results,fetchButton](){fetchButton->setEnabled(results->currentItem()!=nullptr);});
 connect(fetchButton,&QPushButton::clicked,&dialog,[this,&dialog,mediaLocation,results,status,fetchButton,&activeReply,makeRequest](){
  if(!results->currentItem())return;
  const qint64 id=results->currentItem()->data(Qt::UserRole).toLongLong();
  const QUrl url=OnlineLyricsClient::lyricsUrl(id);
  if(!url.isValid()){status->setText(tr("The selected result has an invalid ID."));return;}
  if(activeReply){activeReply->abort();activeReply->deleteLater();activeReply=nullptr;}
  fetchButton->setEnabled(false);status->setText(tr("Fetching lyrics…"));
  QNetworkReply *reply=m_network->get(makeRequest(url));
  activeReply=reply;
  connect(reply,&QNetworkReply::downloadProgress,reply,[reply](qint64 received,qint64 total){
   if(received>2*1024*1024||total>2*1024*1024){reply->setProperty("lyricsTooLarge",true);reply->abort();}
  });
  connect(reply,&QNetworkReply::finished,&dialog,[this,&dialog,mediaLocation,reply,&activeReply,status,fetchButton](){
   if(activeReply!=reply){reply->deleteLater();return;}
   activeReply=nullptr;fetchButton->setEnabled(true);
   const int httpStatus=reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
   const QString contentType=reply->header(QNetworkRequest::ContentTypeHeader).toString();
   const bool tooLarge=reply->property("lyricsTooLarge").toBool();
    const bool trustedOrigin=OnlineLyricsClient::isTrustedResponseUrl(reply->url());
   const QByteArray body=reply->read(2*1024*1024+1);
   const QString networkError=reply->errorString();
   const QString retryAfter=QString::fromLatin1(reply->rawHeader("Retry-After"));
   reply->deleteLater();
   if(!trustedOrigin){status->setText(tr("Lyrics response came from an untrusted host. No lyrics were loaded."));return;}
    if(tooLarge||body.size()>2*1024*1024){status->setText(tr("The lyrics response exceeded the 2 MB safety limit."));return;}
   if(httpStatus==429||httpStatus==503){status->setText(tr("LRCLIB is rate-limiting or temporarily busy. Retry after %1 second(s).").arg(retryAfter.isEmpty()?QStringLiteral("a short wait"):retryAfter));return;}
   if(httpStatus!=200||!contentType.contains(QStringLiteral("json"),Qt::CaseInsensitive)){
    status->setText(tr("Could not fetch lyrics (HTTP %1): %2").arg(httpStatus).arg(networkError));return;
   }
   if(m_currentMediaLocation!=mediaLocation){
    status->setText(tr("The current track changed while lyrics were loading. Search again for the new track."));
    return;
   }
   QString lyrics,format,parseError;
   if(!OnlineLyricsClient::parseLyricsRecord(body,&lyrics,&format,&parseError)){
    status->setText(parseError);return;
   }
   m_lyricsLabel->setTextFormat(Qt::PlainText);
   m_lyricsLines.clear();
   if(format==QStringLiteral("lrc")){
    m_lyricsLines=LyricsParser::parseTimedLyrics(lyrics,QStringLiteral("lrc"));
    if(!m_lyricsLines.isEmpty())refreshSynchronizedLyrics();
    else m_lyricsLabel->setText(lyrics);
   }else{
    m_lyricsLabel->setText(lyrics);
   }
   m_status->setText(tr("Online lyrics loaded from LRCLIB."));
   status->setText(tr("Lyrics loaded. Close this window to return to Now Playing."));
   dialog.accept();
  });
 });
 connect(closeButton,&QPushButton::clicked,&dialog,&QDialog::reject);
 QObject::connect(&dialog,&QDialog::rejected,&dialog,[&activeReply](){
  if(activeReply){activeReply->abort();activeReply=nullptr;}
 });
 dialog.exec();
 if(activeReply){activeReply->abort();activeReply=nullptr;}
}

void MainWindow::chooseLyricsFile(){
 const QString path=QFileDialog::getOpenFileName(this,tr("Load lyrics"),QDir::homePath(),
     tr("Lyrics (*.lrc *.srt *.vtt *.txt);;LRC (*.lrc);;SubRip (*.srt);;WebVTT (*.vtt);;Text lyrics (*.txt);;All files (*)"));
 if(!path.isEmpty())loadLyricsFile(path);
}
void MainWindow::loadLyricsFile(const QString &path){
 m_lyricsLines.clear();
 if(!m_lyricsLabel)return;
 m_lyricsLabel->setTextFormat(Qt::PlainText);
 const QFileInfo info(path);
 if(!info.exists()||!info.isFile()){m_lyricsLabel->setText(tr("Selected lyrics file is not available."));return;}
 if(info.size()>2*1024*1024){m_lyricsLabel->setText(tr("Lyrics file exceeds the 2 MB safety limit."));return;}
 QFile lyrics(path);
 if(!lyrics.open(QIODevice::ReadOnly|QIODevice::Text)){m_lyricsLabel->setText(tr("Could not read the selected lyrics file."));return;}
 const QByteArray bytes=lyrics.read(2*1024*1024+1);
 lyrics.close();
 if(bytes.size()>2*1024*1024){m_lyricsLabel->setText(tr("Lyrics file exceeds the 2 MB safety limit."));return;}
 QString content=QString::fromUtf8(bytes);
 if(!content.isEmpty()&&content.front()==QChar::ByteOrderMark)content.remove(0,1);
 m_lyricsLines=LyricsParser::parseTimedLyrics(content,info.suffix());
 if(!m_lyricsLines.isEmpty())refreshSynchronizedLyrics();
 else if(info.suffix().compare(QStringLiteral("txt"),Qt::CaseInsensitive)==0){
  const QString plainText=content.trimmed();
  m_lyricsLabel->setText(plainText.isEmpty()?tr("The selected lyrics file is empty."):plainText);
 }else m_lyricsLabel->setText(tr("No timestamped lyrics found in %1.").arg(info.fileName()));
}
void MainWindow::loadNowPlayingMetadata(const QString &location){
 m_lyricsLines.clear();if(m_lyricsLabel)m_lyricsLabel->setText(tr("Lyrics will appear here when a matching .lrc file is found."));
 if(m_artworkLabel){m_artworkLabel->setPixmap(QPixmap());m_artworkLabel->setText(tr("Artwork"));}if(m_bottomArtwork){m_bottomArtwork->setPixmap(QPixmap());m_bottomArtwork->setText(QStringLiteral("♫"));}
 const QFileInfo mediaInfo(location);if(!mediaInfo.exists()||!mediaInfo.isFile())return;
 const QString directory=mediaInfo.absolutePath(),base=mediaInfo.completeBaseName();
 QStringList artworkCandidates{directory+QLatin1Char('/')+base+QStringLiteral(".jpg"),directory+QLatin1Char('/')+base+QStringLiteral(".jpeg"),directory+QLatin1Char('/')+base+QStringLiteral(".png"),directory+QLatin1Char('/')+base+QStringLiteral(".webp"),directory+QStringLiteral("/cover.jpg"),directory+QStringLiteral("/cover.jpeg"),directory+QStringLiteral("/cover.png"),directory+QStringLiteral("/cover.webp"),directory+QStringLiteral("/folder.jpg"),directory+QStringLiteral("/folder.jpeg"),directory+QStringLiteral("/folder.png"),directory+QStringLiteral("/folder.webp"),directory+QStringLiteral("/front.jpg"),directory+QStringLiteral("/front.jpeg"),directory+QStringLiteral("/front.png"),directory+QStringLiteral("/front.webp")};
 bool sidecarArtworkLoaded=false;
 for(const QString &candidate:artworkCandidates){
  QFileInfo info(candidate);
  if(!info.exists()||!info.isFile()||info.size()<=0||info.size()>8*1024*1024)continue;
  QFile imageFile(candidate);
  if(!imageFile.open(QIODevice::ReadOnly))continue;
  const QIcon icon=boundedImageIcon(&imageFile,m_artworkLabel?m_artworkLabel->size():QSize(88,88));
  if(!icon.isNull()&&m_artworkLabel){m_artworkLabel->setPixmap(icon.pixmap(m_artworkLabel->size()));if(m_bottomArtwork)m_bottomArtwork->setPixmap(icon.pixmap(m_bottomArtwork->size()));sidecarArtworkLoaded=true;break;}
 }
 if(!sidecarArtworkLoaded){
  loadEmbeddedArtwork(location,3);
  if(QSettings().value(QStringLiteral("music/onlineAlbumArt"),false).toBool()){
   QTimer::singleShot(3800,this,[this,location]{
    if(m_currentMediaLocation==location&&m_artworkLabel&&!m_artworkLabel->text().isEmpty()
       &&QSettings().value(QStringLiteral("music/onlineAlbumArt"),false).toBool())
     lookupOnlineAlbumArtwork(location);
   });
  }
 }
 const QStringList lyricExtensions{QStringLiteral("lrc"),QStringLiteral("srt"),QStringLiteral("vtt"),QStringLiteral("txt")};
 for(const QString &extension:lyricExtensions){const QString lyricsPath=directory+QLatin1Char('/')+base+QLatin1Char('.')+extension;if(QFileInfo::exists(lyricsPath)){loadLyricsFile(lyricsPath);break;}}
}

void MainWindow::lookupOnlineAlbumArtwork(const QString &location){
 if(!m_network||!m_artworkLabel||m_currentMediaLocation!=location
    ||!QSettings().value(QStringLiteral("music/onlineAlbumArt"),false).toBool()
    ||m_onlineArtworkAttemptedLocation==location)
  return;
 const QFileInfo mediaInfo(location);
 if(!mediaInfo.exists()||!mediaInfo.isFile()
    ||!MediaLibraryQuery::matchesMediaType(location,QStringLiteral("audio")))
  return;
 m_onlineArtworkAttemptedLocation=location;

 MediaTagReader::Tags tags;
 MediaTagReader::readLocalFile(mediaInfo.absoluteFilePath(),&tags);
 QString title=tags.title.trimmed();
 if(title.isEmpty())title=mediaInfo.completeBaseName().trimmed();
 if(title.isEmpty())return;
 QString term=title;
 if(!tags.artist.trimmed().isEmpty())term=tags.artist.trimmed()+QStringLiteral(" ")+title;

 QUrl searchUrl(QStringLiteral("https://itunes.apple.com/search"));
 QUrlQuery query;
 query.addQueryItem(QStringLiteral("entity"),QStringLiteral("song"));
 query.addQueryItem(QStringLiteral("limit"),QStringLiteral("5"));
 query.addQueryItem(QStringLiteral("term"),term.left(240));
 searchUrl.setQuery(query);
 QNetworkRequest request(searchUrl);
 request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,QNetworkRequest::ManualRedirectPolicy);
 request.setTransferTimeout(10000);
 request.setHeader(QNetworkRequest::UserAgentHeader,QStringLiteral("InfinityPlayer/1.0"));
 QNetworkReply *searchReply=m_network->get(request);
 connect(searchReply,&QNetworkReply::downloadProgress,searchReply,[searchReply](qint64 received,qint64 total){
  if(received>512*1024||total>512*1024){searchReply->setProperty("artTooLarge",true);searchReply->abort();}
 });
 connect(searchReply,&QNetworkReply::finished,this,[this,searchReply,location,expectedTitle=title,expectedArtist=tags.artist.trimmed()]{
  const int status=searchReply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
  const QString contentType=searchReply->header(QNetworkRequest::ContentTypeHeader).toString();
  const bool tooLarge=searchReply->property("artTooLarge").toBool();
  const bool safeOrigin=searchReply->url().scheme()==QStringLiteral("https")
      &&searchReply->url().host().compare(QStringLiteral("itunes.apple.com"),Qt::CaseInsensitive)==0
      &&searchReply->attribute(QNetworkRequest::RedirectionTargetAttribute).toUrl().isEmpty();
  const QByteArray body=searchReply->read(512*1024+1);
  searchReply->deleteLater();
  if(m_currentMediaLocation!=location||!m_artworkLabel
     ||!QSettings().value(QStringLiteral("music/onlineAlbumArt"),false).toBool()
     ||!safeOrigin||tooLarge||body.size()>512*1024||status!=200
     ||!contentType.contains(QStringLiteral("json"),Qt::CaseInsensitive))
   return;
  QJsonParseError parseError;
  const QJsonDocument document=QJsonDocument::fromJson(body,&parseError);
  if(parseError.error!=QJsonParseError::NoError||!document.isObject())return;
  const QJsonArray results=document.object().value(QStringLiteral("results")).toArray();
  QString artwork;
  for(const QJsonValue &value:results){
   if(!value.isObject())continue;
   const QJsonObject candidate=value.toObject();
   const QString resultTitle=candidate.value(QStringLiteral("trackName")).toString().simplified();
   const QString resultArtist=candidate.value(QStringLiteral("artistName")).toString().simplified();
   const bool titleMatches=!resultTitle.isEmpty()
       &&(resultTitle.compare(expectedTitle,Qt::CaseInsensitive)==0
          ||resultTitle.contains(expectedTitle,Qt::CaseInsensitive)
          ||expectedTitle.contains(resultTitle,Qt::CaseInsensitive));
   const bool artistMatches=expectedArtist.isEmpty()
       ||(!resultArtist.isEmpty()
          &&(resultArtist.compare(expectedArtist,Qt::CaseInsensitive)==0
             ||resultArtist.contains(expectedArtist,Qt::CaseInsensitive)
             ||expectedArtist.contains(resultArtist,Qt::CaseInsensitive)));
   if(titleMatches&&artistMatches){
    artwork=candidate.value(QStringLiteral("artworkUrl100")).toString();
    if(!artwork.isEmpty())break;
   }
  }
  if(artwork.isEmpty())return;
  artwork.replace(QStringLiteral("100x100"),QStringLiteral("300x300"));
  const QUrl imageUrl(artwork);
  const QString host=imageUrl.host().toLower();
  if(!imageUrl.isValid()||imageUrl.scheme()!=QStringLiteral("https")
     ||!imageUrl.userInfo().isEmpty()
     ||(imageUrl.port()!=-1&&imageUrl.port()!=443)
     ||!imageUrl.fragment().isEmpty()
     ||!(host==QStringLiteral("mzstatic.com")||host.endsWith(QStringLiteral(".mzstatic.com"))))
   return;

  QNetworkRequest imageRequest(imageUrl);
  imageRequest.setAttribute(QNetworkRequest::RedirectPolicyAttribute,QNetworkRequest::ManualRedirectPolicy);
  imageRequest.setTransferTimeout(10000);
  imageRequest.setHeader(QNetworkRequest::UserAgentHeader,QStringLiteral("InfinityPlayer/1.0"));
  QNetworkReply *imageReply=m_network->get(imageRequest);
  connect(imageReply,&QNetworkReply::downloadProgress,imageReply,[imageReply](qint64 received,qint64 total){
   if(received>2*1024*1024||total>2*1024*1024){imageReply->setProperty("artTooLarge",true);imageReply->abort();}
  });
  connect(imageReply,&QNetworkReply::finished,this,[this,imageReply,location]{
   const int imageStatus=imageReply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
   const QString imageType=imageReply->header(QNetworkRequest::ContentTypeHeader).toString();
   const bool imageTooLarge=imageReply->property("artTooLarge").toBool();
   const QUrl finalUrl=imageReply->url();
   const QString finalHost=finalUrl.host().toLower();
   const bool trustedImage=finalUrl.scheme()==QStringLiteral("https")
       &&(finalHost==QStringLiteral("mzstatic.com")||finalHost.endsWith(QStringLiteral(".mzstatic.com")))
       &&finalUrl.userInfo().isEmpty()
       &&(finalUrl.port()==-1||finalUrl.port()==443)
       &&finalUrl.fragment().isEmpty()
       &&imageReply->attribute(QNetworkRequest::RedirectionTargetAttribute).toUrl().isEmpty();
   const QByteArray bytes=imageReply->read(2*1024*1024+1);
   imageReply->deleteLater();
   if(m_currentMediaLocation!=location||!m_artworkLabel
      ||!QSettings().value(QStringLiteral("music/onlineAlbumArt"),false).toBool()
      ||!trustedImage||imageTooLarge||bytes.isEmpty()||bytes.size()>2*1024*1024
      ||imageStatus!=200||!imageType.startsWith(QStringLiteral("image/"),Qt::CaseInsensitive))
    return;
   QBuffer buffer;
   buffer.setData(bytes);
   if(!buffer.open(QIODevice::ReadOnly))return;
   const QIcon icon=boundedImageIcon(&buffer,m_artworkLabel->size());
   if(!icon.isNull()&&m_currentMediaLocation==location){
    m_artworkLabel->setPixmap(icon.pixmap(m_artworkLabel->size()));
    if(m_bottomArtwork)m_bottomArtwork->setPixmap(icon.pixmap(m_bottomArtwork->size()));
    m_artworkLabel->setToolTip(tr("Album artwork supplied by the iTunes catalog."));
   }
  });
 });
}

void MainWindow::loadEmbeddedArtwork(const QString &location,int attemptsRemaining){
 if(!m_artworkLabel||!m_media||m_currentMediaLocation!=location||attemptsRemaining<0)return;
 const QString artworkUrl=m_media->embeddedArtworkUrl();
 if(!artworkUrl.isEmpty()){
  const QUrl parsed(artworkUrl);
  QString localPath;
  if(parsed.isLocalFile())localPath=parsed.toLocalFile();
  else if(parsed.scheme().isEmpty())localPath=artworkUrl;
  // Do not fetch remote artwork or trust arbitrary local paths from media metadata.
  // Only read cache files whose canonical paths remain inside VLC's known art cache roots.
  const QString dataRoot=QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
  const QString cacheRoot=QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation);
  QStringList allowedArtworkRoots;
  if(!dataRoot.isEmpty())allowedArtworkRoots.append(QDir(dataRoot).filePath(QStringLiteral("vlc/art")));
  if(!cacheRoot.isEmpty())allowedArtworkRoots.append(QDir(cacheRoot).filePath(QStringLiteral("vlc/art")));
  if(!localPath.isEmpty()&&ProfileAssetStore::isWithinAllowedDirectories(localPath,allowedArtworkRoots)){
   const QFileInfo info(localPath);
   if(info.size()>0&&info.size()<=8*1024*1024){
    QFile imageFile(localPath);
    if(imageFile.open(QIODevice::ReadOnly)){
     const QIcon icon=boundedImageIcon(&imageFile,m_artworkLabel->size());
     if(!icon.isNull()&&m_currentMediaLocation==location){m_artworkLabel->setPixmap(icon.pixmap(m_artworkLabel->size()));if(m_bottomArtwork)m_bottomArtwork->setPixmap(icon.pixmap(m_bottomArtwork->size()));}
    }
   }
  }
  return;
 }
 if(attemptsRemaining>0){
  QTimer::singleShot(1200,this,[this,location,attemptsRemaining]{loadEmbeddedArtwork(location,attemptsRemaining-1);});
 }
}

void MainWindow::refreshSynchronizedLyrics(){
 if(!m_lyricsLabel||m_lyricsLines.isEmpty())return;
 const qint64 position=m_media?m_media->currentTime():0;
 const auto next=std::upper_bound(m_lyricsLines.cbegin(),m_lyricsLines.cend(),position,
  [](qint64 time,const QPair<qint64,QString> &cue){return time<cue.first;});
 const int current=static_cast<int>(next-m_lyricsLines.cbegin())-1;
 const QColor active=m_lyricsLabel->palette().color(QPalette::Text);
 const QColor muted=m_lyricsLabel->palette().color(QPalette::Mid);
 const QString activeLine=(current>=0?m_lyricsLines.at(current).second:m_lyricsLines.first().second).toHtmlEscaped();
 const QString nextLine=(current>=0&&current+1<m_lyricsLines.size())?m_lyricsLines.at(current+1).second.toHtmlEscaped():QString();
 const QString activeColour=active.name(QColor::HexRgb);
 const QString mutedColour=muted.name(QColor::HexRgb);
 QString html=QStringLiteral("<div style='font-size:19px;font-weight:850;color:%1;line-height:1.45;'>%2</div>").arg(current>=0?activeColour:mutedColour,activeLine);
 if(!nextLine.isEmpty())html+=QStringLiteral("<div style='font-size:14px;font-weight:600;color:%1;line-height:1.45;margin-top:5px;'>%2</div>").arg(mutedColour,nextLine);
 m_lyricsLabel->setText(html);
}
void MainWindow::showNowPlaying(){if(m_pages)m_pages->setCurrentIndex(0);if(m_navigation){for(int row=0;row<m_navigation->count();++row){if(m_navigation->item(row)->data(Qt::UserRole).toInt()==0){if(m_navigation->currentRow()!=row)m_navigation->setCurrentRow(row);break;}}}}
void MainWindow::resolveYouTubeUrl(const QString &url){
 const QString executable=QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("yt-dlp.exe"));
 if(!QFileInfo::exists(executable)){QMessageBox::warning(this,tr("YouTube playback"),tr("The YouTube stream helper is missing. Please use the complete packaged build, not a copied EXE by itself."));return;}
 if(m_ytdlpProcess){if(m_ytdlpProcess->state()!=QProcess::NotRunning)m_ytdlpProcess->kill();m_ytdlpProcess->deleteLater();m_ytdlpProcess=nullptr;}
 auto *process=new QProcess(this);m_ytdlpProcess=process;process->setProcessChannelMode(QProcess::SeparateChannels);QProcessEnvironment environment=QProcessEnvironment::systemEnvironment();const QString appDirectory=QCoreApplication::applicationDirPath();environment.insert(QStringLiteral("PATH"),appDirectory+QDir::listSeparator()+environment.value(QStringLiteral("PATH")));process->setProcessEnvironment(environment);process->setWorkingDirectory(appDirectory);
 connect(process,qOverload<int,QProcess::ExitStatus>(&QProcess::finished),this,[this,process,url](int exitCode,QProcess::ExitStatus status){
  const QString output=QString::fromUtf8(process->readAllStandardOutput()).trimmed();const QString errors=QString::fromUtf8(process->readAllStandardError()).trimmed();
  if(m_ytdlpProcess!=process){process->deleteLater();return;}m_ytdlpProcess=nullptr;process->deleteLater();
  if(status!=QProcess::NormalExit||exitCode!=0||output.isEmpty()){m_status->setText(tr("YouTube stream extraction failed."));QMessageBox::warning(this,tr("YouTube playback"),tr("Could not resolve this YouTube link. The video may be private, age-restricted, region-blocked, or require sign-in.\n\nDetails: %1").arg(errors.left(1800)));return;}
  const QStringList lines=output.split(QRegularExpression(QStringLiteral("[\\r\\n]+")),Qt::SkipEmptyParts);
  if(lines.isEmpty()||lines.size()>2){QMessageBox::warning(this,tr("YouTube playback"),tr("YouTube returned an unexpected number of stream URLs."));return;}
  const QString videoStream=lines.first().trimmed();const QUrl video(videoStream);
  if(!video.isValid()||(video.scheme()!=QStringLiteral("https")&&video.scheme()!=QStringLiteral("http"))){QMessageBox::warning(this,tr("YouTube playback"),tr("YouTube did not return a valid video stream URL."));return;}
  QString audioStream;
  if(lines.size()==2){audioStream=lines.at(1).trimmed();const QUrl audio(audioStream);if(!audio.isValid()||(audio.scheme()!=QStringLiteral("https")&&audio.scheme()!=QStringLiteral("http"))){QMessageBox::warning(this,tr("YouTube playback"),tr("YouTube returned an invalid separate audio stream URL."));return;}}
  m_pendingYouTubeUrl=url;m_pendingYouTubeAudioUrl=audioStream;openFile(videoStream);
  if(m_youtubeCaptionsEnabled&&m_currentMediaLocation==url)fetchYouTubeSubtitles(url);
 });
 connect(process,&QProcess::errorOccurred,this,[this,process](QProcess::ProcessError error){if(error==QProcess::FailedToStart&&m_ytdlpProcess==process){m_ytdlpProcess=nullptr;m_status->setText(tr("Could not start the YouTube stream helper."));QMessageBox::warning(this,tr("YouTube playback"),tr("The bundled yt-dlp helper could not be started."));process->deleteLater();}});
 const QString format=m_youtubeMaxHeight>0
  ?QStringLiteral("bestvideo[height<=%1][protocol^=http]+bestaudio[protocol^=http]/best[height<=%1][protocol^=http][vcodec!=none][acodec!=none]").arg(m_youtubeMaxHeight)
  :QStringLiteral("bestvideo[protocol^=http]+bestaudio[protocol^=http]/best[protocol^=http][vcodec!=none][acodec!=none]");
 m_status->setText(tr("Resolving YouTube video and audio streams…"));
 process->start(executable,QStringList{QStringLiteral("--no-warnings"),QStringLiteral("--js-runtimes"),QStringLiteral("deno"),QStringLiteral("--no-playlist"),QStringLiteral("--no-cache-dir"),QStringLiteral("--socket-timeout"),QStringLiteral("20"),QStringLiteral("--retries"),QStringLiteral("1"),QStringLiteral("--fragment-retries"),QStringLiteral("1"),QStringLiteral("--extractor-retries"),QStringLiteral("1"),QStringLiteral("--format"),format,QStringLiteral("--get-url"),url});
 // Do not leave the UI waiting indefinitely if an upstream extractor hangs.
 QTimer::singleShot(60000,process,[process]{if(process->state()!=QProcess::NotRunning)process->kill();});
}
void MainWindow::resolveYouTubePlaylist(const QString &url){
 const QString executable=QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("yt-dlp.exe"));
 if(!QFileInfo::exists(executable)){QMessageBox::warning(this,tr("YouTube playlist"),tr("The YouTube stream helper is missing from this package."));return;}
 if(m_ytdlpProcess){if(m_ytdlpProcess->state()!=QProcess::NotRunning)m_ytdlpProcess->kill();m_ytdlpProcess->deleteLater();m_ytdlpProcess=nullptr;}
 auto *process=new QProcess(this);m_ytdlpProcess=process;process->setProcessChannelMode(QProcess::SeparateChannels);QProcessEnvironment environment=QProcessEnvironment::systemEnvironment();const QString appDirectory=QCoreApplication::applicationDirPath();environment.insert(QStringLiteral("PATH"),appDirectory+QDir::listSeparator()+environment.value(QStringLiteral("PATH")));process->setProcessEnvironment(environment);process->setWorkingDirectory(appDirectory);
 connect(process,qOverload<int,QProcess::ExitStatus>(&QProcess::finished),this,[this,process,url](int exitCode,QProcess::ExitStatus status){
  const QByteArray output=process->readAllStandardOutput();const QString errors=QString::fromUtf8(process->readAllStandardError()).trimmed();
  if(m_ytdlpProcess!=process){process->deleteLater();return;}m_ytdlpProcess=nullptr;process->deleteLater();
  QJsonParseError parseError;const QJsonDocument doc=QJsonDocument::fromJson(output,&parseError);
  if(status!=QProcess::NormalExit||exitCode!=0||parseError.error!=QJsonParseError::NoError||!doc.isObject()){
   QMessageBox::warning(this,tr("YouTube playlist"),tr("Could not read this YouTube playlist. It may be private, unavailable or region-restricted.\n\nDetails: %1").arg(errors.left(1600)));return;
  }
  const QJsonArray entries=doc.object().value(QStringLiteral("entries")).toArray();
  QString playlistTitle=doc.object().value(QStringLiteral("title")).toString().trimmed();
  if(playlistTitle.isEmpty())playlistTitle=QStringLiteral("Playlist");
  QString safePlaylistTitle;
  for(const QChar character:playlistTitle){
   if(character.category()==QChar::Other_Control||character==QLatin1Char('/')||character==QLatin1Char('\\'))continue;
   safePlaylistTitle.append(character);
  }
  safePlaylistTitle=safePlaylistTitle.trimmed();
  if(safePlaylistTitle.isEmpty())safePlaylistTitle=QStringLiteral("Playlist");
  const QString playlistBaseName=QStringLiteral("YouTube - ")+safePlaylistTitle.left(54);
  QJsonArray savedEntries;int added=0;
  for(const QJsonValue &value:entries){
   if(!value.isObject()||savedEntries.size()>=500)continue;
   const QJsonObject entry=value.toObject();QString videoUrl=entry.value(QStringLiteral("webpage_url")).toString();
   const QString id=entry.value(QStringLiteral("id")).toString();
   if(videoUrl.isEmpty()&&!id.isEmpty())videoUrl=QStringLiteral("https://www.youtube.com/watch?v=")+id;
   if(videoUrl.isEmpty())continue;
   const QUrl video(videoUrl);
   const QString scheme=video.scheme().toLower();
   const QString host=video.host().toLower();
   if(!video.isValid()||(scheme!=QStringLiteral("http")&&scheme!=QStringLiteral("https"))||(host!=QStringLiteral("youtube.com")&&!host.endsWith(QStringLiteral(".youtube.com"))&&host!=QStringLiteral("youtu.be")&&!host.endsWith(QStringLiteral(".youtu.be"))))continue;
   const QString title=entry.value(QStringLiteral("title")).toString().left(2048);
   QJsonObject savedEntry;savedEntry.insert(QStringLiteral("url"),videoUrl);savedEntry.insert(QStringLiteral("title"),title);savedEntries.append(savedEntry);
   if(m_playlistPaths.size()>=500||m_playlistPaths.contains(videoUrl))continue;
   addPlaylistEntry(videoUrl,title);++added;
  }
  QString savedPlaylistName=playlistBaseName;
  const QStringList existingVideoPlaylists=m_library.savedPlaylistNames(true);
  auto playlistNameExists=[&existingVideoPlaylists](const QString &candidate){
   return std::any_of(existingVideoPlaylists.cbegin(),existingVideoPlaylists.cend(),[&candidate](const QString &existing){return existing.compare(candidate,Qt::CaseInsensitive)==0;});
  };
  for(int suffix=2;playlistNameExists(savedPlaylistName);++suffix){
   const QString tail=QStringLiteral(" (%1)").arg(suffix);
   savedPlaylistName=playlistBaseName.left(64-tail.size())+tail;
  }
  const bool saved=!savedEntries.isEmpty()&&m_library.saveNamedPlaylist(savedPlaylistName,true,savedEntries);
  savePlaylist();showNowPlaying();if(m_playlistDock)m_playlistDock->show();
  if(saved)m_status->setText(tr("%1 new queue item(s); saved %2 item(s) as “%3” in Saved Playlists > Video.").arg(added).arg(savedEntries.size()).arg(savedPlaylistName));
  else m_status->setText(tr("%1 YouTube queue item(s) imported; the named video playlist could not be saved.").arg(added));
 });
 connect(process,&QProcess::errorOccurred,this,[this,process](QProcess::ProcessError error){if(error==QProcess::FailedToStart&&m_ytdlpProcess==process){m_ytdlpProcess=nullptr;QMessageBox::warning(this,tr("YouTube playlist"),tr("The bundled yt-dlp helper could not be started."));process->deleteLater();}});
 m_status->setText(tr("Loading YouTube playlist…"));process->start(executable,QStringList{QStringLiteral("--no-warnings"),QStringLiteral("--js-runtimes"),QStringLiteral("deno"),QStringLiteral("--flat-playlist"),QStringLiteral("--playlist-end"),QStringLiteral("500"),QStringLiteral("--dump-single-json"),QStringLiteral("--no-cache-dir"),QStringLiteral("--socket-timeout"),QStringLiteral("20"),QStringLiteral("--retries"),QStringLiteral("1"),QStringLiteral("--fragment-retries"),QStringLiteral("1"),QStringLiteral("--extractor-retries"),QStringLiteral("1"),url});
 // Playlist resolution is bounded too; the 500-item cap should not become an unbounded wait.
 QTimer::singleShot(60000,process,[process]{if(process->state()!=QProcess::NotRunning)process->kill();});
}
void MainWindow::fetchYouTubeSubtitles(const QString &url){
 const QString executable=QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("yt-dlp.exe"));
 if(!QFileInfo::exists(executable))return;
 const QByteArray key=QCryptographicHash::hash(url.toUtf8(),QCryptographicHash::Sha256).toHex().left(16);
 const QString directory=QDir(QDir::tempPath()).filePath(QStringLiteral("InfinityPlayer-YouTube-Captions/")+QString::fromLatin1(key));
 if(!QDir().mkpath(directory))return;QDir captionFolder(directory);for(const QString &oldFile:captionFolder.entryList(QStringList{QStringLiteral("*.vtt")},QDir::Files))captionFolder.remove(oldFile);
 auto *process=new QProcess(this);process->setProcessChannelMode(QProcess::SeparateChannels);
 QProcessEnvironment environment=QProcessEnvironment::systemEnvironment();const QString appDirectory=QCoreApplication::applicationDirPath();environment.insert(QStringLiteral("PATH"),appDirectory+QDir::listSeparator()+environment.value(QStringLiteral("PATH")));process->setProcessEnvironment(environment);process->setWorkingDirectory(appDirectory);
 connect(process,qOverload<int,QProcess::ExitStatus>(&QProcess::finished),this,[this,process,url,directory](int exitCode,QProcess::ExitStatus status){
  const QString errors=QString::fromUtf8(process->readAllStandardError()).trimmed();process->deleteLater();
  if(!m_youtubeCaptionsEnabled||m_currentMediaLocation!=url)return;
  if(status!=QProcess::NormalExit||exitCode!=0){m_status->setText(tr("YouTube captions are not available for this video."));Q_UNUSED(errors);return;}
  QDir folder(directory);const QStringList files=folder.entryList(QStringList{QStringLiteral("*.vtt")},QDir::Files,QDir::Time);
  if(files.isEmpty())return;
  QString chosen;for(const QString &file:files){if(file.contains(QStringLiteral(".hi."),Qt::CaseInsensitive)){chosen=file;break;}}
  if(chosen.isEmpty()){for(const QString &file:files){if(file.contains(QStringLiteral(".en."),Qt::CaseInsensitive)){chosen=file;break;}}}
  if(chosen.isEmpty())chosen=files.first();
  const QString subtitlePath=folder.filePath(chosen);
  QTimer::singleShot(1500,this,[this,url,subtitlePath]{if(!m_youtubeCaptionsEnabled||m_currentMediaLocation!=url||!QFileInfo::exists(subtitlePath))return;if(m_media->loadExternalSubtitle(subtitlePath)){refreshTrackMenus();if(m_onlineCcButton){QSignalBlocker blocker(m_onlineCcButton);m_onlineCcButton->setChecked(true);}m_status->setText(tr("YouTube captions loaded: %1").arg(QFileInfo(subtitlePath).fileName()));}else{QTimer::singleShot(2000,this,[this,url,subtitlePath]{if(!m_youtubeCaptionsEnabled||m_currentMediaLocation!=url||!QFileInfo::exists(subtitlePath))return;if(m_media->loadExternalSubtitle(subtitlePath)){refreshTrackMenus();if(m_onlineCcButton){QSignalBlocker blocker(m_onlineCcButton);m_onlineCcButton->setChecked(true);}m_status->setText(tr("YouTube captions loaded: %1").arg(QFileInfo(subtitlePath).fileName()));}});}});
 });
 connect(process,&QProcess::errorOccurred,this,[this,process](QProcess::ProcessError error){if(error==QProcess::FailedToStart){m_status->setText(tr("Could not start the YouTube caption helper."));process->deleteLater();}});
 process->start(executable,QStringList{QStringLiteral("--no-warnings"),QStringLiteral("--js-runtimes"),QStringLiteral("deno"),QStringLiteral("--no-playlist"),QStringLiteral("--no-cache-dir"),QStringLiteral("--socket-timeout"),QStringLiteral("20"),QStringLiteral("--retries"),QStringLiteral("1"),QStringLiteral("--fragment-retries"),QStringLiteral("1"),QStringLiteral("--extractor-retries"),QStringLiteral("1"),QStringLiteral("--skip-download"),QStringLiteral("--write-subs"),QStringLiteral("--write-auto-subs"),QStringLiteral("--sub-langs"),QStringLiteral("en,hi"),QStringLiteral("--sub-format"),QStringLiteral("vtt"),QStringLiteral("--output"),QDir(directory).filePath(QStringLiteral("%(id)s.%(ext)s")),url});
 // Caption-only extraction is also bounded so a stalled provider cannot leave a child process indefinitely.
 QTimer::singleShot(60000,process,[process]{if(process->state()!=QProcess::NotRunning)process->kill();});
}
void MainWindow::scheduleNetworkReconnect(const QString &message){
 if(m_reconnectSuppressed)return;
 if(m_reconnectAttempts>=3){if(m_reconnectTimer)m_reconnectTimer->stop();m_status->setText(tr("IPTV reconnect limit reached."));QMessageBox::warning(this,tr("IPTV connection"),tr("%1\n\nAutomatic reconnect stopped after three attempts. Check the stream URL and network connection, then press Play to try again.").arg(message));return;}
 ++m_reconnectAttempts;
 const int delaySeconds=1<<m_reconnectAttempts;
 if(m_reconnectTimer){m_reconnectTimer->stop();m_reconnectTimer->start(delaySeconds*1000);}
 m_status->setText(tr("IPTV connection interrupted · retry %1/3 in %2 seconds").arg(m_reconnectAttempts).arg(delaySeconds));
}

void MainWindow::openFile(const QString &p){
 if(m_eqTestSignalActive)cleanupEqualizerTestSignal(250);
 m_reconnectSuppressed=false;if(m_reconnectTimer)m_reconnectTimer->stop();m_reconnectAttempts=0;
 if(m_pendingResumeSeek&&p!=m_pendingResumeLocation){m_pendingResumeSeek=false;m_pendingResumeLocation.clear();m_pendingResumePositionMs=0;}
 if(!(m_pendingResumeSeek&&p==m_pendingResumeLocation))savePlaybackResume(true);
 const QUrl parsed(p);const QString host=parsed.host().toLower();const bool youtube=(host==QStringLiteral("youtu.be")||host==QStringLiteral("youtube.com")||host.endsWith(QStringLiteral(".youtube.com"))||host==QStringLiteral("youtube-nocookie.com")||host.endsWith(QStringLiteral(".youtube-nocookie.com")));
 // A manual file/stream selection must win over an older resolver still running.
 // The resolver's finished handler checks the process pointer before opening a URL.
 if(!youtube&&m_ytdlpProcess){QProcess *pending=m_ytdlpProcess;m_ytdlpProcess=nullptr;m_pendingYouTubeUrl.clear();m_pendingYouTubeAudioUrl.clear();if(pending->state()!=QProcess::NotRunning)pending->kill();}
 if(youtube){const QUrlQuery query(parsed);if(query.hasQueryItem(QStringLiteral("list")))resolveYouTubePlaylist(p);else resolveYouTubeUrl(p);return;}
 m_currentPlaybackCounted=false;
 if(!m_miniPlayer&&m_videoSurface)m_media->setVideoWindow(m_videoSurface->winId());const QString previousLocation=m_currentMediaLocation;m_currentMediaLocation=p;const QString audioSlave=m_pendingYouTubeAudioUrl;m_pendingYouTubeAudioUrl.clear();if(m_media->open(p,m_pendingYouTubeUrl.isEmpty()?QString():QStringLiteral("https://www.youtube.com/"),audioSlave)){m_currentMediaProfile=m_library.activeProfile();applyVideoZoom(QSettings().value(QStringLiteral("video/zoom"),0).toInt());m_media->setVideoBrightness(m_videoBrightness);applyVideoDisplayMode();const QString historyLocation=m_pendingYouTubeUrl.isEmpty()?p:m_pendingYouTubeUrl;m_pendingYouTubeUrl.clear();m_currentMediaLocation=historyLocation;loadNowPlayingMetadata(historyLocation);if(m_favouriteButton)m_favouriteButton->setText(m_library.isFavourite(historyLocation)?tr("★ Favourited"):tr("☆ Favourite"));m_library.addToLibrary(historyLocation);if(QSettings().value(ProfileStateStore::settingsKey(m_currentMediaProfile,QStringLiteral("privacy/rememberRecent")),true).toBool())m_library.addToHistory(historyLocation);for(const auto &refresh:m_pageRefreshers)if(refresh)refresh();if(m_favouriteButton)m_favouriteButton->setText(m_library.isFavourite(m_currentMediaLocation)?tr("★ Favourited"):tr("☆ Favourite"));showNowPlaying();if(m_playlistDock&&!m_playlistPaths.isEmpty())m_playlistDock->show();m_status->setText(tr("Now Playing: %1").arg(historyLocation));if(m_bottomTitle){const QString title=QFileInfo(historyLocation).fileName().isEmpty()?historyLocation:QFileInfo(historyLocation).fileName();m_bottomTitle->setText(title);m_bottomTitle->setToolTip(historyLocation);}for(const int delay:{250,800,1600,3000,5000})QTimer::singleShot(delay,this,[this,historyLocation]{if(m_currentMediaLocation==historyLocation)refreshTrackMenus();});}else{m_pendingYouTubeUrl.clear();if(m_reconnectTimer)m_reconnectTimer->stop();m_reconnectSuppressed=true;m_reconnectAttempts=3;m_currentMediaLocation=previousLocation;const QUrl failedUrl(p);if((failedUrl.scheme()==QStringLiteral("http")||failedUrl.scheme()==QStringLiteral("https"))&&failedUrl.path().toLower().endsWith(QStringLiteral(".m3u8")))QMessageBox::warning(this,tr("IPTV playback"),tr("The HLS stream could not be opened. Check the URL and network connection, then try again."));}
}
void MainWindow::refreshTrackMenus(){
 if(!m_media||!m_videoTracks||!m_audioTracks||!m_subtitleTracks)return;
 const auto audios=m_media->audioTracks();const auto videos=m_media->videoTracks();const auto subtitles=m_media->subtitleTracks();
 const QSignalBlocker audioBlock(m_audioTracks),videoBlock(m_videoTracks),subtitleBlock(m_subtitleTracks);
 const int selectedAudio=m_media->currentAudioTrack();const int selectedVideo=m_media->currentVideoTrack();const int selectedSubtitle=m_media->currentSubtitleTrack();
 m_audioTracks->clear();m_audioTracks->setEnabled(!audios.isEmpty());
 if(audios.isEmpty())m_audioTracks->addItem(tr("No audio tracks detected"));
 else{for(int i=0;i<audios.size();++i){const auto &track=audios.at(i);const QString label=track.second.trimmed().isEmpty()?tr("Audio track %1").arg(i+1):track.second.trimmed();m_audioTracks->addItem(label,track.first);}const int selected=m_audioTracks->findData(selectedAudio);m_audioTracks->setCurrentIndex(selected>=0?selected:0);}
 m_videoTracks->clear();m_videoTracks->setEnabled(!videos.isEmpty());
 if(videos.isEmpty())m_videoTracks->addItem(tr("No video tracks"));
 else{for(int i=0;i<videos.size();++i){const auto &track=videos.at(i);const QString label=track.second.trimmed().isEmpty()?tr("Video track %1").arg(i+1):track.second.trimmed();m_videoTracks->addItem(label,track.first);}const int selected=m_videoTracks->findData(selectedVideo);m_videoTracks->setCurrentIndex(selected>=0?selected:0);}
 m_subtitleTracks->clear();m_subtitleTracks->addItem(tr("Off"),-1);
 for(int i=0;i<subtitles.size();++i){const auto &track=subtitles.at(i);const QString label=track.second.trimmed().isEmpty()?tr("Subtitle track %1").arg(i+1):track.second.trimmed();m_subtitleTracks->addItem(label,track.first);}
 const int selected=m_subtitleTracks->findData(selectedSubtitle);m_subtitleTracks->setCurrentIndex(selected>=0?selected:0);
 m_subtitleTracks->setToolTip(subtitles.isEmpty()?tr("No embedded subtitles are available. Use Load subtitle to open an external subtitle file."):tr("Select an embedded subtitle track, or choose Off."));
 if(m_onlineCcButton){const QUrl current(m_currentMediaLocation);const QString host=current.host().toLower();const QString scheme=current.scheme().toLower();const bool youtube=host==QStringLiteral("youtu.be")||host==QStringLiteral("youtube.com")||host.endsWith(QStringLiteral(".youtube.com"))||host==QStringLiteral("youtube-nocookie.com")||host.endsWith(QStringLiteral(".youtube-nocookie.com"));const bool onlineStream=scheme==QStringLiteral("http")||scheme==QStringLiteral("https");m_onlineCcButton->setEnabled(youtube||(onlineStream&&!subtitles.isEmpty()));const QSignalBlocker ccBlocker(m_onlineCcButton);m_onlineCcButton->setChecked(youtube?m_youtubeCaptionsEnabled:(onlineStream&&selectedSubtitle>=0));}
}
void MainWindow::refreshPlaybackUi(){if(m_bottomPlayButton)m_bottomPlayButton->setIcon(style()->standardIcon(m_media->isPlaying()?QStyle::SP_MediaPause:QStyle::SP_MediaPlay));const qint64 len=m_media->duration(),pos=m_media->currentTime();if(m_reconnectAttempts>0&&m_media->isPlaying()&&pos>=3000){m_reconnectAttempts=0;if(m_reconnectTimer)m_reconnectTimer->stop();}if(m_pendingResumeSeek&&m_currentMediaLocation==m_pendingResumeLocation&&len>0){const qint64 target=qBound<qint64>(0,m_pendingResumePositionMs,qMax<qint64>(0,len-5000));if(target>=5000)m_media->seek(target);m_pendingResumeSeek=false;m_pendingResumeLocation.clear();m_pendingResumePositionMs=0;}savePlaybackResume(false);if(!m_userSeeking&&len>0)m_seek->setValue(static_cast<int>(pos*1000/len));if(!m_bottomSeeking&&len>0&&m_bottomSeek)m_bottomSeek->setValue(static_cast<int>(pos*1000/len));const QString time=timeText(pos)+QStringLiteral(" / ")+timeText(len);m_timeLabel->setText(time);if(m_bottomTime)m_bottomTime->setText(time);}
void MainWindow::resizeEvent(QResizeEvent *e){
 QMainWindow::resizeEvent(e);
 if(auto *rightRail=findChild<QWidget*>(QStringLiteral("wideRecentRail")))
  rightRail->setVisible(width()>=1280);
 const int contentWidth=m_pages?m_pages->width():width();
 const bool compact=contentWidth<1120;
 if(auto *featureLayout=findChild<QBoxLayout*>(QStringLiteral("homeFeatureLayout")))
  featureLayout->setDirection(compact?QBoxLayout::TopToBottom:QBoxLayout::LeftToRight);
 for(QBoxLayout *layout:findChildren<QBoxLayout*>(QStringLiteral("mediaFilterLayout")))
  layout->setDirection(contentWidth<960?QBoxLayout::TopToBottom:QBoxLayout::LeftToRight);
 for(QBoxLayout *layout:findChildren<QBoxLayout*>(QStringLiteral("iptvActionLayout")))
  layout->setDirection(contentWidth<1080?QBoxLayout::TopToBottom:QBoxLayout::LeftToRight);
 for(QBoxLayout *layout:findChildren<QBoxLayout*>(QStringLiteral("onlineActionLayout")))
  layout->setDirection(contentWidth<1080?QBoxLayout::TopToBottom:QBoxLayout::LeftToRight);
 if(auto *audio=findChild<QListWidget*>(QStringLiteral("audioLibraryResults"))){
  const int viewportWidth=qMax(360,audio->viewport()->width());
  const int columns=qBound(2,viewportWidth/210,5);
  const int cellWidth=qMax(168,viewportWidth/columns-14);
  audio->setGridSize(QSize(cellWidth,176));
  audio->setIconSize(QSize(qMin(132,cellWidth-24),112));
 }
 if(auto *video=findChild<QListWidget*>(QStringLiteral("videoLibraryResults"))){
  const int viewportWidth=qMax(360,video->viewport()->width());
  const int columns=qBound(2,viewportWidth/230,5);
  const int cellWidth=qMax(184,viewportWidth/columns-14);
  video->setGridSize(QSize(cellWidth,158));
  video->setIconSize(QSize(qMin(174,cellWidth-24),98));
 }
 if(m_auroraBackdrop&&m_auroraBackdrop->parentWidget())
  m_auroraBackdrop->setGeometry(m_auroraBackdrop->parentWidget()->rect());
 if(m_videoSurface&&m_media&&!m_miniPlayer)m_media->setVideoWindow(m_videoSurface->winId());
}
void MainWindow::closeEvent(QCloseEvent *e){savePlaybackResume(true);if(m_eqTestSignalActive){if(m_media)m_media->stop();cleanupEqualizerTestSignal(0);}if(m_miniPlayer)m_miniPlayer->close();QSettings settings;settings.setValue("window/geometry",saveGeometry());settings.setValue("window/dockState",saveState());savePlaylist();QMainWindow::closeEvent(e);}

void MainWindow::addPlaylistEntry(const QString &path,const QString &title,const QString &group,const QString &logo,const QString &tvgId){
 if(path.trimmed().isEmpty()||m_playlistPaths.contains(path))return;
 m_playlistPaths.append(path);m_playlistTitles.append(title);m_playlistGroups.append(group);m_playlistLogos.append(logo);m_playlistTvgIds.append(tvgId.trimmed());
 const QUrl mediaUrl(path);const QString local=mediaUrl.isLocalFile()?mediaUrl.toLocalFile():path;
 const QString name=title.isEmpty()?(QFileInfo(local).fileName().isEmpty()?path:QFileInfo(local).fileName()):title;
 const QString shown=group.isEmpty()?name:group+QStringLiteral("  ·  ")+name;
 auto *item=new QListWidgetItem(shown,m_playlist);item->setToolTip(path);item->setData(Qt::UserRole,path);item->setData(Qt::UserRole+1,logo);item->setData(Qt::UserRole+2,title);item->setData(Qt::UserRole+3,group);item->setData(Qt::UserRole+4,tvgId);
 if(logo.isEmpty())return;
 const QUrl logoUrl(logo);
 if(logoUrl.isLocalFile()||QFileInfo::exists(logo)){QFile logoFile(logoUrl.isLocalFile()?logoUrl.toLocalFile():logo);if(logoFile.open(QIODevice::ReadOnly)){const QIcon icon=boundedImageIcon(&logoFile,QSize(64,44));if(!icon.isNull())item->setIcon(icon);}return;}
 if((logoUrl.scheme()!=QStringLiteral("http")&&logoUrl.scheme()!=QStringLiteral("https"))||m_logoRequestsStarted>=40||!m_network)return;
 ++m_logoRequestsStarted;QNetworkRequest request(logoUrl);request.setTransferTimeout(8000);request.setHeader(QNetworkRequest::UserAgentHeader,QStringLiteral("InfinityPlayer/0.1"));
 auto *reply=m_network->get(request);connect(reply,&QNetworkReply::downloadProgress,reply,[reply](qint64 received,qint64 total){if(received>256*1024||total>256*1024){reply->setProperty("logoTooLarge",true);reply->abort();}});connect(reply,&QNetworkReply::finished,this,[this,reply,path,logo]{const auto error=reply->error();const bool tooLarge=reply->property("logoTooLarge").toBool();const QByteArray bytes=reply->read(256*1024+1);reply->deleteLater();if(error!=QNetworkReply::NoError||tooLarge||bytes.isEmpty()||bytes.size()>256*1024)return;QBuffer buffer;buffer.setData(bytes);if(!buffer.open(QIODevice::ReadOnly))return;const QIcon icon=boundedImageIcon(&buffer,QSize(64,44));if(icon.isNull())return;for(int row=0;row<m_playlist->count();++row){auto *entry=m_playlist->item(row);if(entry->data(Qt::UserRole).toString()==path&&entry->data(Qt::UserRole+1).toString()==logo){entry->setIcon(icon);break;}}});
}
void MainWindow::addPlaylistFiles(){
 const QStringList files=QFileDialog::getOpenFileNames(this,tr("Add media or M3U playlist"),QString(),tr("Media and playlists (*.mp4 *.mkv *.mov *.avi *.mp3 *.flac *.wav *.ts *.m3u *.m3u8);;All files (*)"));
 if(files.isEmpty())return;
 auto appendEntry=[this](const QString &path,const QString &label){addPlaylistEntry(path,label);};
 for(const QString &selected:files){
  const QString suffix=QFileInfo(selected).suffix().toLower();
  if(suffix!="m3u"&&suffix!="m3u8"){appendEntry(selected,QString());continue;}
  QFile playlistFile(selected);
  if(QFileInfo(playlistFile).size()>20*1024*1024){QMessageBox::warning(this,tr("Playlist"),tr("The selected playlist exceeds the 20 MB import limit: %1").arg(selected));continue;}
  if(!playlistFile.open(QIODevice::ReadOnly|QIODevice::Text)){QMessageBox::warning(this,tr("Playlist"),tr("Could not read %1").arg(selected));continue;}
  const QByteArray contents=playlistFile.readAll();playlistFile.close();
  importM3uText(contents,QUrl::fromLocalFile(selected),QFileInfo(selected).fileName());
 }
 savePlaylist();showNowPlaying();if(m_playlistDock)m_playlistDock->show();
}

void MainWindow::importM3uText(const QByteArray &data,const QUrl &baseUrl,const QString &sourceLabel){
 const QStringList lines=QString::fromUtf8(data).split(QLatin1Char('\n'),Qt::SkipEmptyParts);
 bool isHls=false;for(const QString &raw:lines)if(raw.trimmed().startsWith(QStringLiteral("#EXT-X-"),Qt::CaseInsensitive)){isHls=true;break;}
 auto append=[this](const QString &path,const QString &title,const QString &group,const QString &logo,const QString &tvgId){addPlaylistEntry(path,title,group,logo,tvgId);};
 if(isHls){append(baseUrl.toString(),sourceLabel,QString(),QString(),QString());savePlaylist();showNowPlaying();if(m_playlistDock)m_playlistDock->show();m_status->setText(tr("HLS manifest added: %1").arg(sourceLabel));return;}
 QString pendingTitle,pendingGroup,pendingLogo,pendingTvgId;QJsonArray importedEntries;int added=0;
 for(const QString &raw:lines){if(importedEntries.size()>=10000)break;const QString line=raw.trimmed();if(line.isEmpty())continue;if(line.startsWith(QStringLiteral("#EXTINF:"),Qt::CaseInsensitive)){const int comma=line.indexOf(',');const QString attributes=comma>=0?line.mid(8,comma-8):line.mid(8);pendingTitle=comma>=0?line.mid(comma+1).trimmed():QString();const QRegularExpression groupMatch(QStringLiteral("group-title=\"([^\"]*)\""),QRegularExpression::CaseInsensitiveOption);const QRegularExpression logoMatch(QStringLiteral("tvg-logo=\"([^\"]*)\""),QRegularExpression::CaseInsensitiveOption);const QRegularExpression tvgMatch(QStringLiteral("tvg-id=\"([^\"]*)\""),QRegularExpression::CaseInsensitiveOption);const auto gm=groupMatch.match(attributes);const auto lm=logoMatch.match(attributes);const auto tm=tvgMatch.match(attributes);pendingGroup=gm.hasMatch()?gm.captured(1).trimmed():QString();pendingLogo=lm.hasMatch()?lm.captured(1).trimmed():QString();pendingTvgId=tm.hasMatch()?tm.captured(1).trimmed():QString();continue;}if(line.startsWith(QStringLiteral("#EXTGRP:"),Qt::CaseInsensitive)){pendingGroup=line.mid(8).trimmed();continue;}if(line.startsWith('#'))continue;
  const QUrl candidate(line);const QString scheme=candidate.scheme().toLower();const bool drivePath=line.size()>2&&line.at(1)==QLatin1Char(':')&&(line.at(2)==QLatin1Char('\\')||line.at(2)==QLatin1Char('/'));
  QString resolved;
  if(scheme==QStringLiteral("http")||scheme==QStringLiteral("https")||scheme==QStringLiteral("rtsp")||scheme==QStringLiteral("rtmp")||scheme==QStringLiteral("ftp")||scheme==QStringLiteral("udp"))resolved=candidate.toString();
  else if(line.startsWith(QStringLiteral("file:"),Qt::CaseInsensitive)){if(!baseUrl.isLocalFile()){pendingTitle.clear();continue;}resolved=candidate.toLocalFile();}
  else if(drivePath)resolved=line;
  else if(baseUrl.isLocalFile())resolved=QDir(QFileInfo(baseUrl.toLocalFile()).absolutePath()).absoluteFilePath(line);
  else resolved=baseUrl.resolved(QUrl(line)).toString();
  QString logo=pendingLogo;
  if(!logo.isEmpty()){
   const QUrl logoCandidate(logo);
   if(logoCandidate.scheme().isEmpty())logo=baseUrl.isLocalFile()?QDir(QFileInfo(baseUrl.toLocalFile()).absolutePath()).absoluteFilePath(logo):baseUrl.resolved(QUrl(logo)).toString();
   else if((logoCandidate.isLocalFile()&&!baseUrl.isLocalFile())||(logoCandidate.scheme()!=QStringLiteral("http")&&logoCandidate.scheme()!=QStringLiteral("https")&&!logoCandidate.isLocalFile()))logo.clear();
  }
  if(logo.size()>2048)logo.clear();
  const QString savedTitle=pendingTitle.left(2048);
  const QString savedGroup=pendingGroup.left(2048);
  const QString savedTvgId=pendingTvgId.left(2048);
  if(!resolved.trimmed().isEmpty()&&resolved.size()<=8192){
   QJsonObject savedEntry;savedEntry.insert(QStringLiteral("url"),resolved);savedEntry.insert(QStringLiteral("title"),savedTitle);savedEntry.insert(QStringLiteral("group"),savedGroup);savedEntry.insert(QStringLiteral("logo"),logo);savedEntry.insert(QStringLiteral("tvgId"),savedTvgId);importedEntries.append(savedEntry);
   if(!m_playlistPaths.contains(resolved)){append(resolved,savedTitle,savedGroup,logo,savedTvgId);++added;}
  }
  pendingTitle.clear();pendingGroup.clear();pendingLogo.clear();pendingTvgId.clear();
 }
 QString safeSourceLabel=sourceLabel.trimmed();
 if(safeSourceLabel.isEmpty())safeSourceLabel=QStringLiteral("Playlist");
 QString safePlaylistLabel;
 for(const QChar character:safeSourceLabel){
  if(character.category()==QChar::Other_Control)continue;
  if(character==QLatin1Char('/')||character==QLatin1Char('\\'))safePlaylistLabel.append(QLatin1Char('-'));else safePlaylistLabel.append(character);
 }
 safePlaylistLabel=safePlaylistLabel.trimmed();
 if(safePlaylistLabel.isEmpty())safePlaylistLabel=QStringLiteral("Playlist");
 const QString playlistBaseName=QStringLiteral("IPTV - ")+safePlaylistLabel.left(57);
 QString savedPlaylistName=playlistBaseName;
 const QStringList existingVideoPlaylists=m_library.savedPlaylistNames(true);
 auto playlistNameExists=[&existingVideoPlaylists](const QString &candidate){
  return std::any_of(existingVideoPlaylists.cbegin(),existingVideoPlaylists.cend(),[&candidate](const QString &existing){return existing.compare(candidate,Qt::CaseInsensitive)==0;});
 };
 for(int suffix=2;playlistNameExists(savedPlaylistName);++suffix){
  const QString tail=QStringLiteral(" (%1)").arg(suffix);
  savedPlaylistName=playlistBaseName.left(64-tail.size())+tail;
 }
 const bool saved=!importedEntries.isEmpty()&&m_library.saveNamedPlaylist(savedPlaylistName,true,importedEntries);
 savePlaylist();showNowPlaying();if(m_playlistDock)m_playlistDock->show();
 if(saved){for(const auto &refresh:m_pageRefreshers)if(refresh)refresh();m_status->setText(tr("%1 new queue entry(s); imported %2 channel(s) from %3 and saved as “%4” under Playlists > Video.").arg(added).arg(importedEntries.size()).arg(sourceLabel,savedPlaylistName));}
 else m_status->setText(tr("%1 channel/media entries imported from %2; the named IPTV playlist could not be saved.").arg(added).arg(sourceLabel));
}
void MainWindow::importXmltvEpg(){
 const QString path=QFileDialog::getOpenFileName(this,tr("Import XMLTV EPG"),QString(),tr("XMLTV guide (*.xml *.xmltv);;All files (*)"));
 if(path.isEmpty())return;
 QFile file(path);
 if(!file.open(QIODevice::ReadOnly)){QMessageBox::warning(this,tr("XMLTV EPG"),tr("Could not open the selected guide file."));return;}
 if(file.size()>25*1024*1024){file.close();QMessageBox::warning(this,tr("XMLTV EPG"),tr("The XMLTV file exceeds the 25 MB safety limit."));return;}
 const QByteArray data=file.read(25*1024*1024+1);
 file.close();
 if(data.size()>25*1024*1024){QMessageBox::warning(this,tr("XMLTV EPG"),tr("The XMLTV file exceeds the 25 MB safety limit."));return;}
 showXmltvEpgData(data,QFileInfo(path).fileName());
}

void MainWindow::importXmltvEpgUrl(const QString &urlText){
 const QUrl parsed(urlText.trimmed());
 const QString scheme=parsed.scheme().toLower();
 if(!parsed.isValid()||parsed.host().isEmpty()
    ||(scheme!=QStringLiteral("http")&&scheme!=QStringLiteral("https"))
    ||!parsed.userInfo().isEmpty()||!parsed.fragment().isEmpty()){
  QMessageBox::warning(this,tr("XMLTV EPG"),tr("Enter a valid HTTP or HTTPS XMLTV feed URL without embedded credentials or fragments."));
  return;
 }
 QNetworkRequest request(parsed);
 request.setHeader(QNetworkRequest::UserAgentHeader,QStringLiteral("InfinityPlayer/0.1"));
 request.setTransferTimeout(20000);
 request.setMaximumRedirectsAllowed(5);
 request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,QNetworkRequest::NoLessSafeRedirectPolicy);
 auto *reply=m_network->get(request);
 QTimer::singleShot(20000,reply,[reply]{
  if(reply->isRunning()){
   reply->setProperty("xmltvTimedOut",true);
   reply->abort();
  }
 });
 connect(reply,&QNetworkReply::downloadProgress,reply,[reply](qint64 received,qint64 total){
  if(received>25*1024*1024||total>25*1024*1024){
   reply->setProperty("xmltvTooLarge",true);
   reply->abort();
  }
 });
 if(m_status)m_status->setText(tr("Downloading XMLTV guide…"));
 connect(reply,&QNetworkReply::finished,this,[this,reply]{
  const QUrl finalUrl=reply->url();
  const auto networkError=reply->error();
  const bool tooLarge=reply->property("xmltvTooLarge").toBool();
  const bool timedOut=reply->property("xmltvTimedOut").toBool();
  const int httpStatus=reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
  const QByteArray data=reply->read(25*1024*1024+1);
  reply->deleteLater();
  if(tooLarge||data.size()>25*1024*1024){
   QMessageBox::warning(this,tr("XMLTV EPG"),tr("The downloaded XMLTV guide exceeds the 25 MB safety limit."));
   return;
  }
  if(timedOut){
   QMessageBox::warning(this,tr("XMLTV EPG"),tr("The XMLTV feed exceeded the 20-second download deadline."));
   return;
  }
  if(networkError!=QNetworkReply::NoError||httpStatus<200||httpStatus>=300){
   QMessageBox::warning(this,tr("XMLTV EPG"),tr("The XMLTV feed download failed or timed out (HTTP %1). Check the URL and network connection.").arg(httpStatus));
   return;
  }
  const QString finalScheme=finalUrl.scheme().toLower();
  if(!finalUrl.isValid()||finalUrl.host().isEmpty()
     ||(finalScheme!=QStringLiteral("http")&&finalScheme!=QStringLiteral("https"))
     ||!finalUrl.userInfo().isEmpty()||!finalUrl.fragment().isEmpty()){
   QMessageBox::warning(this,tr("XMLTV EPG"),tr("The XMLTV redirect did not end at a valid HTTP or HTTPS URL."));
   return;
  }
  if(data.isEmpty()){
   QMessageBox::warning(this,tr("XMLTV EPG"),tr("The XMLTV feed response was empty."));
   return;
  }
  if(m_status)m_status->setText(tr("XMLTV guide loaded from %1").arg(finalUrl.host()));
  showXmltvEpgData(data,finalUrl.host());
 });
}

void MainWindow::showXmltvEpgData(const QByteArray &data,const QString &sourceLabel){
 const auto parsed=XmltvFeedParser::parse(data,QDateTime::currentDateTimeUtc());
 if(!parsed.ok){
  QMessageBox::warning(this,tr("XMLTV EPG"),tr("The guide could not be parsed: %1").arg(parsed.error.left(600)));
  return;
 }
 const auto &channels=parsed.channels;
 const auto &programmes=parsed.programmes;
 if(programmes.isEmpty()){
  QMessageBox::information(this,tr("XMLTV EPG"),tr("No current or upcoming programmes were found in the next 48 hours."));
  return;
 }
 const auto channelMatches=matchXmltvChannels(channels,m_playlistPaths,m_playlistTitles,m_playlistTvgIds);
 int matchedChannelCount=0,matchedByNameCount=0;
 for(auto it=channelMatches.cbegin();it!=channelMatches.cend();++it){
  if(!it.value().path.isEmpty()){
   ++matchedChannelCount;
   if(it.value().matchedByName)++matchedByNameCount;
  }
 }
 QDialog dialog(this);
 dialog.setWindowTitle(tr("TV Guide · XMLTV"));
 dialog.resize(820,640);
 auto *layout=new QVBoxLayout(&dialog);
 auto *heading=new QLabel(tr("Current and upcoming programmes · next 48 hours · %1").arg(sourceLabel),&dialog);
 heading->setTextFormat(Qt::PlainText);
 heading->setStyleSheet(QStringLiteral("font-size:20px;font-weight:800;"));
 layout->addWidget(heading);
 auto *summary=new QLabel(tr("%1 XMLTV channels · %2 matched (%3 by channel name)").arg(channels.size()).arg(matchedChannelCount).arg(matchedByNameCount),&dialog);
 layout->addWidget(summary);
 auto *search=new QLineEdit(&dialog);
 search->setPlaceholderText(tr("Search channel or programme…"));
 layout->addWidget(search);
 auto *list=new QListWidget(&dialog);
 layout->addWidget(list,1);
 const QDateTime nowUtc=QDateTime::currentDateTimeUtc();
 for(const XmltvFeedParser::Programme &item:programmes){
  const QString channel=channels.value(item.channelId,item.channelId);
  const EpgChannelMatch match=channelMatches.value(item.channelId);
  const QString channelLabel=match.title.isEmpty()?channel:match.title;
  const bool matched=!match.path.isEmpty();
  const QString state=item.startUtc<=nowUtc?tr("NOW"):tr("UP NEXT");
  const QString line=QStringLiteral("%1  %2–%3  ·  %4  ·  %5%6")
   .arg(state)
   .arg(item.startUtc.toLocalTime().toString(QStringLiteral("HH:mm")))
   .arg(item.stopUtc.toLocalTime().toString(QStringLiteral("HH:mm")))
   .arg(channelLabel)
   .arg(item.title)
   .arg(matched?tr("  ✓ IPTV"):tr("  · guide only"));
  auto *entry=new QListWidgetItem(line,list);
  entry->setToolTip(item.description);
  entry->setData(Qt::UserRole,item.channelId);
  if(matched)entry->setData(Qt::UserRole+1,match.path);
 }
 connect(search,&QLineEdit::textChanged,list,[list](const QString &query){
  for(int i=0;i<list->count();++i)
   list->item(i)->setHidden(!list->item(i)->text().contains(query,Qt::CaseInsensitive));
 });
 connect(list,&QListWidget::itemDoubleClicked,this,[this](QListWidgetItem *item){
  const QString media=item->data(Qt::UserRole+1).toString();
  if(!media.isEmpty())openFile(media);
  else m_status->setText(tr("This programme has no unambiguous matching M3U channel entry."));
 });
 auto *close=new QPushButton(tr("Close"),&dialog);
 connect(close,&QPushButton::clicked,&dialog,&QDialog::accept);
 layout->addWidget(close);
 dialog.exec();
}

void MainWindow::importM3uUrl(const QString &url){
 const QUrl parsed(url.trimmed());if(!parsed.isValid()||(parsed.scheme()!=QStringLiteral("http")&&parsed.scheme()!=QStringLiteral("https"))){QMessageBox::warning(this,tr("IPTV playlist"),tr("Enter a valid HTTP or HTTPS playlist URL."));return;}
 QNetworkRequest request(parsed);request.setHeader(QNetworkRequest::UserAgentHeader,QStringLiteral("InfinityPlayer/0.1"));request.setTransferTimeout(15000);
 auto *reply=m_network->get(request);connect(reply,&QNetworkReply::downloadProgress,reply,[reply](qint64 received,qint64 total){if(received>20*1024*1024||total>20*1024*1024){reply->setProperty("playlistTooLarge",true);reply->abort();}});m_status->setText(tr("Downloading playlist…"));
 connect(reply,&QNetworkReply::finished,this,[this,reply]{const QUrl finalUrl=reply->url();const auto error=reply->error();const bool tooLarge=reply->property("playlistTooLarge").toBool();const QByteArray body=reply->read(20*1024*1024+1);const QString errorText=reply->errorString();reply->deleteLater();if(tooLarge||body.size()>20*1024*1024){QMessageBox::warning(this,tr("IPTV playlist"),tr("The playlist is larger than the 20 MB import limit."));return;}if(error!=QNetworkReply::NoError){QMessageBox::warning(this,tr("IPTV playlist"),tr("Playlist download failed: %1").arg(errorText));return;}const QString finalScheme=finalUrl.scheme().toLower();if(!finalUrl.isValid()||finalUrl.host().isEmpty()||(finalScheme!=QStringLiteral("http")&&finalScheme!=QStringLiteral("https"))){QMessageBox::warning(this,tr("IPTV playlist"),tr("The playlist redirect did not end at a valid HTTP or HTTPS URL."));return;}if(body.isEmpty()){QMessageBox::warning(this,tr("IPTV playlist"),tr("The playlist response was empty."));return;}importM3uText(body,finalUrl,finalUrl.fileName().isEmpty()?finalUrl.host():finalUrl.fileName());});
}
void MainWindow::clearPlaylist(){m_reconnectSuppressed=true;if(m_reconnectTimer)m_reconnectTimer->stop();m_reconnectAttempts=3;m_media->stop();if(m_eqTestSignalActive)cleanupEqualizerTestSignal(500);m_currentPlaylistRow=-1;m_playlistPaths.clear();m_playlistTitles.clear();m_playlistGroups.clear();m_playlistLogos.clear();m_playlistTvgIds.clear();m_playlist->clear();savePlaylist();m_status->setText(tr("Playlist cleared"));}
void MainWindow::removePlaylistItem(){
 const int row=m_playlist->currentRow();if(row<0)return;
 delete m_playlist->takeItem(row);if(row<m_playlistPaths.size())m_playlistPaths.removeAt(row);if(row<m_playlistTitles.size())m_playlistTitles.removeAt(row);if(row<m_playlistGroups.size())m_playlistGroups.removeAt(row);if(row<m_playlistLogos.size())m_playlistLogos.removeAt(row);if(row<m_playlistTvgIds.size())m_playlistTvgIds.removeAt(row);
 if(m_currentPlaylistRow==row)m_currentPlaylistRow=-1;else if(m_currentPlaylistRow>row)--m_currentPlaylistRow;
 savePlaylist();
}
void MainWindow::playPlaylistRow(int row){
 if(row<0||row>=m_playlistPaths.size())return;
 m_currentPlaylistRow=row;m_playlist->setCurrentRow(row);openFile(m_playlistPaths.at(row));
}
void MainWindow::playNextPlaylistItem(){if(m_playlistPaths.isEmpty())return;int next=(m_currentPlaylistRow+1)%m_playlistPaths.size();if(m_shufflePlaylist&&m_playlistPaths.size()>1){if(m_currentPlaylistRow>=0&&m_currentPlaylistRow<m_playlistPaths.size()){next=QRandomGenerator::global()->bounded(m_playlistPaths.size()-1);if(next>=m_currentPlaylistRow)++next;}else next=QRandomGenerator::global()->bounded(m_playlistPaths.size());}playPlaylistRow(next);}
void MainWindow::playPreviousPlaylistItem(){if(m_playlistPaths.isEmpty())return;const int row=m_currentPlaylistRow<0?0:(m_currentPlaylistRow-1+m_playlistPaths.size())%m_playlistPaths.size();playPlaylistRow(row);}
void MainWindow::loadPlaylist(){
 const QString dir=profileDataDirectory();if(dir.isEmpty())return;
 QFile file(dir+QStringLiteral("/playlist.json"));if(!file.exists()||!file.open(QIODevice::ReadOnly))return;
 QJsonParseError error;const QJsonDocument doc=QJsonDocument::fromJson(file.readAll(),&error);file.close();
 if(error.error!=QJsonParseError::NoError||!doc.isArray())return;
 for(const QJsonValue &value:doc.array()){if(value.isString()){const QString path=value.toString();addPlaylistEntry(path,QFileInfo(path).fileName());continue;}if(value.isObject()){const QJsonObject entry=value.toObject();const QString path=entry.value(QStringLiteral("url")).toString();addPlaylistEntry(path,entry.value(QStringLiteral("title")).toString(),entry.value(QStringLiteral("group")).toString(),entry.value(QStringLiteral("logo")).toString(),entry.value(QStringLiteral("tvgId")).toString());}}
}
void MainWindow::savePlaylist(){
 const QString dir=profileDataDirectory();if(dir.isEmpty())return;
 QJsonArray entries;for(int i=0;i<m_playlistPaths.size();++i){QJsonObject entry;entry.insert(QStringLiteral("url"),m_playlistPaths.at(i));entry.insert(QStringLiteral("title"),i<m_playlistTitles.size()?m_playlistTitles.at(i):QString());entry.insert(QStringLiteral("group"),i<m_playlistGroups.size()?m_playlistGroups.at(i):QString());entry.insert(QStringLiteral("logo"),i<m_playlistLogos.size()?m_playlistLogos.at(i):QString());entry.insert(QStringLiteral("tvgId"),i<m_playlistTvgIds.size()?m_playlistTvgIds.at(i):QString());entries.append(entry);}
 QSaveFile file(dir+QStringLiteral("/playlist.json"));if(file.open(QIODevice::WriteOnly)){file.write(QJsonDocument(entries).toJson(QJsonDocument::Indented));file.commit();}
}

void MainWindow::applyVideoZoom(int value){QSettings().setValue(QStringLiteral("video/zoom"),qBound(0,value,400));applyVideoTransform();}
void MainWindow::applyVideoDisplayMode(){
 if(!m_media||!m_videoViewport)return;
 QSettings settings;
 const QString mode=settings.value(QStringLiteral("video/displayMode"),QStringLiteral("fit")).toString();
 QString aspect=settings.value(QStringLiteral("video/aspectRatio"),QString()).toString();
 QString crop=settings.value(QStringLiteral("video/cropGeometry"),QString()).toString();
 const QString viewportRatio=VideoViewportTransform::displayAspectRatio(m_videoViewport->size());
 if(mode==QStringLiteral("fill")){
  aspect=viewportRatio;
  crop=viewportRatio.isEmpty()?crop:viewportRatio;
 }else if(mode==QStringLiteral("stretch")){
  aspect=viewportRatio.isEmpty()?aspect:viewportRatio;
  crop.clear();
 }
 m_media->setAspectRatio(aspect);
 m_media->setCropGeometry(crop);
}
void MainWindow::applyVideoTransform(){
 if(!m_videoViewport||!m_videoSurface)return;
 QSettings settings;const int zoomValue=qBound(0,settings.value(QStringLiteral("video/zoom"),0).toInt(),400);
 const qreal zoom=zoomValue<=0?1.0:static_cast<qreal>(zoomValue)/100.0;
 const qreal top=settings.value(QStringLiteral("video/stretch/t"),0.0).toDouble();
 const qreal bottom=settings.value(QStringLiteral("video/stretch/b"),0.0).toDouble();
 const qreal left=settings.value(QStringLiteral("video/stretch/l"),0.0).toDouble();
 const qreal right=settings.value(QStringLiteral("video/stretch/r"),0.0).toDouble();
 const QRect geometry=VideoViewportTransform::geometry(m_videoViewport->size(),zoomValue,top,bottom,left,right);
 m_videoSurface->setGeometry(geometry);
}

void MainWindow::saveQueueAsNamedPlaylist(){
 if(m_playlistPaths.isEmpty()){QMessageBox::information(this,tr("Save playlist"),tr("The current queue is empty."));return;}
 bool typeOk=false;const QString type=QInputDialog::getItem(this,tr("Save playlist"),tr("Playlist type:"),{tr("Audio"),tr("Video")},0,false,&typeOk);if(!typeOk)return;
 bool nameOk=false;const QString name=QInputDialog::getText(this,tr("Save playlist"),tr("Playlist name:"),QLineEdit::Normal,QString(),&nameOk).trimmed();if(!nameOk||name.isEmpty())return;
 QJsonArray entries;for(int i=0;i<m_playlistPaths.size();++i){QJsonObject entry;entry.insert(QStringLiteral("url"),m_playlistPaths.at(i));entry.insert(QStringLiteral("title"),m_playlistTitles.value(i));entry.insert(QStringLiteral("group"),m_playlistGroups.value(i));entry.insert(QStringLiteral("logo"),m_playlistLogos.value(i));entry.insert(QStringLiteral("tvgId"),m_playlistTvgIds.value(i));entries.append(entry);}
 const bool video=type==tr("Video");QString targetName=name;bool overwrite=false;for(const QString &existing:m_library.savedPlaylistNames(video)){if(existing.compare(name,Qt::CaseInsensitive)!=0)continue;if(QMessageBox::question(this,tr("Replace saved playlist"),tr("“%1” already exists. Replace it with the current queue?").arg(existing))!=QMessageBox::Yes)return;targetName=existing;overwrite=true;break;}if(!m_library.saveNamedPlaylist(targetName,video,entries,overwrite)){QMessageBox::warning(this,tr("Save playlist"),tr("Could not save this playlist. Check the name, playlist size, or choose another name."));return;}
 for(const auto &refresh:m_pageRefreshers)if(refresh)refresh();m_status->setText(tr("Saved %1 playlist: %2").arg(video?tr("Video"):tr("Audio"),targetName));
}
void MainWindow::loadNamedPlaylist(const QString &name,bool video){
 const QJsonArray entries=m_library.savedPlaylistEntries(name,video);if(entries.isEmpty()){QMessageBox::information(this,tr("Load playlist"),tr("This saved playlist is empty or unavailable."));return;}
 m_media->stop();if(m_eqTestSignalActive)cleanupEqualizerTestSignal(500);m_playlistPaths.clear();m_playlistTitles.clear();m_playlistGroups.clear();m_playlistLogos.clear();m_playlistTvgIds.clear();m_playlist->clear();m_currentPlaylistRow=-1;
 for(const QJsonValue &value:entries){if(value.isString()){const QString path=value.toString();addPlaylistEntry(path,QFileInfo(path).fileName());continue;}if(!value.isObject())continue;const QJsonObject entry=value.toObject();const QString path=entry.value(QStringLiteral("url")).toString();addPlaylistEntry(path,entry.value(QStringLiteral("title")).toString(),entry.value(QStringLiteral("group")).toString(),entry.value(QStringLiteral("logo")).toString(),entry.value(QStringLiteral("tvgId")).toString());}
 savePlaylist();showNowPlaying();m_playlistDock->show();for(const auto &refresh:m_pageRefreshers)if(refresh)refresh();m_status->setText(tr("Loaded %1 playlist: %2").arg(video?tr("Video"):tr("Audio"),name));
}
void MainWindow::showSavedPlaylistManager(){
 QDialog dialog(this);dialog.setObjectName(QStringLiteral("savedPlaylistManagerDialog"));dialog.setWindowTitle(tr("Saved Playlists"));dialog.resize(620,480);dialog.setMinimumSize(540,420);auto *layout=new QVBoxLayout(&dialog);layout->setContentsMargins(18,18,18,18);layout->setSpacing(12);
 auto *typeBox=new QComboBox(&dialog);typeBox->setObjectName(QStringLiteral("savedPlaylistManagerType"));typeBox->addItem(tr("Audio playlists"),false);typeBox->addItem(tr("Video playlists"),true);layout->addWidget(typeBox);
 auto *list=new QListWidget(&dialog);list->setObjectName(QStringLiteral("savedPlaylistManagerList"));list->setIconSize(QSize(36,36));list->setSpacing(3);list->setAlternatingRowColors(false);list->setSelectionMode(QAbstractItemView::SingleSelection);layout->addWidget(list,1);
 auto refresh=[this,list,typeBox](){list->clear();const bool video=typeBox->currentData().toBool();for(const QString &name:m_library.savedPlaylistNames(video)){const int count=m_library.savedPlaylistEntries(name,video).size();const QIcon cover=savedPlaylistArtworkIcon(m_library.activeProfile(),name,video);auto *item=new QListWidgetItem(cover,QStringLiteral("%1  ·  %2 tracks").arg(name).arg(count),list);item->setData(Qt::UserRole,name);}};
 connect(typeBox,qOverload<int>(&QComboBox::currentIndexChanged),&dialog,[refresh](int){refresh();});refresh();
 auto *actions=new QHBoxLayout;actions->setSpacing(8);auto *load=new QPushButton(tr("Load"),&dialog);load->setObjectName(QStringLiteral("savedPlaylistLoadButton"));load->setDefault(true);auto *addFiles=new QPushButton(tr("Add files"),&dialog);addFiles->setObjectName(QStringLiteral("savedPlaylistAddFilesButton"));auto *rename=new QPushButton(tr("Rename"),&dialog);rename->setObjectName(QStringLiteral("savedPlaylistRenameButton"));auto *remove=new QPushButton(tr("Delete"),&dialog);remove->setObjectName(QStringLiteral("savedPlaylistDeleteButton"));auto *close=new QPushButton(tr("Close"),&dialog);close->setObjectName(QStringLiteral("savedPlaylistCloseButton"));actions->addWidget(load);actions->addWidget(addFiles);actions->addWidget(rename);actions->addWidget(remove);actions->addStretch();actions->addWidget(close);layout->addLayout(actions);
 connect(addFiles,&QPushButton::clicked,&dialog,[this,list,typeBox,&refresh]{if(!list->currentItem())return;addFilesToNamedPlaylist(list->currentItem()->data(Qt::UserRole).toString(),typeBox->currentData().toBool());refresh();});
 connect(load,&QPushButton::clicked,&dialog,[this,list,typeBox,&dialog]{if(!list->currentItem())return;const QString name=list->currentItem()->data(Qt::UserRole).toString();const bool video=typeBox->currentData().toBool();loadNamedPlaylist(name,video);dialog.accept();});
 connect(list,&QListWidget::itemDoubleClicked,&dialog,[this,typeBox,&dialog](QListWidgetItem *item){if(!item)return;loadNamedPlaylist(item->data(Qt::UserRole).toString(),typeBox->currentData().toBool());dialog.accept();});
 connect(rename,&QPushButton::clicked,&dialog,[this,list,typeBox,&refresh]{if(!list->currentItem())return;const QString oldName=list->currentItem()->data(Qt::UserRole).toString();bool ok=false;const QString newName=QInputDialog::getText(this,tr("Rename playlist"),tr("New playlist name:"),QLineEdit::Normal,oldName,&ok).trimmed();if(!ok||newName.isEmpty())return;const bool video=typeBox->currentData().toBool();if(!m_library.renameNamedPlaylist(oldName,newName,video))QMessageBox::warning(this,tr("Rename playlist"),tr("Could not rename this playlist. The new name may already exist."));else{renameSavedPlaylistArtwork(m_library.activeProfile(),oldName,newName,video);refresh();for(const auto &pageRefresh:m_pageRefreshers)if(pageRefresh)pageRefresh();}});
 connect(remove,&QPushButton::clicked,&dialog,[this,list,typeBox,&refresh]{if(!list->currentItem())return;const QString name=list->currentItem()->data(Qt::UserRole).toString();if(QMessageBox::question(this,tr("Delete playlist"),tr("Delete “%1”?").arg(name))!=QMessageBox::Yes)return;const bool video=typeBox->currentData().toBool();if(!m_library.deleteNamedPlaylist(name,video))QMessageBox::warning(this,tr("Delete playlist"),tr("Could not delete this playlist."));else{resetSavedPlaylistArtwork(m_library.activeProfile(),name,video);refresh();for(const auto &pageRefresh:m_pageRefreshers)if(pageRefresh)pageRefresh();}});
 connect(close,&QPushButton::clicked,&dialog,&QDialog::accept);dialog.exec();
}

void MainWindow::exportNamedPlaylist(const QString &name,bool video){
 const QJsonArray entries=m_library.savedPlaylistEntries(name,video);
 if(entries.isEmpty()){QMessageBox::information(this,tr("Export saved playlist"),tr("This playlist is empty or unavailable."));return;}
 QString suggested=name; suggested.replace(QRegularExpression(QStringLiteral("[\\\\/:*?\"<>|]")),QStringLiteral("_"));
 const QString path=QFileDialog::getSaveFileName(this,tr("Export saved playlist"),suggested+QStringLiteral(".m3u8"),tr("M3U8 playlist (*.m3u8);;M3U playlist (*.m3u)"));
 if(path.isEmpty())return;
 QSaveFile file(path);
 if(!file.open(QIODevice::WriteOnly|QIODevice::Text)){QMessageBox::warning(this,tr("Export saved playlist"),tr("Could not write the selected file."));return;}
 QTextStream stream(&file);stream<<QStringLiteral("#EXTM3U\n");
 for(const QJsonValue &value:entries){
  QString url,title,group,logo,tvgId;
  if(value.isString()){url=value.toString();title=QFileInfo(url).fileName();}
  else if(value.isObject()){
   const QJsonObject entry=value.toObject();
   url=entry.value(QStringLiteral("url")).toString();
   title=entry.value(QStringLiteral("title")).toString();
   group=entry.value(QStringLiteral("group")).toString();
   logo=entry.value(QStringLiteral("logo")).toString();
   tvgId=entry.value(QStringLiteral("tvgId")).toString();
  }
  url.remove(QLatin1Char('\r'));url.remove(QLatin1Char('\n'));
  if(url.trimmed().isEmpty())continue;
  if(title.isEmpty())title=QFileInfo(QUrl(url).isLocalFile()?QUrl(url).toLocalFile():url).fileName();
  title.replace(QLatin1Char('\r'),QLatin1Char(' '));title.replace(QLatin1Char('\n'),QLatin1Char(' '));
  group.remove(QLatin1Char('"'));group.replace(QLatin1Char('\r'),QLatin1Char(' '));group.replace(QLatin1Char('\n'),QLatin1Char(' '));
  logo.remove(QLatin1Char('"'));logo.remove(QLatin1Char('\r'));logo.remove(QLatin1Char('\n'));
  tvgId.remove(QLatin1Char('"'));tvgId.remove(QLatin1Char('\r'));tvgId.remove(QLatin1Char('\n'));
  stream<<QStringLiteral("#EXTINF:-1");
  if(!group.isEmpty())stream<<QStringLiteral(" group-title=\"")<<group<<QLatin1Char('"');
  if(!logo.isEmpty())stream<<QStringLiteral(" tvg-logo=\"")<<logo<<QLatin1Char('"');
  if(!tvgId.isEmpty())stream<<QStringLiteral(" tvg-id=\"")<<tvgId<<QLatin1Char('"');
  stream<<QLatin1Char(',')<<title<<QLatin1Char('\n')<<url<<QLatin1Char('\n');
 }
 if(!file.commit()){QMessageBox::warning(this,tr("Export saved playlist"),tr("Could not finish writing the playlist."));return;}
 m_status->setText(tr("Saved playlist exported: %1").arg(path));
}

void MainWindow::exportPlaylist(){
 if(m_playlistPaths.isEmpty()){QMessageBox::information(this,tr("Export playlist"),tr("The playlist is empty."));return;}
 const QString path=QFileDialog::getSaveFileName(this,tr("Export M3U playlist"),QStringLiteral("Infinity-Playlist.m3u"),tr("M3U playlist (*.m3u)"));
 if(path.isEmpty())return;
 QSaveFile file(path);if(!file.open(QIODevice::WriteOnly|QIODevice::Text)){QMessageBox::warning(this,tr("Export playlist"),tr("Could not write the selected file."));return;}
 QTextStream stream(&file);stream<<"#EXTM3U\n";
 for(int i=0;i<m_playlistPaths.size();++i){QString title=i<m_playlistTitles.size()&&!m_playlistTitles.at(i).isEmpty()?m_playlistTitles.at(i):QFileInfo(m_playlistPaths.at(i)).fileName();QString group=i<m_playlistGroups.size()?m_playlistGroups.at(i):QString();QString logo=i<m_playlistLogos.size()?m_playlistLogos.at(i):QString();QString tvgId=i<m_playlistTvgIds.size()?m_playlistTvgIds.at(i):QString();title.replace('\r',' ');title.replace('\n',' ');group.remove('"');group.replace('\r',' ');group.replace('\n',' ');logo.remove('"');logo.remove('\r');logo.remove('\n');tvgId.remove('"');tvgId.remove('\r');tvgId.remove('\n');stream<<"#EXTINF:-1";if(!group.isEmpty())stream<<" group-title=\""<<group<<"\"";if(!logo.isEmpty())stream<<" tvg-logo=\""<<logo<<"\"";if(!tvgId.isEmpty())stream<<" tvg-id=\""<<tvgId<<"\"";stream<<","<<title<<"\n"<<m_playlistPaths.at(i)<<"\n";}
 if(!file.commit()){QMessageBox::warning(this,tr("Export playlist"),tr("Could not finish writing the playlist."));return;}
 m_status->setText(tr("Playlist exported: %1").arg(path));
}

void MainWindow::showLibraryManager(){
 QDialog dialog(this);dialog.setWindowTitle(tr("Infinity Player — Library"));dialog.resize(760,560);
 auto *layout=new QVBoxLayout(&dialog);auto *tabs=new QTabWidget(&dialog);layout->addWidget(tabs);
 auto addListTab=[this,tabs](const QString &title,const std::function<QStringList()> &items,const std::function<void(const QString&)> &remove,bool allowAdd,bool allowClear){
  auto *page=new QWidget(tabs);auto *v=new QVBoxLayout(page);auto *search=new QLineEdit(page);search->setPlaceholderText(tr("Search this list…"));v->addWidget(search);
  auto *list=new QListWidget(page);list->setSelectionMode(QAbstractItemView::SingleSelection);v->addWidget(list,1);
  auto refresh=[list,search,items](){const QString needle=search->text().trimmed();list->clear();for(const QString &path:items()){const QString label=QFileInfo(path).fileName().isEmpty()?path:QFileInfo(path).fileName();if(!needle.isEmpty()&&!label.contains(needle,Qt::CaseInsensitive)&&!path.contains(needle,Qt::CaseInsensitive))continue;auto *item=new QListWidgetItem(label,list);item->setToolTip(path);item->setData(Qt::UserRole,path);}};
  refresh();connect(search,&QLineEdit::textChanged,this,[refresh]{refresh();});
  auto *actions=new QHBoxLayout;auto *play=new QPushButton(tr("Play selected"),page);auto *removeButton=new QPushButton(tr("Remove selected"),page);actions->addWidget(play);actions->addWidget(removeButton);
  if(allowAdd){auto *add=new QPushButton(tr("Add files"),page);actions->addWidget(add);connect(add,&QPushButton::clicked,this,[this,refresh]{const QStringList files=QFileDialog::getOpenFileNames(this,tr("Add media to library"),QString(),tr("Media files (*.*)"));for(const QString &file:files)m_library.addToLibrary(file);refresh();});}
  if(allowClear){auto *clear=new QPushButton(tr("Clear list"),page);actions->addWidget(clear);connect(clear,&QPushButton::clicked,this,[this,refresh,title]{if(title==tr("Recently Played"))m_library.clearHistory();refresh();});}
  actions->addStretch();v->addLayout(actions);
  connect(play,&QPushButton::clicked,this,[this,list]{if(list->currentItem())openFile(list->currentItem()->data(Qt::UserRole).toString());});
  connect(list,&QListWidget::itemDoubleClicked,this,[this](QListWidgetItem *item){if(item)openFile(item->data(Qt::UserRole).toString());});
  connect(removeButton,&QPushButton::clicked,this,[list,remove,refresh]{if(list->currentItem()){remove(list->currentItem()->data(Qt::UserRole).toString());refresh();}});
  tabs->addTab(page,title);
 };
 addListTab(tr("Media Library"),[this]{return m_library.libraryItems();},[this](const QString &p){m_library.removeFromLibrary(p);},true,false);
 addListTab(tr("Recently Played"),[this]{return m_library.historyItems();},[this](const QString &p){m_library.removeFromHistory(p);},false,true);
 addListTab(tr("Favourites"),[this]{return m_library.favouriteItems();},[this](const QString &p){m_library.removeFavourite(p);},false,false);
 auto *footer=new QHBoxLayout;auto *manageFolders=new QPushButton(tr("Manage folders…"),&dialog);connect(manageFolders,&QPushButton::clicked,this,&MainWindow::manageLibraryFolders);footer->addWidget(manageFolders);footer->addStretch();auto *close=new QPushButton(tr("Close"),&dialog);connect(close,&QPushButton::clicked,&dialog,&QDialog::accept);footer->addWidget(close);layout->addLayout(footer);dialog.exec();
}
