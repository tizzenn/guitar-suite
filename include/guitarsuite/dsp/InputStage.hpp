#pragma once

#include "guitarsuite/dsp/AudioBufferView.hpp"
#include "guitarsuite/dsp/LinearSmoother.hpp"

namespace guitarsuite::dsp {

class InputStage final {
public:
    // Prepare/reset outside the audio callback.
    void prepare(double sampleRate, double smoothingTimeSeconds = 0.02) noexcept;

    // Apply the target to the next audio block. Intended to be called on the
    // audio thread after the host parameter values have been safely snapshotted.
    void setInputTrimDb(float decibels) noexcept;

    // Processes planar audio in place. Invalid buffers are ignored.
    void process(AudioBufferView buffer) noexcept;

    [[nodiscard]] float currentLinearGain() const noexcept {
        return gainSmoother_.getCurrentValue();
    }

private:
    LinearSmoother gainSmoother_;
    double smoothingTimeSeconds_{0.02};
};

} // namespace guitarsuite::dsp
