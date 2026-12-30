#pragma once

#include <algorithm>
#include <cmath>

namespace guitarsuite::dsp {

enum class SaturationMode {
    Symmetric,
    Asymmetric,
    Harder
};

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
    [[nodiscard]] static float processSample(float input, float drive, SaturationMode mode = SaturationMode::Symmetric) noexcept {
        if (!std::isfinite(input)) {
            return 0.0f;
        }
        const float safeDrive = std::isfinite(drive)
            ? std::clamp(drive, 1.0f, 64.0f)
            : 1.0f;

        float shaped = 0.0f;
        switch (mode) {
        case SaturationMode::Symmetric: {
            const float normalization = std::tanh(safeDrive);
            if (!(normalization > 0.0f) || !std::isfinite(normalization))
                return input;
            shaped = std::tanh(input * safeDrive) / normalization;
            break;
        }
        case SaturationMode::Asymmetric: {
            // A small positive bias creates unequal positive/negative curvature.
            // Subtracting the zero-input value prevents a DC offset at silence.
            constexpr float bias = 0.16f;
            const float biasValue = std::tanh(bias * safeDrive);
            const float normalization = std::tanh((1.0f + bias) * safeDrive) - biasValue;
            if (!(normalization > 0.0f) || !std::isfinite(normalization))
                return input;
            shaped = (std::tanh((input + bias) * safeDrive) - biasValue) / normalization;
            break;
        }
        case SaturationMode::Harder: {
            // Rational soft clip: a firmer knee than tanh, still continuous.
            const float driven = input * safeDrive;
            const float normalization = safeDrive / (1.0f + safeDrive);
            shaped = (driven / (1.0f + std::abs(driven))) / normalization;
            break;
        }
        }
        if (!std::isfinite(shaped))
            return 0.0f;
        return std::clamp(shaped, -1.5f, 1.5f);
    }
};

} // namespace guitarsuite::dsp
