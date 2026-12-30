#include "guitarsuite/dsp/InputStage.hpp"
#include "guitarsuite/dsp/SoftSaturator.hpp"\n#include "guitarsuite/dsp/OversampledSaturator2x.hpp"

#include <array>
#include <cmath>
#include <cstdio>
#include <limits>

namespace {
bool near(float actual, float expected, float tolerance = 1.0e-4f) {
    return std::isfinite(actual) && std::abs(actual - expected) <= tolerance;
}

int fail(const char* message) {
    std::fprintf(stderr, "%s\n", message);
    return 1;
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

    if (!near(left[0], 0.5f) || !near(left[2], 1.0f) || !near(right[0], 0.2f))
        return fail("Input trim +6 dB test failed");

    // A ramp is continuous across blocks and reaches its target exactly.
    stage.prepare(48000.0, 0.01);
    stage.setInputTrimDb(-6.0f);
    std::array<float, 64> firstBlock{};
    firstBlock.fill(1.0f);
    std::array<float*, 1> mono{firstBlock.data()};
    stage.process(AudioBufferView{mono.data(), mono.size(), firstBlock.size()});
    if (!(firstBlock.front() < 1.0f && firstBlock.front() > 0.0f &&
          firstBlock.back() < 1.0f && stage.currentLinearGain() < 1.0f))
        return fail("Input trim smoothing first-block test failed");

    std::array<float, 416> secondBlock{};
    secondBlock.fill(1.0f);
    mono[0] = secondBlock.data();
    stage.process(AudioBufferView{mono.data(), mono.size(), secondBlock.size()});
    const float expectedGain = std::pow(10.0f, -6.0f / 20.0f);
    if (!near(stage.currentLinearGain(), expectedGain) ||
        !near(secondBlock.back(), expectedGain))
        return fail("Input trim smoothing convergence test failed");

    // NaN and infinities must not poison the smoother or output.
    stage.prepare(48000.0, 0.0);
    stage.setInputTrimDb(std::numeric_limits<float>::quiet_NaN());
    std::array<float, 2> safeSamples{0.5f, -0.5f};
    mono[0] = safeSamples.data();
    stage.process(AudioBufferView{mono.data(), mono.size(), safeSamples.size()});
    if (!near(safeSamples[0], 0.5f) || !near(safeSamples[1], -0.5f))
        return fail("NaN input trim fallback test failed");

    stage.setInputTrimDb(std::numeric_limits<float>::infinity());
    safeSamples = {0.25f, -0.25f};
    mono[0] = safeSamples.data();
    stage.process(AudioBufferView{mono.data(), mono.size(), safeSamples.size()});
    if (!near(safeSamples[0], 0.25f) || !near(safeSamples[1], -0.25f))
        return fail("Infinite input trim fallback test failed");

    // Empty and invalid buffers are safe no-ops.
    stage.process(AudioBufferView{nullptr, 0, 0});
    float* nullChannel = nullptr;
    std::array<float*, 1> invalid{nullChannel};
    stage.process(AudioBufferView{invalid.data(), invalid.size(), 8});

    using guitarsuite::dsp::SoftSaturator;

    // Full-scale normalization provides a predictable output reference;
    // makeup gain intentionally rises with Drive.
    if (!near(SoftSaturator::processSample(0.001f, 8.0f), 0.008f, 2.0e-5f))
        return fail("Soft saturator makeup-gain test failed");

    // Symmetry, monotonicity and finite output across the intended drive range.
    const float positive = SoftSaturator::processSample(0.5f, 12.0f);
    const float negative = SoftSaturator::processSample(-0.5f, 12.0f);
    const float moderate = SoftSaturator::processSample(0.1f, 4.0f);
    const float stronger = SoftSaturator::processSample(0.25f, 4.0f);
    if (!near(positive, -negative) || !(positive > 0.5f && positive < 1.01f) ||
        !(stronger > moderate) || !std::isfinite(stronger))
        return fail("Soft saturator symmetry/monotonicity test failed");

    if (!near(SoftSaturator::processSample(0.5f, 0.0f),
              SoftSaturator::processSample(0.5f, 1.0f)) ||
        !near(SoftSaturator::processSample(0.5f, 1000.0f),
              SoftSaturator::processSample(0.5f, 64.0f)))
        return fail("Soft saturator drive-bound test failed");

    if (!near(SoftSaturator::processSample(
                  std::numeric_limits<float>::quiet_NaN(), 4.0f), 0.0f) ||
        !near(SoftSaturator::processSample(0.5f,
                  std::numeric_limits<float>::infinity()),
              SoftSaturator::processSample(0.5f, 1.0f)))
        return fail("Soft saturator non-finite input test failed");

    return 0;
}
