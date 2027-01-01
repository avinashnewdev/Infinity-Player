#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <mutex>

class AudioDspProcessor final {
public:
    static constexpr std::size_t BandCount = 20;
    static constexpr std::size_t SpectrumCount = 64;
    static constexpr std::size_t FftSize = 4096;
    using Spectrum = std::array<float, SpectrumCount>;

    AudioDspProcessor() {
        m_gains.fill(0.0f);
        prepare(48000, 2);
    }

    static constexpr std::array<float, BandCount> centerFrequencies() {
        return {20.0f, 31.5f, 50.0f, 80.0f, 125.0f, 200.0f, 315.0f, 500.0f,
                800.0f, 1250.0f, 2000.0f, 3150.0f, 5000.0f, 6300.0f, 8000.0f,
                10000.0f, 12500.0f, 16000.0f, 18000.0f, 20000.0f};
    }

    void prepare(int sampleRate, int channels) {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_sampleRate = std::max(8000, sampleRate);
        m_channels = std::clamp(channels, 1, 2);
        for (std::size_t i = 0; i < BandCount; ++i)
            updateCoefficients(i);
        m_smoothedSpectrum.fill(0.0f);
        m_fftCursor = 0;
        m_spectrumReady = false;
        for (auto &channel : m_filters)
            for (auto &filter : channel)
                filter.reset();
    }

    void setEnabled(bool enabled) {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_enabled = enabled;
    }

    bool isEnabled() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_enabled;
    }

    bool setBandGain(std::size_t index, float gainDb) {
        if (index >= BandCount || !std::isfinite(gainDb))
            return false;
        std::lock_guard<std::mutex> lock(m_mutex);
        m_gains[index] = std::clamp(gainDb, -20.0f, 20.0f);
        updateCoefficients(index);
        return true;
    }

    float bandGain(std::size_t index) const {
        if (index >= BandCount)
            return 0.0f;
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_gains[index];
    }

    // Balance follows the original Music Settings pan control. Positive values
    // favour the right channel; negative values favour the left. The untouched
    // channel remains at unity gain so the centre position does not reduce level.
    void setStereoBalance(float balance) {
        if (!std::isfinite(balance))
            return;
        std::lock_guard<std::mutex> lock(m_mutex);
        m_stereoBalance = std::clamp(balance, -1.0f, 1.0f);
    }

    float stereoBalance() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_stereoBalance;
    }

    void setPreamp(float gainDb) {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_preampDb = std::isfinite(gainDb) ? std::clamp(gainDb, -20.0f, 20.0f) : 0.0f;
    }

    float preamp() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_preampDb;
    }

    void reset() {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_preampDb = 0.0f;
        m_gains.fill(0.0f);
        for (std::size_t i = 0; i < BandCount; ++i)
            updateCoefficients(i);
        for (auto &channel : m_filters)
            for (auto &filter : channel)
                filter.reset();
    }

    // Processes interleaved normalized float PCM in-place.
    void process(float *interleaved, std::size_t frames, int channels,
                 bool collectSpectrum, Spectrum *spectrumOut = nullptr,
                 bool *spectrumReady = nullptr) {
        if (spectrumReady)
            *spectrumReady = false;
        if (!interleaved || frames == 0 || channels <= 0)
            return;

        std::lock_guard<std::mutex> lock(m_mutex);
        const int activeChannels = std::clamp(channels, 1, 2);
        const double preamp = m_enabled
            ? std::pow(10.0, static_cast<double>(m_preampDb) / 20.0) : 1.0;
        const double leftBalanceGain = m_stereoBalance > 0.0f
            ? 1.0 - static_cast<double>(m_stereoBalance) : 1.0;
        const double rightBalanceGain = m_stereoBalance < 0.0f
            ? 1.0 + static_cast<double>(m_stereoBalance) : 1.0;

        for (std::size_t frame = 0; frame < frames; ++frame) {
            double mono = 0.0;
            for (int channel = 0; channel < activeChannels; ++channel) {
                const std::size_t sampleIndex = frame * static_cast<std::size_t>(channels)
                                              + static_cast<std::size_t>(channel);
                double value = std::clamp(static_cast<double>(interleaved[sampleIndex]), -1.0, 1.0);
                if (m_enabled) {
                    value *= preamp;
                    for (std::size_t band = 0; band < BandCount; ++band)
                        value = m_filters[channel][band].process(value, channel);
                }
                if (activeChannels == 2) {
                    if (channel == 0)
                        value *= leftBalanceGain;
                    else if (channel == 1)
                        value *= rightBalanceGain;
                }
                value = std::clamp(value, -1.0, 1.0);
                interleaved[sampleIndex] = static_cast<float>(value);
                mono += value;
            }
            mono /= static_cast<double>(activeChannels);

            if (collectSpectrum) {
                m_fftInput[m_fftCursor++] = static_cast<float>(mono);
                if (m_fftCursor == FftSize) {
                    calculateSpectrum();
                    m_fftCursor = 0;
                    m_spectrumReady = true;
                }
            }
        }

        if (collectSpectrum && m_spectrumReady && spectrumOut) {
            *spectrumOut = m_smoothedSpectrum;
            if (spectrumReady)
                *spectrumReady = true;
            m_spectrumReady = false;
        }
    }

private:
    struct Biquad {
        double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;
        double x1[2]{0.0, 0.0}, x2[2]{0.0, 0.0};
        double y1[2]{0.0, 0.0}, y2[2]{0.0};

        double process(double input, int channel) {
            const double output = b0 * input + b1 * x1[channel] + b2 * x2[channel]
                                - a1 * y1[channel] - a2 * y2[channel];
            x2[channel] = x1[channel];
            x1[channel] = input;
            y2[channel] = y1[channel];
            y1[channel] = std::isfinite(output) ? output : 0.0;
            return y1[channel];
        }

        void reset() {
            for (int channel = 0; channel < 2; ++channel)
                x1[channel] = x2[channel] = y1[channel] = y2[channel] = 0.0;
        }
    };

    void updateCoefficients(std::size_t index) {
        constexpr double q = 2.0;
        const double frequency = std::min<double>(centerFrequencies()[index], m_sampleRate * 0.475);
        const double amplitude = std::pow(10.0, static_cast<double>(m_gains[index]) / 40.0);
        const double omega = 2.0 * 3.14159265358979323846 * frequency / m_sampleRate;
        const double cosine = std::cos(omega);
        const double alpha = std::sin(omega) / (2.0 * q);
        const double a0 = 1.0 + alpha / amplitude;
        Biquad &filter = m_filters[0][index];
        filter.b0 = (1.0 + alpha * amplitude) / a0;
        filter.b1 = (-2.0 * cosine) / a0;
        filter.b2 = (1.0 - alpha * amplitude) / a0;
        filter.a1 = (-2.0 * cosine) / a0;
        filter.a2 = (1.0 - alpha / amplitude) / a0;
        for (int channel = 1; channel < 2; ++channel) {
            m_filters[channel][index].b0 = filter.b0;
            m_filters[channel][index].b1 = filter.b1;
            m_filters[channel][index].b2 = filter.b2;
            m_filters[channel][index].a1 = filter.a1;
            m_filters[channel][index].a2 = filter.a2;
        }
    }

    void calculateSpectrum() {
        using Complex = std::complex<double>;
        std::array<Complex, FftSize> bins{};
        constexpr double pi = 3.14159265358979323846;
        for (std::size_t i = 0; i < FftSize; ++i) {
            const double window = 0.5 - 0.5 * std::cos(2.0 * pi * i / (FftSize - 1));
            bins[i] = Complex(static_cast<double>(m_fftInput[i]) * window, 0.0);
        }

        for (std::size_t i = 1, j = 0; i < FftSize; ++i) {
            std::size_t bit = FftSize >> 1;
            for (; j & bit; bit >>= 1)
                j ^= bit;
            j ^= bit;
            if (i < j)
                std::swap(bins[i], bins[j]);
        }

        for (std::size_t length = 2; length <= FftSize; length <<= 1) {
            const double angle = -2.0 * pi / static_cast<double>(length);
            const Complex root(std::cos(angle), std::sin(angle));
            for (std::size_t start = 0; start < FftSize; start += length) {
                Complex factor(1.0, 0.0);
                for (std::size_t offset = 0; offset < length / 2; ++offset) {
                    const Complex even = bins[start + offset];
                    const Complex odd = factor * bins[start + offset + length / 2];
                    bins[start + offset] = even + odd;
                    bins[start + offset + length / 2] = even - odd;
                    factor *= root;
                }
            }
        }

        const double binHz = static_cast<double>(m_sampleRate) / FftSize;
        constexpr double minFrequency = 20.0;
        const double maxFrequency = std::min(18000.0, static_cast<double>(m_sampleRate) * 0.475);
        const double logRange = std::log(maxFrequency / minFrequency);
        for (std::size_t band = 0; band < SpectrumCount; ++band) {
            const double lowHz = minFrequency * std::exp(
                logRange * static_cast<double>(band) / static_cast<double>(SpectrumCount));
            const double highHz = minFrequency * std::exp(
                logRange * static_cast<double>(band + 1) / static_cast<double>(SpectrumCount));
            const std::size_t firstBin = std::clamp<std::size_t>(
                static_cast<std::size_t>(std::floor(lowHz / binHz)), 1, FftSize / 2 - 1);
            const std::size_t lastBin = std::clamp<std::size_t>(
                static_cast<std::size_t>(std::ceil(highHz / binHz)), firstBin, FftSize / 2 - 1);
            double power = 0.0;
            std::size_t count = 0;
            for (std::size_t bin = firstBin; bin <= lastBin; ++bin) {
                power += std::norm(bins[bin]);
                ++count;
            }
            const double amplitude = count ? std::sqrt(power / count) * (4.0 / FftSize) : 0.0;
            const double db = amplitude > 1.0e-7 ? 20.0 * std::log10(amplitude) : -140.0;
            const float level = static_cast<float>(std::clamp((db + 60.0) / 60.0, 0.0, 1.0));
            const float previous = m_smoothedSpectrum[band];
            const float smoothed = level > previous
                ? previous * 0.32f + level * 0.68f
                : previous * 0.84f;
            m_smoothedSpectrum[band] = smoothed < 0.003f ? 0.0f : smoothed;
        }
    }

    mutable std::mutex m_mutex;
    std::array<float, BandCount> m_gains{};
    std::array<std::array<Biquad, BandCount>, 2> m_filters{};
    std::array<float, FftSize> m_fftInput{};
    Spectrum m_smoothedSpectrum{};
    std::size_t m_fftCursor = 0;
    int m_sampleRate = 48000;
    int m_channels = 2;
    float m_preampDb = 0.0f;
    float m_stereoBalance = 0.0f;
    bool m_enabled = false;
    bool m_spectrumReady = false;
};
