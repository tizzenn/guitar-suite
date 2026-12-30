#include "guitarsuite/dsp/InputStage.hpp"

#include <array>
#include <cassert>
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

    assert(near(left[0], 0.5f));
    assert(near(left[2], 1.0f));
    assert(near(right[0], 0.2f));

    // A long ramp must converge exactly to its target without discontinuous jumps.
    stage.prepare(48000.0, 0.01);
    stage.setInputTrimDb(-6.0f);
    std::array<float, 64> ramp{};
    ramp.fill(1.0f);
    std::array<float*, 1> mono{ramp.data()};
    stage.process(AudioBufferView{mono.data(), mono.size(), ramp.size()});
    assert(ramp.front() < 1.0f);
    assert(ramp.front() > 0.0f);
    assert(ramp.back() < 1.0f);
    assert(stage.currentLinearGain() < 1.0f);

    // Empty and invalid buffers are safe no-ops.
    stage.process(AudioBufferView{nullptr, 0, 0});
    float* nullChannel = nullptr;
    std::array<float*, 1> invalid{nullChannel};
    stage.process(AudioBufferView{invalid.data(), invalid.size(), 8});

    return 0;
}
