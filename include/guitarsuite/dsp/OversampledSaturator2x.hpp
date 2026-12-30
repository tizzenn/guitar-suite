#pragma once

#include "SoftSaturator.hpp"

#include <array>
#include <cstddef>
#include <cmath>

namespace guitarsuite::dsp {

// 2x oversampled nonlinear stage. A 31-tap Blackman-windowed half-band
// low-pass is used for interpolation and decimation. The combined linear
// phase delay is 30 samples at 2x rate = 15 samples at the host rate.
// Fixed-size state only: no allocation or locking in processSample().
class OversampledSaturator2x final {
public:
    static constexpr int latencySamples = 15;

    void setMode(SaturationMode mode) noexcept { mode_ = mode; }

    // Optional second nonlinear gain stage, kept inside the same 2x domain
    // so it adds no extra host-rate latency. Zero disables it entirely.
    void setSecondStage(float drive, SaturationMode mode) noexcept {
        secondStageDrive_ = std::isfinite(drive)
            ? std::clamp(drive, 0.0f, 16.0f) : 0.0f;
        secondStageMode_ = mode;
    }

    void reset() noexcept {
        interpolationHistory_.fill(0.0f);
        decimationHistory_.fill(0.0f);
        dryDelay_.fill(0.0f);
        interpolationPosition_ = 0;
        decimationPosition_ = 0;
        dryPosition_ = 0;
    }

    [[nodiscard]] float processSample(float input, float drive,
                                      float& delayedDry) noexcept {
        const float safeInput = std::isfinite(input) ? input : 0.0f;
        delayedDry = dryDelay_[dryPosition_];
        dryDelay_[dryPosition_] = safeInput;
        dryPosition_ = (dryPosition_ + 1) % dryDelay_.size();

        // Insert a zero between host-rate samples; the interpolation filter
        // has gain 2 to restore unity DC gain after zero stuffing.
        const float even = firPush(interpolationHistory_, interpolationPosition_,
                                   safeInput * 2.0f);
        float shapedEven = SoftSaturator::processSample(even, drive, mode_);
        if (secondStageDrive_ > 0.0f)
            shapedEven = SoftSaturator::processSample(
                shapedEven, secondStageDrive_, secondStageMode_);
        const float output = firPush(decimationHistory_, decimationPosition_,
                                     shapedEven);

        const float odd = firPush(interpolationHistory_, interpolationPosition_, 0.0f);
        float shapedOdd = SoftSaturator::processSample(odd, drive, mode_);
        if (secondStageDrive_ > 0.0f)
            shapedOdd = SoftSaturator::processSample(
                shapedOdd, secondStageDrive_, secondStageMode_);
        (void)firPush(decimationHistory_, decimationPosition_, shapedOdd);

        return output;
    }

private:
    static constexpr std::array<float, 31> coefficients_{
        0.0f, 0.0f, 0.0004103229f, 0.0f, -0.0022302855f, 0.0f,
        0.0071008571f, 0.0f, -0.0179170304f, 0.0f, 0.0401074177f, 0.0f,
        -0.0901069221f, 0.0f, 0.3126333216f, 0.5000046375f,
        0.3126333216f, 0.0f, -0.0901069221f, 0.0f, 0.0401074177f, 0.0f,
        -0.0179170304f, 0.0f, 0.0071008571f, 0.0f, -0.0022302855f, 0.0f,
        0.0004103229f, 0.0f, 0.0f
    };

    static float firPush(std::array<float, 31>& history, std::size_t& position,
                         float input) noexcept {
        history[position] = input;
        float output = 0.0f;
        std::size_t index = position;
        for (std::size_t tap = 0; tap < coefficients_.size(); ++tap) {
            output += coefficients_[tap] * history[index];
            index = (index == 0) ? history.size() - 1 : index - 1;
        }
        position = (position + 1) % history.size();
        return output;
    }

    SaturationMode mode_ = SaturationMode::Symmetric;
    SaturationMode secondStageMode_ = SaturationMode::Asymmetric;
    float secondStageDrive_ = 0.0f;
    std::array<float, 31> interpolationHistory_{};
    std::array<float, 31> decimationHistory_{};
    std::array<float, latencySamples> dryDelay_{};
    std::size_t interpolationPosition_ = 0;
    std::size_t decimationPosition_ = 0;
    std::size_t dryPosition_ = 0;
};

} // namespace guitarsuite::dsp
