#pragma once

#include <algorithm>
#include <cmath>

namespace guitarsuite::dsp {

// Second-order direct-form-II-transposed filter. Configure coefficients outside
// the audio callback; processSample() performs no allocation or locking.
class Biquad final {
public:
    struct Coefficients {
        float b0 = 1.0f;
        float b1 = 0.0f;
        float b2 = 0.0f;
        float a1 = 0.0f;
        float a2 = 0.0f;
    };

    void reset() noexcept {
        z1_ = 0.0f;
        z2_ = 0.0f;
    }

    void setCoefficients(const Coefficients& coefficients) noexcept {
        coefficients_ = coefficients;
        targetCoefficients_ = coefficients;
        remainingSamples_ = 0;
    }

    // Interpolate coefficients over a short fixed interval when changing amp
    // voices. This avoids a discontinuous filter retune at a block boundary.
    void setCoefficientsSmoothed(const Coefficients& coefficients,
                                 int smoothingSamples) noexcept {
        if (smoothingSamples <= 1) {
            setCoefficients(coefficients);
            return;
        }
        targetCoefficients_ = coefficients;
        const float inverse = 1.0f / static_cast<float>(smoothingSamples);
        step_ = {
            (targetCoefficients_.b0 - coefficients_.b0) * inverse,
            (targetCoefficients_.b1 - coefficients_.b1) * inverse,
            (targetCoefficients_.b2 - coefficients_.b2) * inverse,
            (targetCoefficients_.a1 - coefficients_.a1) * inverse,
            (targetCoefficients_.a2 - coefficients_.a2) * inverse
        };
        remainingSamples_ = smoothingSamples;
    }

    [[nodiscard]] float processSample(float input) noexcept {
        advanceCoefficients();
        if (!std::isfinite(input)) {
            reset();
            return 0.0f;
        }

        const float output = coefficients_.b0 * input + z1_;
        z1_ = coefficients_.b1 * input - coefficients_.a1 * output + z2_;
        z2_ = coefficients_.b2 * input - coefficients_.a2 * output;

        // Flush denormals and contain any numerical instability.
        if (std::abs(z1_) < 1.0e-20f) z1_ = 0.0f;
        if (std::abs(z2_) < 1.0e-20f) z2_ = 0.0f;
        if (!std::isfinite(output) || !std::isfinite(z1_) || !std::isfinite(z2_)) {
            reset();
            return 0.0f;
        }
        return output;
    }

    [[nodiscard]] static Coefficients lowPass(double sampleRate, float frequencyHz,
                                               float q = 0.70710678f) noexcept {
        return design(sampleRate, frequencyHz, q, 0.0f, Type::LowPass);
    }

    [[nodiscard]] static Coefficients highPass(double sampleRate, float frequencyHz,
                                                float q = 0.70710678f) noexcept {
        return design(sampleRate, frequencyHz, q, 0.0f, Type::HighPass);
    }

    [[nodiscard]] static Coefficients peak(double sampleRate, float frequencyHz,
                                            float q, float gainDb) noexcept {
        return design(sampleRate, frequencyHz, q, gainDb, Type::Peak);
    }

private:
    void advanceCoefficients() noexcept {
        if (remainingSamples_ <= 0) return;
        coefficients_.b0 += step_.b0;
        coefficients_.b1 += step_.b1;
        coefficients_.b2 += step_.b2;
        coefficients_.a1 += step_.a1;
        coefficients_.a2 += step_.a2;
        if (--remainingSamples_ == 0)
            coefficients_ = targetCoefficients_;
    }

    enum class Type { LowPass, HighPass, Peak };

    static Coefficients design(double sampleRate, float frequencyHz, float q,
                               float gainDb, Type type) noexcept {
        const double sr = std::isfinite(sampleRate)
            ? std::clamp(sampleRate, 8000.0, 192000.0) : 48000.0;
        const double maxFrequency = sr * 0.45;
        const double frequency = std::isfinite(frequencyHz)
            ? std::clamp(static_cast<double>(frequencyHz), 10.0, maxFrequency)
            : 1000.0;
        const double safeQ = std::isfinite(q)
            ? std::clamp(static_cast<double>(q), 0.1, 18.0) : 0.70710678;
        const double omega = 2.0 * 3.14159265358979323846 * frequency / sr;
        const double cosine = std::cos(omega);
        const double sine = std::sin(omega);
        const double alpha = sine / (2.0 * safeQ);

        double b0 = 1.0, b1 = 0.0, b2 = 0.0;
        double a0 = 1.0, a1 = 0.0, a2 = 0.0;

        if (type == Type::LowPass) {
            b0 = (1.0 - cosine) * 0.5;
            b1 = 1.0 - cosine;
            b2 = (1.0 - cosine) * 0.5;
            a0 = 1.0 + alpha;
            a1 = -2.0 * cosine;
            a2 = 1.0 - alpha;
        } else if (type == Type::HighPass) {
            b0 = (1.0 + cosine) * 0.5;
            b1 = -(1.0 + cosine);
            b2 = (1.0 + cosine) * 0.5;
            a0 = 1.0 + alpha;
            a1 = -2.0 * cosine;
            a2 = 1.0 - alpha;
        } else {
            const double safeGainDb = std::isfinite(gainDb)
                ? std::clamp(static_cast<double>(gainDb), -18.0, 18.0) : 0.0;
            const double amplitude = std::pow(10.0, safeGainDb / 40.0);
            b0 = 1.0 + alpha * amplitude;
            b1 = -2.0 * cosine;
            b2 = 1.0 - alpha * amplitude;
            a0 = 1.0 + alpha / amplitude;
            a1 = -2.0 * cosine;
            a2 = 1.0 - alpha / amplitude;
        }

        const double inverseA0 = 1.0 / a0;
        return {
            static_cast<float>(b0 * inverseA0),
            static_cast<float>(b1 * inverseA0),
            static_cast<float>(b2 * inverseA0),
            static_cast<float>(a1 * inverseA0),
            static_cast<float>(a2 * inverseA0)
        };
    }

    Coefficients coefficients_{};
    Coefficients targetCoefficients_{};
    Coefficients step_{};
    int remainingSamples_ = 0;
    float z1_ = 0.0f;
    float z2_ = 0.0f;
};

} // namespace guitarsuite::dsp
