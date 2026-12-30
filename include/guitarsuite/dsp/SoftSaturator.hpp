#pragma once

#include <algorithm>
#include <cmath>

namespace guitarsuite::dsp {

// Smooth, symmetric waveshaper intended as a first preamp-stage building block.
// Drive is a linear multiplier (>= 1). The curve is normalized so an input
// magnitude of 1 maps close to 1, giving a predictable full-scale reference.
// This makeup normalization increases small-signal gain as Drive rises.
//
// This is deliberately not marketed as an alias-free amp model. Oversampling
// and anti-alias filtering are a separate, measured follow-up stage.
class SoftSaturator final {
public:
    [[nodiscard]] static float processSample(float input, float drive) noexcept {
        if (!std::isfinite(input)) {
            return 0.0f;
        }
        const float safeDrive = std::isfinite(drive)
            ? std::clamp(drive, 1.0f, 64.0f)
            : 1.0f;

        const float normalization = std::tanh(safeDrive);
        if (!(normalization > 0.0f) || !std::isfinite(normalization)) {
            return input;
        }

        const float shaped = std::tanh(input * safeDrive) / normalization;
        return std::isfinite(shaped) ? shaped : 0.0f;
    }
};

} // namespace guitarsuite::dsp
