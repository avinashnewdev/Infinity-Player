#include "AudioDspProcessor.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

namespace {
int failures = 0;
void expect(bool condition, const char *message) {
    if (!condition) {
        ++failures;
        std::cerr << "FAIL: " << message << '\n';
    }
}
double rms(const std::vector<float> &samples) {
    double sum = 0.0;
    for (float sample : samples)
        sum += static_cast<double>(sample) * sample;
    return samples.empty() ? 0.0 : std::sqrt(sum / samples.size());
}
}

int main() {
    constexpr int sampleRate = 48000;
    constexpr int channels = 2;
    constexpr std::size_t frames = 48000;
    const auto frequencies = AudioDspProcessor::centerFrequencies();
    expect(frequencies.size() == 20, "the native DSP exposes exactly twenty EQ frequency bands");
    expect(AudioDspProcessor::SpectrumCount == 64, "the live analyzer exposes sixty-four independent spectrum bins");
    expect(frequencies.front() == 20.0f && frequencies.back() == 20000.0f,
           "the twenty-band range covers 20 Hz through 20 kHz");

    AudioDspProcessor processor;
    processor.prepare(sampleRate, channels);
    processor.setEnabled(true);
    expect(processor.setBandGain(9, 12.0f), "band gain can be set");
    expect(!processor.setBandGain(20, 4.0f), "out-of-range band index is rejected");
    expect(processor.setBandGain(9, 40.0f) && std::abs(processor.bandGain(9) - 20.0f) < 0.001f,
           "band gain is clamped to the safe positive limit");

    processor.reset();
    processor.setEnabled(true);
    processor.setBandGain(9, 12.0f);
    std::vector<float> tone(frames * channels);
    std::vector<float> processed;
    const float testFrequency = frequencies[9];
    for (std::size_t frame = 0; frame < frames; ++frame) {
        const float value = 0.1f * std::sin(2.0f * 3.14159265358979323846f
                                            * testFrequency * static_cast<float>(frame) / sampleRate);
        tone[frame * 2] = value;
        tone[frame * 2 + 1] = value;
    }
    processed = tone;
    processor.process(processed.data(), frames, channels, false);
    expect(rms(processed) > rms(tone) * 1.2,
           "the twenty-band DSP changes the signal at the selected band centre");

    processor.reset();
    processor.setEnabled(false);
    std::vector<float> bypass = tone;
    processor.process(bypass.data(), frames, channels, false);
    expect(std::abs(rms(bypass) - rms(tone)) < 0.0001,
           "bypass leaves PCM unchanged");

    // Stereo balance remains active when EQ is bypassed, matching the original
    // WebAudio StereoPannerNode behaviour without changing the centre level.
    processor.setStereoBalance(0.0f);
    std::vector<float> centered = tone;
    processor.process(centered.data(), frames, channels, false);
    expect(std::abs(rms(centered) - rms(tone)) < 0.0001,
           "centre stereo balance leaves both channels unchanged");

    processor.setStereoBalance(1.0f);
    std::vector<float> rightOnly = tone;
    processor.process(rightOnly.data(), frames, channels, false);
    double leftPower = 0.0, rightPower = 0.0;
    for (std::size_t frame = 0; frame < frames; ++frame) {
        leftPower += static_cast<double>(rightOnly[frame * 2]) * rightOnly[frame * 2];
        rightPower += static_cast<double>(rightOnly[frame * 2 + 1]) * rightOnly[frame * 2 + 1];
    }
    const double leftRms = std::sqrt(leftPower / frames);
    const double rightRms = std::sqrt(rightPower / frames);
    expect(leftRms < 1.0e-7 && rightRms > 0.06,
           "full-right balance mutes only the left channel");

    processor.setStereoBalance(-1.0f);
    std::vector<float> leftOnly = tone;
    processor.process(leftOnly.data(), frames, channels, false);
    leftPower = 0.0;
    rightPower = 0.0;
    for (std::size_t frame = 0; frame < frames; ++frame) {
        leftPower += static_cast<double>(leftOnly[frame * 2]) * leftOnly[frame * 2];
        rightPower += static_cast<double>(leftOnly[frame * 2 + 1]) * leftOnly[frame * 2 + 1];
    }
    expect(std::sqrt(leftPower / frames) > 0.06
               && std::sqrt(rightPower / frames) < 1.0e-7,
           "full-left balance mutes only the right channel");

    processor.setStereoBalance(2.0f);
    expect(std::abs(processor.stereoBalance() - 1.0f) < 0.001f,
           "stereo balance clamps to the supported range");

    std::vector<float> mono(frames, 0.1f);
    const double monoBefore = rms(mono);
    processor.setStereoBalance(-1.0f);
    processor.process(mono.data(), frames, 1, false);
    expect(std::abs(rms(mono) - monoBefore) < 0.0001,
           "stereo balance leaves mono audio unchanged");

    processor.setStereoBalance(0.0f);
    processor.setPreamp(6.0f);
    expect(std::abs(processor.preamp() - 6.0f) < 0.001f,
           "preamp gain is retained");
    processor.setPreamp(99.0f);
    expect(std::abs(processor.preamp() - 20.0f) < 0.001f,
           "preamp is clamped to the safe positive limit");

    processor.reset();
    processor.setEnabled(false);
    std::vector<float> fftInput(AudioDspProcessor::FftSize * channels);
    const float fftFrequency = 1250.0f;
    for (std::size_t frame = 0; frame < AudioDspProcessor::FftSize; ++frame) {
        const float value = 0.5f * std::sin(2.0f * 3.14159265358979323846f
                                            * fftFrequency * static_cast<float>(frame) / sampleRate);
        fftInput[frame * 2] = value;
        fftInput[frame * 2 + 1] = value;
    }
    AudioDspProcessor::Spectrum spectrum{};
    bool spectrumReady = false;
    processor.process(fftInput.data(), AudioDspProcessor::FftSize, channels, true,
                      &spectrum, &spectrumReady);
    expect(spectrumReady, "FFT produces a spectrum frame after 4096 samples");
    const auto peak = std::max_element(spectrum.begin(), spectrum.end());
    const std::size_t expectedSpectrumBin = static_cast<std::size_t>(std::floor(
        std::log(fftFrequency / 20.0f) / std::log(18000.0f / 20.0f)
        * static_cast<float>(AudioDspProcessor::SpectrumCount)));
    expect(peak != spectrum.end()
               && std::abs(static_cast<long long>(peak - spectrum.begin())
                           - static_cast<long long>(expectedSpectrumBin)) <= 1,
           "FFT maps a 1.25 kHz test tone to the expected logarithmic spectrum bin");

    if (failures == 0) {
        std::cout << "Audio DSP tests passed\n";
        return 0;
    }
    std::cerr << failures << " Audio DSP test(s) failed\n";
    return 1;
}
