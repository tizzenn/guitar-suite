#pragma once

#include <algorithm>
#include <cmath>

namespace guitarsuite::dsp {

// Smooth, symmetric waveshaper intended as a first preamp-stage building block.
// Drive is a linear multiplier (>= 1). The curve is normalized so an input
// magnitude of 1 maps close to 1, giving a predictable full-scale reference.
// This makeup normalization increases small-signal gain as Drive rises.
//
// This is a nonlinear primitive, not a complete amp model. The current MPC
// wrapper surrounds it with a measured 2x oversampling / anti-alias stage; a
// production amp still needs distinct pre/post filtering, power-stage and cab.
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
