#include "NativeAudioOutput.h"

#include <QMetaObject>
#include <QThread>
#include <QMutexLocker>
#include <algorithm>
#include <cmath>
#include <vector>

NativeAudioOutput::NativeAudioOutput(QObject *parent) : QObject(parent) {}

NativeAudioOutput::~NativeAudioOutput() {
    if (m_sink) {
        m_sink->stop();
        delete m_sink;
        m_sink = nullptr;
    }
}

QString NativeAudioOutput::encodeDeviceId(const QByteArray &id) {
    return QString::fromLatin1(id.toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals));
}

QByteArray NativeAudioOutput::decodeDeviceId(const QString &id) {
    return QByteArray::fromBase64(id.toLatin1(), QByteArray::Base64UrlEncoding);
}

QVector<QPair<QString, QString>> NativeAudioOutput::devices() const {
    QVector<QPair<QString, QString>> result;
    for (const QAudioDevice &device : QMediaDevices::audioOutputs()) {
        if (device.isNull())
            continue;
        const QString id = encodeDeviceId(device.id());
        const QString description = device.description().isEmpty()
            ? QStringLiteral("Audio output") : device.description();
        result.append(qMakePair(id, description));
    }
    return result;
}

bool NativeAudioOutput::isReady() const noexcept {
    QMutexLocker lock(&m_mutex);
    return m_sink && m_sampleRate > 0 && m_channelCount > 0;
}

QString NativeAudioOutput::selectedDeviceId() const {
    QMutexLocker lock(&m_mutex);
    return m_device.isNull() ? QString() : encodeDeviceId(m_device.id());
}

int NativeAudioOutput::sampleRate() const noexcept {
    QMutexLocker lock(&m_mutex);
    return m_sampleRate;
}

int NativeAudioOutput::channelCount() const noexcept {
    QMutexLocker lock(&m_mutex);
    return m_channelCount;
}

QAudioFormat::SampleFormat NativeAudioOutput::sampleFormat() const noexcept {
    QMutexLocker lock(&m_mutex);
    return m_format.sampleFormat();
}

bool NativeAudioOutput::start(const QString &deviceId) {
    QAudioDevice selected;
    const auto outputs = QMediaDevices::audioOutputs();
    if (!deviceId.isEmpty()) {
        const QByteArray wanted = decodeDeviceId(deviceId);
        for (const QAudioDevice &candidate : outputs) {
            if (candidate.id() == wanted) {
                selected = candidate;
                break;
            }
        }
    }
    if (selected.isNull())
        selected = QMediaDevices::defaultAudioOutput();
    if (selected.isNull() && !outputs.isEmpty())
        selected = outputs.first();
    return !selected.isNull() && configure(selected);
}

bool NativeAudioOutput::setDevice(const QString &deviceId) {
    QAudioDevice requested;
    if (!deviceId.isEmpty()) {
        const QByteArray wanted = decodeDeviceId(deviceId);
        for (const QAudioDevice &candidate : QMediaDevices::audioOutputs()) {
            if (candidate.id() == wanted) {
                requested = candidate;
                break;
            }
        }
    }
    if (requested.isNull())
        requested = QMediaDevices::defaultAudioOutput();
    if (requested.isNull())
        return false;
    if (isReady() && requested.id() == m_device.id())
        return true;
    return configure(requested);
}

bool NativeAudioOutput::configure(const QAudioDevice &device) {
    QMutexLocker lock(&m_mutex);
    QAudioFormat chosen;
    // Keep the decoded PCM format stable after LibVLC callbacks are registered.
    // Device switches may change Float/Int16 output storage, but not LibVLC's FL32 input.
    chosen.setSampleRate(m_sampleRate > 0 ? m_sampleRate : 48000);
    chosen.setChannelCount(m_channelCount > 0 ? m_channelCount
                                              : (device.maximumChannelCount() >= 2 ? 2 : 1));
    chosen.setSampleFormat(QAudioFormat::Float);
    if (!device.isFormatSupported(chosen))
        chosen.setSampleFormat(QAudioFormat::Int16);
    if (!device.isFormatSupported(chosen)) {
        if (m_sampleRate > 0 || m_channelCount > 0)
            return false;
        const QAudioFormat preferred = device.preferredFormat();
        if (preferred.sampleFormat() != QAudioFormat::Float
            && preferred.sampleFormat() != QAudioFormat::Int16)
            return false;
        chosen = preferred;
        if (chosen.channelCount() <= 0 || chosen.channelCount() > 2)
            chosen.setChannelCount(2);
        if (!device.isFormatSupported(chosen))
            return false;
    }
    if (chosen.sampleRate() < 8000 || chosen.channelCount() < 1 || chosen.channelCount() > 2)
        return false;

    if (m_sink) {
        m_sink->stop();
        delete m_sink;
        m_sink = nullptr;
    }
    m_ring.clear();
    m_device = device;
    m_format = chosen;
    m_sampleRate = chosen.sampleRate();
    m_channelCount = chosen.channelCount();

    m_selectedDeviceId = encodeDeviceId(device.id());

    m_sink = new QAudioSink(m_device, m_format, this);
    const int bytesPerSample = chosen.sampleFormat() == QAudioFormat::Float ? 4 : 2;
    m_sink->setBufferSize(m_sampleRate * m_channelCount * bytesPerSample / 5);
    m_sink->setVolume(static_cast<qreal>(m_volume) / 100.0);
    m_sink->start(&m_ring);
    if (m_sink->error() != QtAudio::NoError || m_sink->state() == QtAudio::StoppedState) {
        delete m_sink;
        m_sink = nullptr;
        m_sampleRate = 0;
        m_channelCount = 0;
        m_selectedDeviceId.clear();
        return false;
    }
    return true;
}

void NativeAudioOutput::writeFloatSamples(const float *samples, qsizetype frames) {
    if (!samples || frames <= 0)
        return;
    QMutexLocker lock(&m_mutex);
    if (!m_sink || m_sampleRate <= 0 || m_channelCount <= 0)
        return;
    const qsizetype sampleCount = frames * m_channelCount;
    if (m_format.sampleFormat() == QAudioFormat::Float) {
        m_ring.enqueue(reinterpret_cast<const char *>(samples), sampleCount * static_cast<qsizetype>(sizeof(float)));
        return;
    }
    std::vector<qint16> converted(static_cast<std::size_t>(sampleCount));
    for (qsizetype i = 0; i < sampleCount; ++i) {
        const float value = std::clamp(samples[i], -1.0f, 1.0f);
        converted[static_cast<std::size_t>(i)] = static_cast<qint16>(std::lrint(value * 32767.0f));
    }
    m_ring.enqueue(reinterpret_cast<const char *>(converted.data()),
                   sampleCount * static_cast<qsizetype>(sizeof(qint16)));
}

void NativeAudioOutput::setVolume(int volume) {
    QMutexLocker lock(&m_mutex);
    m_volume = std::clamp(volume, 0, 100);
    if (m_sink)
        m_sink->setVolume(static_cast<qreal>(m_volume) / 100.0);
}

void NativeAudioOutput::flush() {
    m_ring.clear();
}

void NativeAudioOutput::suspend() {
    if (!m_sink)
        return;
    if (QThread::currentThread() == thread())
        { QMutexLocker lock(&m_mutex); if (m_sink) m_sink->suspend(); }
    else
        QMetaObject::invokeMethod(this, [this] { QMutexLocker lock(&m_mutex); if (m_sink) m_sink->suspend(); }, Qt::QueuedConnection);
}

void NativeAudioOutput::resume() {
    if (!m_sink)
        return;
    if (QThread::currentThread() == thread())
        { QMutexLocker lock(&m_mutex); if (m_sink) m_sink->resume(); }
    else
        QMetaObject::invokeMethod(this, [this] { QMutexLocker lock(&m_mutex); if (m_sink) m_sink->resume(); }, Qt::QueuedConnection);
}
