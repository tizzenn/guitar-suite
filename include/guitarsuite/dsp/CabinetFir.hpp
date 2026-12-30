#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace guitarsuite::dsp {

// Bounded, time-domain cabinet FIR foundation. The IR is copied/configured
// outside the audio callback; processSample() performs no allocation or locks.
// 512 taps are deliberately a prototype/short-response limit, not a claim
// that this is a full-length commercial cabinet IR convolution engine.
class CabinetFir final {
public:
    static constexpr std::size_t maxTaps = 512;

    CabinetFir() noexcept { clear(); }

    // Copies a mono IR into fixed storage. Returns false for invalid input.
    // Passing nullptr or zero taps restores the identity response.
    [[nodiscard]] bool setImpulseResponse(const float* impulse,
                                          std::size_t tapCount) noexcept {
        if (impulse == nullptr || tapCount == 0) {
            clear();
            return true;
        }
        if (tapCount > maxTaps) return false;
        for (std::size_t i = 0; i < tapCount; ++i) {
            if (!std::isfinite(impulse[i])) return false;
        }

        coefficients_.fill(0.0f);
        std::copy_n(impulse, tapCount, coefficients_.begin());
        tapCount_ = tapCount;
        reset();
        return true;
    }

    void clear() noexcept {
        coefficients_.fill(0.0f);
        coefficients_[0] = 1.0f;
        tapCount_ = 1;
        reset();
    }

    void reset() noexcept {
        history_.fill(0.0f);
        writePosition_ = 0;
    }

    [[nodiscard]] float processSample(float input) noexcept {
        const float safeInput = std::isfinite(input) ? input : 0.0f;
        history_[writePosition_] = safeInput;
        float output = 0.0f;
        std::size_t readPosition = writePosition_;
        for (std::size_t tap = 0; tap < tapCount_; ++tap) {
            output += coefficients_[tap] * history_[readPosition];
            readPosition = (readPosition == 0) ? maxTaps - 1 : readPosition - 1;
        }
        writePosition_ = (writePosition_ + 1) % maxTaps;
        return std::isfinite(output) ? output : 0.0f;
    }

    [[nodiscard]] std::size_t tapCount() const noexcept { return tapCount_; }

private:
    std::array<float, maxTaps> coefficients_{};
    std::array<float, maxTaps> history_{};
    std::size_t tapCount_ = 1;
    std::size_t writePosition_ = 0;
};

} // namespace guitarsuite::dsp
