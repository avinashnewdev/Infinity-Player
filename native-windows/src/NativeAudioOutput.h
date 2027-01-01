#pragma once

#include "AudioPcmRingBuffer.h"

#include <QAudioDevice>
#include <QAudioFormat>
#include <QAudioSink>
#include <QMediaDevices>
#include <QMutex>
#include <QObject>
#include <QPair>
#include <QString>
#include <QVector>

class NativeAudioOutput final : public QObject {
public:
    explicit NativeAudioOutput(QObject *parent = nullptr);
    ~NativeAudioOutput() override;

    bool start(const QString &deviceId = QString());
    bool setDevice(const QString &deviceId);
    bool isReady() const noexcept;
    QString selectedDeviceId() const;
    QVector<QPair<QString, QString>> devices() const;
    const char *vlcSampleFormat() const noexcept { return "FL32"; }
    int sampleRate() const noexcept;
    int channelCount() const noexcept;
    QAudioFormat::SampleFormat sampleFormat() const noexcept;
    void writeFloatSamples(const float *samples, qsizetype frames);
    void setVolume(int volume);
    void flush();
    void suspend();
    void resume();

private:
    static QString encodeDeviceId(const QByteArray &id);
    static QByteArray decodeDeviceId(const QString &id);
    bool configure(const QAudioDevice &device);

    AudioPcmRingBuffer m_ring;
    QAudioDevice m_device;
    QAudioFormat m_format;
    QAudioSink *m_sink = nullptr;
    mutable QMutex m_mutex;
    int m_sampleRate = 0;
    int m_channelCount = 0;
    int m_volume = 80;
    QString m_selectedDeviceId;
};
