#pragma once

#include <algorithm>
#include <cmath>

namespace guitarsuite::dsp {

// Lightweight supply-sag / power-stage envelope prototype. It models the
// slow level-dependent gain reduction associated with a loaded supply; it is
// not a valve circuit, output transformer, speaker-load or phase-inverter model.
// Coefficients are configured outside the sample loop.
class PowerStageSag final {
public:
    struct Settings {
        float amount = 0.22f;       // 0 = disabled, 1 = strong dynamic droop
        float attackMs = 12.0f;
        float releaseMs = 120.0f;
    };

    void prepare(double sampleRate) noexcept {
        sampleRate_ = std::isfinite(sampleRate)
            ? std::clamp(sampleRate, 8000.0, 192000.0) : 48000.0;
        setSettings(Settings{});
        reset();
    }

    void setSettings(const Settings& settings) noexcept {
        amount_ = finiteClamp(settings.amount, 0.0f, 0.85f, 0.22f);
        attackCoefficient_ = envelopeCoefficient(
            finiteClamp(settings.attackMs, 1.0f, 100.0f, 12.0f));
        releaseCoefficient_ = envelopeCoefficient(
            finiteClamp(settings.releaseMs, 10.0f, 1000.0f, 120.0f));
    }

    void reset() noexcept {
        envelope_ = 0.0f;
    }

    [[nodiscard]] float processSample(float input) noexcept {
        if (!std::isfinite(input)) {
            reset();
            return 0.0f;
        }

        const float level = std::abs(input);
        const float coefficient = (level > envelope_)
            ? attackCoefficient_ : releaseCoefficient_;
        envelope_ = coefficient * envelope_ + (1.0f - coefficient) * level;
        if (!std::isfinite(envelope_)) {
            reset();
            return 0.0f;
        }

        // Supply droop is bounded to avoid a runaway or near-silent state.
        const float supplyGain = std::clamp(1.0f - amount_ * envelope_, 0.4f, 1.0f);
        const float output = input * supplyGain;
        return std::isfinite(output) ? output : 0.0f;
    }

    [[nodiscard]] float envelope() const noexcept { return envelope_; }

private:
    static float finiteClamp(float value, float minimum, float maximum,
                             float fallback) noexcept {
        return std::isfinite(value) ? std::clamp(value, minimum, maximum) : fallback;
    }

    [[nodiscard]] float envelopeCoefficient(float timeMs) const noexcept {
        const double seconds = static_cast<double>(timeMs) * 0.001;
        return static_cast<float>(std::exp(-1.0 / (seconds * sampleRate_)));
    }

    double sampleRate_ = 48000.0;
    float amount_ = 0.22f;
    float attackCoefficient_ = 0.9983f;
    float releaseCoefficient_ = 0.9998f;
    float envelope_ = 0.0f;
};

} // namespace guitarsuite::dsp
