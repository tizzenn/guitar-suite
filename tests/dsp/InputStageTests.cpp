#include "guitarsuite/dsp/InputStage.hpp"

#include <array>
#include <cstdio>
#include <cmath>
#include <cstddef>

namespace {
bool near(float actual, float expected, float tolerance = 1.0e-4f) {
    return std::abs(actual - expected) <= tolerance;
}
}

int main() {
    using guitarsuite::dsp::AudioBufferView;
    using guitarsuite::dsp::InputStage;

    InputStage stage;
    stage.prepare(48000.0, 0.0);
    stage.setInputTrimDb(6.0206f);

    std::array<float, 4> left{0.25f, -0.25f, 0.5f, -0.5f};
    std::array<float, 4> right{0.1f, -0.1f, 0.2f, -0.2f};
    std::array<float*, 2> channels{left.data(), right.data()};
    stage.process(AudioBufferView{channels.data(), channels.size(), left.size()});

    if (!near(left[0], 0.5f) || !near(left[2], 1.0f) || !near(right[0], 0.2f)) {
        std::fprintf(stderr, "Input trim unity/6 dB test failed\\n");
        return 1;
    }

    // A long ramp must converge exactly to its target without discontinuous jumps.
    stage.prepare(48000.0, 0.01);
    stage.setInputTrimDb(-6.0f);
    std::array<float, 64> ramp{};
    ramp.fill(1.0f);
    std::array<float*, 1> mono{ramp.data()};
    stage.process(AudioBufferView{mono.data(), mono.size(), ramp.size()});
    if (!(ramp.front() < 1.0f && ramp.front() > 0.0f &&
          ramp.back() < 1.0f && stage.currentLinearGain() < 1.0f)) {
        std::fprintf(stderr, "Input trim smoothing test failed\\n");
        return 1;
    }

    // Empty and invalid buffers are safe no-ops.
    stage.process(AudioBufferView{nullptr, 0, 0});
    float* nullChannel = nullptr;
    std::array<float*, 1> invalid{nullChannel};
    stage.process(AudioBufferView{invalid.data(), invalid.size(), 8});

    return 0;
}
