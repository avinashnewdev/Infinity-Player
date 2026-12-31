#pragma once

#include "AudioPcmRingBuffer.h"

#include <QAudioDevice>
#include <QAudioFormat>
#include <QAudioSink>
#include <QMediaDevices>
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
    bool isReady() const noexcept { return m_sink && m_sampleRate > 0 && m_channelCount > 0; }
    QString selectedDeviceId() const;
    QVector<QPair<QString, QString>> devices() const;
    const char *vlcSampleFormat() const noexcept { return m_vlcSampleFormat; }
    int sampleRate() const noexcept { return m_sampleRate; }
    int channelCount() const noexcept { return m_channelCount; }
    QAudioFormat::SampleFormat sampleFormat() const noexcept { return m_format.sampleFormat(); }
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
    const char *m_vlcSampleFormat = "FL32";
    int m_sampleRate = 0;
    int m_channelCount = 0;
    int m_volume = 80;
    QString m_selectedDeviceId;
};
