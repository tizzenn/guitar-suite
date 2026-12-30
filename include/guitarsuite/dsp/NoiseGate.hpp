#pragma once

#include <algorithm>
#include <cmath>

namespace guitarsuite::dsp {

// Conservative downward expander/gate for preamp input noise. A hysteretic
// envelope detector and smoothed gain floor avoid hard sample-level chopping.
// Threshold/coefficient design happens at a safe settings boundary.
class NoiseGate final {
public:
    struct Settings {
        float thresholdDb = -100.0f; // <= -99.5 dB disables the gate
        float hysteresisDb = 6.0f;
        float detectorAttackMs = 2.0f;
        float detectorReleaseMs = 100.0f;
        float gainAttackMs = 3.0f;
        float gainReleaseMs = 180.0f;
        float floorDb = -60.0f;
    };

    void prepare(double sampleRate) noexcept {
        sampleRate_ = std::isfinite(sampleRate)
            ? std::clamp(sampleRate, 8000.0, 192000.0) : 48000.0;
        setSettings(Settings{});
        reset();
    }

    void setSettings(const Settings& settings) noexcept {
        hysteresisDb_ = finiteClamp(settings.hysteresisDb, 1.0f, 18.0f, 6.0f);
        detectorAttackCoefficient_ = coefficient(
            finiteClamp(settings.detectorAttackMs, 0.5f, 50.0f, 2.0f));
        detectorReleaseCoefficient_ = coefficient(
            finiteClamp(settings.detectorReleaseMs, 10.0f, 1000.0f, 100.0f));
        gainAttackCoefficient_ = coefficient(
            finiteClamp(settings.gainAttackMs, 0.5f, 50.0f, 3.0f));
        gainReleaseCoefficient_ = coefficient(
            finiteClamp(settings.gainReleaseMs, 20.0f, 1500.0f, 180.0f));
        floorGain_ = dbToLinear(finiteClamp(settings.floorDb, -72.0f, -12.0f, -60.0f));
        setThresholdDb(settings.thresholdDb);
    }

    void setThresholdDb(float thresholdDb) noexcept {
        thresholdDb_ = finiteClamp(thresholdDb, -100.0f, -25.0f, -100.0f);
        openThreshold_ = dbToLinear(thresholdDb_);
        closeThreshold_ = dbToLinear(thresholdDb_ - hysteresisDb_);
    }

    void reset() noexcept {
        envelope_ = 0.0f;
        gateOpen_ = thresholdDb_ <= -99.5f;
        gain_ = gateOpen_ ? 1.0f : floorGain_;
    }

    [[nodiscard]] float processSample(float input) noexcept {
        if (!std::isfinite(input)) {
            reset();
            return 0.0f;
        }

        const float level = std::abs(input);
        const float detectorCoefficient = (level > envelope_)
            ? detectorAttackCoefficient_ : detectorReleaseCoefficient_;
        envelope_ = detectorCoefficient * envelope_ +
                    (1.0f - detectorCoefficient) * level;
        if (!std::isfinite(envelope_)) {
            reset();
            return 0.0f;
        }

        if (thresholdDb_ <= -99.5f) {
            gateOpen_ = true;
        } else if (!gateOpen_ && envelope_ >= openThreshold_) {
            gateOpen_ = true;
        } else if (gateOpen_ && envelope_ < closeThreshold_) {
            gateOpen_ = false;
        }

        const float targetGain = gateOpen_ ? 1.0f : floorGain_;
        const float gainCoefficient = (targetGain > gain_)
            ? gainAttackCoefficient_ : gainReleaseCoefficient_;
        gain_ = gainCoefficient * gain_ +
                (1.0f - gainCoefficient) * targetGain;
        if (!std::isfinite(gain_)) {
            reset();
            return 0.0f;
        }

        const float output = input * gain_;
        return std::isfinite(output) ? output : 0.0f;
    }

    [[nodiscard]] float envelope() const noexcept { return envelope_; }
    [[nodiscard]] float gain() const noexcept { return gain_; }
    [[nodiscard]] bool isOpen() const noexcept { return gateOpen_; }

private:
    static float finiteClamp(float value, float minimum, float maximum,
                             float fallback) noexcept {
        return std::isfinite(value) ? std::clamp(value, minimum, maximum) : fallback;
    }

    [[nodiscard]] float coefficient(float timeMs) const noexcept {
        const double seconds = static_cast<double>(timeMs) * 0.001;
        return static_cast<float>(std::exp(-1.0 / (seconds * sampleRate_)));
    }

    [[nodiscard]] static float dbToLinear(float decibels) noexcept {
        return std::pow(10.0f, decibels * 0.05f);
    }

    double sampleRate_ = 48000.0;
    float thresholdDb_ = -100.0f;
    float hysteresisDb_ = 6.0f;
    float openThreshold_ = 0.0f;
    float closeThreshold_ = 0.0f;
    float detectorAttackCoefficient_ = 0.9896f;
    float detectorReleaseCoefficient_ = 0.9998f;
    float gainAttackCoefficient_ = 0.9931f;
    float gainReleaseCoefficient_ = 0.9999f;
    float floorGain_ = 0.001f;
    float envelope_ = 0.0f;
    float gain_ = 1.0f;
    bool gateOpen_ = true;
};

} // namespace guitarsuite::dsp
