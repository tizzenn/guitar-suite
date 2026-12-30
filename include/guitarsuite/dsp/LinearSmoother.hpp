#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace guitarsuite::dsp {

// Allocation-free linear ramp for sample-accurate parameter transitions.
// Invalid numeric inputs are replaced with the current/neutral value.
class LinearSmoother final {
public:
    void reset(double sampleRate, double rampSeconds) noexcept {
        constexpr double kMaximumSampleRate = 768000.0;
        constexpr double kMaximumRampSeconds = 10.0;

        if (!std::isfinite(sampleRate) || !std::isfinite(rampSeconds) ||
            sampleRate <= 0.0 || rampSeconds <= 0.0) {
            rampLength_ = 0;
            remaining_ = 0;
            current_ = target_;
            step_ = 0.0f;
            return;
        }

        const double boundedRate = std::clamp(sampleRate, 1.0, kMaximumSampleRate);
        const double boundedTime = std::clamp(rampSeconds, 0.0, kMaximumRampSeconds);
        const double requested = boundedRate * boundedTime;
        rampLength_ = static_cast<std::size_t>(std::max(1.0, requested));
        remaining_ = 0;
        current_ = target_;
        step_ = 0.0f;
    }

    void setCurrentAndTargetValue(float value) noexcept {
        const float safeValue = std::isfinite(value) ? value : 0.0f;
        current_ = safeValue;
        target_ = safeValue;
        step_ = 0.0f;
        remaining_ = 0;
    }

    void setTargetValue(float value) noexcept {
        if (!std::isfinite(value)) {
            value = 0.0f;
        }
        if (value == target_) {
            return;
        }
        target_ = value;
        if (rampLength_ == 0) {
            current_ = target_;
            remaining_ = 0;
            step_ = 0.0f;
            return;
        }
        remaining_ = rampLength_;
        step_ = (target_ - current_) / static_cast<float>(remaining_);
    }

    [[nodiscard]] float getNextValue() noexcept {
        if (remaining_ > 0) {
            current_ += step_;
            --remaining_;
            if (remaining_ == 0) {
                current_ = target_;
                step_ = 0.0f;
            }
        }
        return current_;
    }

    [[nodiscard]] float getCurrentValue() const noexcept { return current_; }
    [[nodiscard]] float getTargetValue() const noexcept { return target_; }
    [[nodiscard]] bool isSmoothing() const noexcept { return remaining_ != 0; }

private:
    float current_{0.0f};
    float target_{0.0f};
    float step_{0.0f};
    std::size_t rampLength_{0};
    std::size_t remaining_{0};
};

} // namespace guitarsuite::dsp
