#pragma once

#include <QByteArray>
#include <QIODevice>
#include <QMutex>
#include <QMutexLocker>
#include <algorithm>
#include <cstring>

class AudioPcmRingBuffer final : public QIODevice {
public:
    explicit AudioPcmRingBuffer(qsizetype capacityBytes = 1024 * 1024, QObject *parent = nullptr)
        : QIODevice(parent), m_buffer(qMax<qsizetype>(capacityBytes, 64 * 1024), Qt::Uninitialized) {
        open(QIODevice::ReadOnly);
    }

    void clear() {
        QMutexLocker lock(&m_mutex);
        m_readPosition = 0;
        m_writePosition = 0;
        m_size = 0;
    }

    void enqueue(const char *source, qsizetype byteCount) {
        if (!source || byteCount <= 0)
            return;
        QMutexLocker lock(&m_mutex);
        const qsizetype capacity = m_buffer.size();
        if (byteCount >= capacity) {
            source += byteCount - capacity;
            byteCount = capacity;
            m_readPosition = 0;
            m_writePosition = 0;
            m_size = 0;
        }
        const qsizetype overflow = qMax<qsizetype>(0, m_size + byteCount - capacity);
        if (overflow > 0) {
            m_readPosition = (m_readPosition + overflow) % capacity;
            m_size -= overflow;
        }
        const qsizetype firstPart = qMin(byteCount, capacity - m_writePosition);
        std::memcpy(m_buffer.data() + m_writePosition, source, static_cast<std::size_t>(firstPart));
        const qsizetype secondPart = byteCount - firstPart;
        if (secondPart > 0)
            std::memcpy(m_buffer.data(), source + firstPart, static_cast<std::size_t>(secondPart));
        m_writePosition = (m_writePosition + byteCount) % capacity;
        m_size += byteCount;
        lock.unlock();
        emit readyRead();
    }

    bool isSequential() const override { return true; }

    qint64 bytesAvailable() const override {
        QMutexLocker lock(&m_mutex);
        return static_cast<qint64>(m_size) + QIODevice::bytesAvailable();
    }

protected:
    qint64 readData(char *destination, qint64 maxSize) override {
        if (!destination || maxSize <= 0)
            return 0;
        QMutexLocker lock(&m_mutex);
        const qsizetype requested = static_cast<qsizetype>(maxSize);
        const qsizetype available = qMin(requested, m_size);
        const qsizetype capacity = m_buffer.size();
        const qsizetype firstPart = qMin(available, capacity - m_readPosition);
        if (firstPart > 0)
            std::memcpy(destination, m_buffer.constData() + m_readPosition, static_cast<std::size_t>(firstPart));
        const qsizetype secondPart = available - firstPart;
        if (secondPart > 0)
            std::memcpy(destination + firstPart, m_buffer.constData(), static_cast<std::size_t>(secondPart));
        // Return only bytes actually queued. Zero-filling short sequential reads can
        // leave stale silence in QIODevice's internal read-ahead buffer.
        m_readPosition = (m_readPosition + available) % capacity;
        m_size -= available;
        return static_cast<qint64>(available);
    }

    qint64 writeData(const char *, qint64) override { return -1; }

private:
    mutable QMutex m_mutex;
    QByteArray m_buffer;
    qsizetype m_readPosition = 0;
    qsizetype m_writePosition = 0;
    qsizetype m_size = 0;
};
