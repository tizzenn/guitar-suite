#pragma once

#include "SoftSaturator.hpp"

#include <algorithm>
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

    void setMode(SaturationMode mode, int smoothingSamples = 720) noexcept {
        firstCurve_.setTarget(mode, smoothingSamples);
    }

    // Optional second nonlinear gain stage, kept inside the same 2x domain
    // so it adds no extra host-rate latency. Activation, Drive and curve
    // transitions are ramped over a bounded number of host samples.
    void setSecondStage(float drive, SaturationMode mode,
                        int smoothingSamples = 720) noexcept {
        const float safeDrive = std::isfinite(drive)
            ? std::clamp(drive, 0.0f, 16.0f) : 0.0f;
        const int samples = std::clamp(smoothingSamples, 1, 8192);
        if (safeDrive > 0.0f && secondStageMixTarget_ <= 0.0f)
            secondStageDriveCurrent_ = safeDrive;
        secondStageDriveTarget_ = safeDrive;
        secondStageDriveStep_ =
            (secondStageDriveTarget_ - secondStageDriveCurrent_) /
            static_cast<float>(samples);
        secondStageMixTarget_ = safeDrive > 0.0f ? 1.0f : 0.0f;
        secondStageMixStep_ =
            (secondStageMixTarget_ - secondStageMix_) /
            static_cast<float>(samples);
        secondStageTransitionRemaining_ = samples;
        secondCurve_.setTarget(mode, samples);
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
        float shapedEven = firstCurve_.process(even, drive);
        if (secondStageMixTarget_ > 0.0f || secondStageMix_ > 0.0f) {
            const float second = secondCurve_.process(
                shapedEven, secondStageDriveCurrent_);
            shapedEven += (second - shapedEven) * secondStageMix_;
        }
        const float output = firPush(decimationHistory_, decimationPosition_,
                                     shapedEven);

        const float odd = firPush(interpolationHistory_, interpolationPosition_, 0.0f);
        float shapedOdd = firstCurve_.process(odd, drive);
        if (secondStageMixTarget_ > 0.0f || secondStageMix_ > 0.0f) {
            const float second = secondCurve_.process(
                shapedOdd, secondStageDriveCurrent_);
            shapedOdd += (second - shapedOdd) * secondStageMix_;
        }
        (void)firPush(decimationHistory_, decimationPosition_, shapedOdd);

        firstCurve_.advance();
        secondCurve_.advance();
        advanceSecondStage();
        return output;
    }

private:
    class CurveMorph final {
    public:
        CurveMorph() noexcept {
            weights_[0] = 1.0f;
            targetWeights_[0] = 1.0f;
        }

        void setTarget(SaturationMode mode, int smoothingSamples) noexcept {
            if (mode == targetMode_)
                return;
            targetMode_ = mode;
            const int samples = std::clamp(smoothingSamples, 1, 8192);
            const std::size_t targetIndex = indexFor(mode);
            for (std::size_t i = 0; i < weights_.size(); ++i) {
                targetWeights_[i] = (i == targetIndex) ? 1.0f : 0.0f;
                steps_[i] = (targetWeights_[i] - weights_[i]) /
                            static_cast<float>(samples);
            }
            remaining_ = samples;
        }

        [[nodiscard]] float process(float input, float drive) const noexcept {
            if (remaining_ == 0)
                return SoftSaturator::processSample(input, drive, targetMode_);
            float output = 0.0f;
            for (std::size_t i = 0; i < weights_.size(); ++i) {
                if (weights_[i] > 1.0e-6f)
                    output += weights_[i] * SoftSaturator::processSample(
                        input, drive, modeFor(i));
            }
            return output;
        }

        void advance() noexcept {
            if (remaining_ <= 0)
                return;
            for (std::size_t i = 0; i < weights_.size(); ++i)
                weights_[i] += steps_[i];
            --remaining_;
            if (remaining_ == 0)
                weights_ = targetWeights_;
        }

    private:
        [[nodiscard]] static constexpr std::size_t indexFor(
            SaturationMode mode) noexcept {
            switch (mode) {
            case SaturationMode::Symmetric: return 0;
            case SaturationMode::Asymmetric: return 1;
            case SaturationMode::Harder: return 2;
            }
            return 0;
        }

        [[nodiscard]] static constexpr SaturationMode modeFor(
            std::size_t index) noexcept {
            constexpr std::array<SaturationMode, 3> modes{
                SaturationMode::Symmetric,
                SaturationMode::Asymmetric,
                SaturationMode::Harder
            };
            return modes[index];
        }

        std::array<float, 3> weights_{};
        std::array<float, 3> targetWeights_{};
        std::array<float, 3> steps_{};
        SaturationMode targetMode_ = SaturationMode::Symmetric;
        int remaining_ = 0;
    };

    void advanceSecondStage() noexcept {
        if (secondStageTransitionRemaining_ <= 0)
            return;
        secondStageDriveCurrent_ += secondStageDriveStep_;
        secondStageMix_ += secondStageMixStep_;
        --secondStageTransitionRemaining_;
        if (secondStageTransitionRemaining_ == 0) {
            secondStageDriveCurrent_ = secondStageDriveTarget_;
            secondStageMix_ = secondStageMixTarget_;
        }
    }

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

    CurveMorph firstCurve_;
    CurveMorph secondCurve_{};
    float secondStageDriveCurrent_ = 0.0f;
    float secondStageDriveTarget_ = 0.0f;
    float secondStageDriveStep_ = 0.0f;
    float secondStageMix_ = 0.0f;
    float secondStageMixTarget_ = 0.0f;
    float secondStageMixStep_ = 0.0f;
    int secondStageTransitionRemaining_ = 0;
    std::array<float, 31> interpolationHistory_{};
    std::array<float, 31> decimationHistory_{};
    std::array<float, latencySamples> dryDelay_{};
    std::size_t interpolationPosition_ = 0;
    std::size_t decimationPosition_ = 0;
    std::size_t dryPosition_ = 0;
};

} // namespace guitarsuite::dsp
