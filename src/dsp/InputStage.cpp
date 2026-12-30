#include "guitarsuite/dsp/InputStage.hpp"

#include <algorithm>
#include <cmath>

namespace guitarsuite::dsp {
namespace {
constexpr float kMinimumTrimDb = -60.0f;
constexpr float kMaximumTrimDb = 24.0f;
constexpr float kDbToLinearScale = 0.1151292546497022842f; // ln(10) / 20
}

void InputStage::prepare(double sampleRate, double smoothingTimeSeconds) noexcept {
    const double safeRampSeconds = std::isfinite(smoothingTimeSeconds)
        ? std::clamp(smoothingTimeSeconds, 0.0, 10.0)
        : 0.0;
    gainSmoother_.setCurrentAndTargetValue(1.0f);
    gainSmoother_.reset(sampleRate, safeRampSeconds);
    gainSmoother_.setCurrentAndTargetValue(1.0f);
}

void InputStage::setInputTrimDb(float decibels) noexcept {
    const float safeDb = std::isfinite(decibels) ? decibels : 0.0f;
    const float boundedDb = std::clamp(safeDb, kMinimumTrimDb, kMaximumTrimDb);
    const float linearGain = std::exp(boundedDb * kDbToLinearScale);
    gainSmoother_.setTargetValue(linearGain);
}

void InputStage::process(AudioBufferView buffer) noexcept {
    if (!buffer.isValid() || buffer.frameCount == 0) {
        return;
    }

    // One gain value per frame is shared across channels to preserve stereo image.
    for (std::size_t frame = 0; frame < buffer.frameCount; ++frame) {
        const float gain = gainSmoother_.getNextValue();
        for (std::size_t channel = 0; channel < buffer.channelCount; ++channel) {
            buffer.channels[channel][frame] *= gain;
        }
    }
}

} // namespace guitarsuite::dsp
