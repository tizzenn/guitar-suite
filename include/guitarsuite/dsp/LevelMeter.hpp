#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace guitarsuite::dsp {

// Allocation-free peak/RMS telemetry for audio-path diagnostics.
// Configure outside the per-sample loop; processing is bounded and noexcept.
// The live values are audio-thread owned: publish snapshots through a
// host-approved lock-free mechanism before reading them from another thread.
class LevelMeter final {
public:
    struct Settings {
        float peakReleaseMs = 250.0f;
        float rmsWindowMs = 300.0f;
    };

    void prepare(double sampleRate) noexcept {
        sampleRate_ = std::isfinite(sampleRate)
            ? std::clamp(sampleRate, 8000.0, 192000.0) : 48000.0;
        setSettings(Settings{});
        reset();
    }

    void setSettings(const Settings& settings) noexcept {
        const float peakReleaseMs = finiteClamp(
            settings.peakReleaseMs, 20.0f, 2000.0f, 250.0f);
        const float rmsWindowMs = finiteClamp(
            settings.rmsWindowMs, 20.0f, 3000.0f, 300.0f);
        peakReleaseCoefficient_ = coefficient(peakReleaseMs);
        rmsCoefficient_ = coefficient(rmsWindowMs);
    }

    void reset() noexcept {
        peak_ = 0.0f;
        meanSquare_ = 0.0f;
    }

    void processSample(float input) noexcept {
        const float sample = std::isfinite(input) ? input : 0.0f;
        const float magnitude = std::abs(sample);
        if (magnitude >= peak_)
            peak_ = magnitude;
        else
            peak_ *= peakReleaseCoefficient_;

        meanSquare_ = rmsCoefficient_ * meanSquare_ +
                      (1.0f - rmsCoefficient_) * sample * sample;
        if (!std::isfinite(peak_) || !std::isfinite(meanSquare_)) {
            reset();
            return;
        }
        meanSquare_ = std::max(0.0f, meanSquare_);
    }

    void processBlock(const float* samples, std::size_t count) noexcept {
        if (samples == nullptr)
            return;
        for (std::size_t i = 0; i < count; ++i)
            processSample(samples[i]);
    }

    [[nodiscard]] float peakLinear() const noexcept { return peak_; }
    [[nodiscard]] float rmsLinear() const noexcept {
        return std::sqrt(std::max(0.0f, meanSquare_));
    }

    [[nodiscard]] float peakDb() const noexcept { return toDb(peakLinear()); }
    [[nodiscard]] float rmsDb() const noexcept { return toDb(rmsLinear()); }

private:
    static float finiteClamp(float value, float minimum, float maximum,
                             float fallback) noexcept {
        return std::isfinite(value) ? std::clamp(value, minimum, maximum) : fallback;
    }

    [[nodiscard]] float coefficient(float timeMs) const noexcept {
        const double seconds = static_cast<double>(timeMs) * 0.001;
        return static_cast<float>(std::exp(-1.0 / (seconds * sampleRate_)));
    }

    [[nodiscard]] static float toDb(float linear) noexcept {
        return 20.0f * std::log10(std::max(linear, 1.0e-6f));
    }

    double sampleRate_ = 48000.0;
    float peakReleaseCoefficient_ = 0.9999f;
    float rmsCoefficient_ = 0.9999f;
    float peak_ = 0.0f;
    float meanSquare_ = 0.0f;
};

} // namespace guitarsuite::dsp
