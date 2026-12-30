#pragma once

#include <algorithm>
#include <cstddef>

namespace guitarsuite::dsp {

// Allocation-free linear ramp for sample-accurate parameter transitions.
// Call setCurrentAndTargetValue() during setup/reset. Call setTargetValue()
// from the audio thread when applying a new parameter snapshot.
class LinearSmoother final {
public:
    void reset(double sampleRate, double rampSeconds) noexcept {
        if (!(sampleRate > 0.0) || !(rampSeconds > 0.0)) {
            rampLength_ = 0;
            remaining_ = 0;
            current_ = target_;
            step_ = 0.0f;
            return;
        }

        const double requested = sampleRate * rampSeconds;
        rampLength_ = static_cast<std::size_t>(requested < 1.0 ? 1.0 : requested);
        remaining_ = 0;
        current_ = target_;
        step_ = 0.0f;
    }

    void setCurrentAndTargetValue(float value) noexcept {
        current_ = value;
        target_ = value;
        step_ = 0.0f;
        remaining_ = 0;
    }

    void setTargetValue(float value) noexcept {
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
