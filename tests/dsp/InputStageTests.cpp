#include "guitarsuite/dsp/InputStage.hpp"
#include "guitarsuite/dsp/SoftSaturator.hpp"
#include "guitarsuite/dsp/OversampledSaturator2x.hpp"
#include "guitarsuite/dsp/Biquad.hpp"
#include "guitarsuite/dsp/AmpPreamp.hpp"
#include "guitarsuite/dsp/AmpVoicing.hpp"
#include "guitarsuite/dsp/NoiseGate.hpp"
#include "guitarsuite/dsp/LevelMeter.hpp"

#include <algorithm>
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

    stage.process(AudioBufferView{nullptr, 0, 0});
    float* nullChannel = nullptr;
    std::array<float*, 1> invalid{nullChannel};
    stage.process(AudioBufferView{invalid.data(), invalid.size(), 8});

    using guitarsuite::dsp::SoftSaturator;
    if (!near(SoftSaturator::processSample(0.001f, 8.0f), 0.008f, 2.0e-5f))
        return fail("Soft saturator makeup-gain test failed");

    const float positive = SoftSaturator::processSample(0.5f, 12.0f);
    const float negative = SoftSaturator::processSample(-0.5f, 12.0f);
    const float moderate = SoftSaturator::processSample(0.1f, 4.0f);
    const float stronger = SoftSaturator::processSample(0.25f, 4.0f);
    if (!near(positive, -negative) || !(positive > 0.5f && positive < 1.01f) ||
        !(stronger > moderate) || !std::isfinite(stronger))
        return fail("Soft saturator symmetry/monotonicity test failed");

    using guitarsuite::dsp::SaturationMode;
    const float asymPositive = SoftSaturator::processSample(
        0.5f, 18.0f, SaturationMode::Asymmetric);
    const float asymNegative = SoftSaturator::processSample(
        -0.5f, 18.0f, SaturationMode::Asymmetric);
    const float hardPositive = SoftSaturator::processSample(
        0.5f, 18.0f, SaturationMode::Harder);
    if (!std::isfinite(asymPositive) || !std::isfinite(asymNegative) ||
        !std::isfinite(hardPositive) ||
        std::abs(asymPositive - std::abs(asymNegative)) < 0.02f ||
        std::abs(hardPositive - SoftSaturator::processSample(0.5f, 18.0f)) < 0.02f ||
        !near(SoftSaturator::processSample(0.0f, 18.0f,
                   SaturationMode::Asymmetric), 0.0f))
        return fail("Distinct saturation topology / zero-DC test failed");

    for (const auto mode : {SaturationMode::Symmetric,
                            SaturationMode::Asymmetric,
                            SaturationMode::Harder}) {
        for (const float sample : {-4.0f, -1.0f, -0.5f, 0.0f, 0.5f, 1.0f, 4.0f}) {
            const float shaped = SoftSaturator::processSample(sample, 64.0f, mode);
            if (!std::isfinite(shaped) || std::abs(shaped) > 1.5001f)
                return fail("Saturation topology bounded-output test failed");
        }
    }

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

    // Noise gate: disabled transparency, hysteretic opening/holding,
    // smoothed closing, and reduction of low-level input noise.
    guitarsuite::dsp::NoiseGate gate;
    gate.prepare(48000.0);
    if (!near(gate.processSample(0.25f), 0.25f))
        return fail("Noise gate disabled transparency test failed");
    guitarsuite::dsp::NoiseGate::Settings gateSettings;
    gateSettings.thresholdDb = -40.0f;
    gateSettings.hysteresisDb = 6.0f;
    gateSettings.floorDb = -60.0f;
    gate.setSettings(gateSettings);
    for (int n = 0; n < 24000; ++n)
        (void)gate.processSample(0.001f);
    if (gate.isOpen() || !(gate.gain() < 0.1f))
        return fail("Noise gate low-level attenuation test failed");
    for (int n = 0; n < 12000; ++n)
        (void)gate.processSample(0.1f);
    if (!gate.isOpen() || !(gate.gain() > 0.95f))
        return fail("Noise gate signal opening test failed");
    for (int n = 0; n < 3000; ++n)
        (void)gate.processSample(0.006f);
    if (!gate.isOpen())
        return fail("Noise gate hysteresis hold test failed");
    for (int n = 0; n < 60000; ++n)
        (void)gate.processSample(0.0f);
    if (gate.isOpen() || !(gate.gain() < 0.1f))
        return fail("Noise gate release/closing test failed");
    if (!near(gate.processSample(std::numeric_limits<float>::quiet_NaN()), 0.0f) ||
        !std::isfinite(gate.processSample(0.1f)))
        return fail("Noise gate non-finite recovery test failed");

    // The dry branch must be delayed by exactly the latency reported to MPC.
    guitarsuite::dsp::OversampledSaturator2x oversampled;
    for (int n = 0; n <= guitarsuite::dsp::OversampledSaturator2x::latencySamples; ++n) {
        float delayedDry = 0.0f;
        const float impulse = (n == 0) ? 1.0f : 0.0f;
        (void)oversampled.processSample(impulse, 16.0f, delayedDry);
        if (n == guitarsuite::dsp::OversampledSaturator2x::latencySamples) {
            if (!near(delayedDry, 1.0f))
                return fail("2x oversampler dry latency alignment test failed");
        } else if (!near(delayedDry, 0.0f)) {
            return fail("2x oversampler dry latency early-output test failed");
        }
    }

    // Measure the folded third harmonic at 0.4 cycles/sample from a 0.2
    // cycles/sample sine. Require at least 20 dB alias reduction at 2x.
    oversampled.reset();
    double naiveAliasCos = 0.0, naiveAliasSin = 0.0;
    double osAliasCos = 0.0, osAliasSin = 0.0;
    double naiveFundCos = 0.0, naiveFundSin = 0.0;
    double osFundCos = 0.0, osFundSin = 0.0;
    constexpr int totalSamples = 6000;
    constexpr int settleSamples = 1000;
    constexpr int measuredSamples = totalSamples - settleSamples;
    for (int n = 0; n < totalSamples; ++n) {
        const float inputSample = 0.8f * std::sin(
            2.0f * 3.14159265358979323846f * 0.2f * static_cast<float>(n));
        const float naive = SoftSaturator::processSample(inputSample, 16.0f);
        float delayedDry = 0.0f;
        const float filtered = oversampled.processSample(inputSample, 16.0f, delayedDry);
        if (n >= settleSamples) {
            const double aliasPhase = 2.0 * 3.14159265358979323846 * 0.4 * n;
            const double fundPhase = 2.0 * 3.14159265358979323846 * 0.2 * n;
            naiveAliasCos += naive * std::cos(aliasPhase);
            naiveAliasSin += naive * std::sin(aliasPhase);
            osAliasCos += filtered * std::cos(aliasPhase);
            osAliasSin += filtered * std::sin(aliasPhase);
            naiveFundCos += naive * std::cos(fundPhase);
            naiveFundSin += naive * std::sin(fundPhase);
            osFundCos += filtered * std::cos(fundPhase);
            osFundSin += filtered * std::sin(fundPhase);
        }
    }
    const auto amplitude = [](double real, double imag) {
        return 2.0 * std::sqrt(real * real + imag * imag) / 5000.0;
    };
    const double naiveAlias = amplitude(naiveAliasCos, naiveAliasSin);
    const double osAlias = amplitude(osAliasCos, osAliasSin);
    const double naiveFund = amplitude(naiveFundCos, naiveFundSin);
    const double osFund = amplitude(osFundCos, osFundSin);
    if (!(osAlias < naiveAlias * 0.1))
        return fail("2x oversampler alias-reduction test failed (target >=20 dB)");
    if (!(osFund > naiveFund * 0.9 && osFund < naiveFund * 1.1))
        return fail("2x oversampler passband/fundamental test failed");

    // Broaden the alias regression across several near-Nyquist third
    // harmonics, input levels and all three waveshaper curves.
    constexpr std::array<float, 3> sweepFrequencies{0.17f, 0.19f, 0.21f};
    constexpr std::array<float, 2> sweepLevels{0.35f, 0.75f};
    constexpr std::array<SaturationMode, 3> sweepModes{
        SaturationMode::Symmetric,
        SaturationMode::Asymmetric,
        SaturationMode::Harder
    };
    for (const auto mode : sweepModes) {
        for (const float frequency : sweepFrequencies) {
            for (const float level : sweepLevels) {
                guitarsuite::dsp::OversampledSaturator2x sweepOversampler;
                sweepOversampler.setMode(mode, 1);
                double naiveCos = 0.0;
                double naiveSin = 0.0;
                double filteredCos = 0.0;
                double filteredSin = 0.0;
                const double aliasFrequency = 1.0 - 3.0 * frequency;
                for (int n = 0; n < totalSamples; ++n) {
                    const float sample = level * std::sin(
                        2.0f * 3.14159265358979323846f * frequency *
                        static_cast<float>(n));
                    const float naiveSample = SoftSaturator::processSample(
                        sample, 16.0f, mode);
                    float dry = 0.0f;
                    const float filteredSample = sweepOversampler.processSample(
                        sample, 16.0f, dry);
                    if (n >= settleSamples) {
                        const double phase = 2.0 * 3.14159265358979323846 *
                            aliasFrequency * static_cast<double>(n);
                        naiveCos += naiveSample * std::cos(phase);
                        naiveSin += naiveSample * std::sin(phase);
                        filteredCos += filteredSample * std::cos(phase);
                        filteredSin += filteredSample * std::sin(phase);
                    }
                }
                const double naiveMagnitude = std::sqrt(
                    naiveCos * naiveCos + naiveSin * naiveSin);
                const double filteredMagnitude = std::sqrt(
                    filteredCos * filteredCos + filteredSin * filteredSin);
                if (!(naiveMagnitude > 1.0e-8) ||
                    !(filteredMagnitude < naiveMagnitude * 0.5))
                    return fail("2x oversampler frequency/level alias sweep failed");
            }
        }
    }

    // The oversampler is also safe as a standalone DSP primitive: invalid
    // host samples must not poison its FIR history or delayed dry branch.
    oversampled.reset();
    const std::array<float, 4> invalidInputs{
        std::numeric_limits<float>::quiet_NaN(),
        std::numeric_limits<float>::infinity(),
        -std::numeric_limits<float>::infinity(),
        0.25f
    };
    for (const float sample : invalidInputs) {
        float dry = 0.0f;
        const float wet = oversampled.processSample(sample, 16.0f, dry);
        if (!std::isfinite(wet) || !std::isfinite(dry))
            return fail("Oversampler non-finite input containment test failed");
    }
    for (int n = 0; n < 64; ++n) {
        float dry = 0.0f;
        const float wet = oversampled.processSample(0.0f, 16.0f, dry);
        if (!std::isfinite(wet) || !std::isfinite(dry))
            return fail("Oversampler FIR recovery after invalid input test failed");
    }


    // RBJ biquad primitives: DC rejection, high-frequency rejection and
    // stable peaking response. Coefficients are configured off the sample loop.
    using guitarsuite::dsp::Biquad;
    Biquad highPass;
    highPass.setCoefficients(Biquad::highPass(48000.0, 100.0f));
    float hpOutput = 0.0f;
    for (int n = 0; n < 12000; ++n)
        hpOutput = highPass.processSample(1.0f);
    if (std::abs(hpOutput) > 1.0e-3f)
        return fail("Biquad high-pass DC rejection test failed");

    Biquad lowPass;
    lowPass.setCoefficients(Biquad::lowPass(48000.0, 1000.0f));
    float lpOutput = 0.0f;
    for (int n = 0; n < 12000; ++n) {
        const float inputSample = std::sin(
            2.0f * 3.14159265358979323846f * 8000.0f *
            static_cast<float>(n) / 48000.0f);
        lpOutput = lowPass.processSample(inputSample);
    }
    if (std::abs(lpOutput) > 0.02f)
        return fail("Biquad low-pass high-frequency rejection test failed");

    Biquad peakFilter;
    peakFilter.setCoefficients(Biquad::peak(48000.0, 1000.0f, 1.0f, 6.0f));
    double peakEnergy = 0.0;
    for (int n = 0; n < 12000; ++n) {
        const float inputSample = std::sin(
            2.0f * 3.14159265358979323846f * 1000.0f *
            static_cast<float>(n) / 48000.0f);
        const float filtered = peakFilter.processSample(inputSample);
        if (n >= 11000) peakEnergy += static_cast<double>(filtered) * filtered;
    }
    const double peakRms = std::sqrt(peakEnergy / 1000.0);
    if (!(peakRms > 1.30 && peakRms < 1.50))
        return fail("Biquad peaking EQ response test failed");

    // Amp-voice filter retuning interpolates coefficients over 15 ms.
    // Repeatedly move between widely separated responses and ensure the
    // transition remains finite and bounded rather than producing a click spike.
    Biquad smoothedFilter;
    smoothedFilter.setCoefficients(Biquad::lowPass(48000.0, 12000.0f));
    float previousSmoothed = 0.0f;
    for (int n = 0; n < 512; ++n)
        previousSmoothed = smoothedFilter.processSample(
            0.4f * std::sin(2.0f * 3.14159265358979323846f * 900.0f *
                            static_cast<float>(n) / 48000.0f));
    smoothedFilter.setCoefficientsSmoothed(
        Biquad::lowPass(48000.0, 700.0f), 720);
    float maxTransitionStep = 0.0f;
    for (int n = 0; n < 2400; ++n) {
        const float inputSample = 0.4f * std::sin(
            2.0f * 3.14159265358979323846f * 900.0f *
            static_cast<float>(n + 512) / 48000.0f);
        const float output = smoothedFilter.processSample(inputSample);
        if (!std::isfinite(output) || std::abs(output) > 1.0f)
            return fail("Biquad coefficient-smoothing stability test failed");
        maxTransitionStep = std::max(maxTransitionStep,
                                     std::abs(output - previousSmoothed));
        previousSmoothed = output;
    }
    if (!(maxTransitionStep < 0.25f))
        return fail("Biquad coefficient-smoothing transition-step test failed");

    Biquad invalidSafe;
    invalidSafe.setCoefficients(Biquad::lowPass(48000.0, 1200.0f));
    if (!near(invalidSafe.processSample(std::numeric_limits<float>::quiet_NaN()), 0.0f) ||
        !std::isfinite(invalidSafe.processSample(0.25f)))
        return fail("Biquad non-finite recovery test failed");


    // The first amp-preamp chain must remain finite and respond to its voicing
    // controls. This validates the DSP path, not a finished amp tone.
    guitarsuite::dsp::AmpPreamp neutralPreamp;
    guitarsuite::dsp::AmpPreamp shapedPreamp;
    neutralPreamp.prepare(48000.0);
    shapedPreamp.prepare(48000.0);
    guitarsuite::dsp::AmpPreamp::Settings metalSettings;
    metalSettings.inputHighPassHz = 110.0f;
    metalSettings.preampLowPassHz = 7200.0f;
    metalSettings.drive = 24.0f;
    metalSettings.bassDb = -2.0f;
    metalSettings.midDb = 3.0f;
    metalSettings.trebleDb = 2.0f;
    metalSettings.outputLowPassHz = 8500.0f;
    shapedPreamp.setSettings(metalSettings);
    double preampDifference = 0.0;
    for (int n = 0; n < 12000; ++n) {
        const float inputSample = 0.35f * std::sin(
            2.0f * 3.14159265358979323846f * 110.0f *
            static_cast<float>(n) / 48000.0f);
        const float neutral = neutralPreamp.processSample(inputSample);
        const float shaped = shapedPreamp.processSample(inputSample);
        if (!std::isfinite(neutral) || !std::isfinite(shaped))
            return fail("Amp preamp finite-output test failed");
        if (n >= 1000)
            preampDifference += std::abs(static_cast<double>(neutral - shaped));
    }
    if (!(preampDifference > 1.0))
        return fail("Amp preamp voicing-control response test failed");

    // Dedicated speaker-response filtering must alter the amp output
    // independently of the preamp EQ and short cabinet IR convolution.
    guitarsuite::dsp::AmpPreamp cabinetReference;
    guitarsuite::dsp::AmpPreamp cabinetShaped;
    cabinetReference.prepare(48000.0);
    cabinetShaped.prepare(48000.0);
    guitarsuite::dsp::AmpPreamp::Settings cabinetReferenceSettings;
    auto cabinetShapedSettings = cabinetReferenceSettings;
    cabinetShapedSettings.cabinetHighPassHz = 125.0f;
    cabinetShapedSettings.cabinetLowPassHz = 5100.0f;
    cabinetShapedSettings.cabinetPresenceDb = 3.0f;
    cabinetShapedSettings.cabinetBodyDb = -2.0f;
    cabinetReference.setSettings(cabinetReferenceSettings);
    cabinetShaped.setSettings(cabinetShapedSettings);
    double cabinetToneDifference = 0.0;
    for (int n = 0; n < 12000; ++n) {
        const float time = static_cast<float>(n) / 48000.0f;
        const float inputSample = 0.25f * std::sin(
            2.0f * 3.14159265358979323846f * 110.0f * time)
            + 0.12f * std::sin(
            2.0f * 3.14159265358979323846f * 1800.0f * time)
            + 0.06f * std::sin(
            2.0f * 3.14159265358979323846f * 6200.0f * time);
        const float reference = cabinetReference.processSample(inputSample);
        const float shaped = cabinetShaped.processSample(inputSample);
        if (!std::isfinite(reference) || !std::isfinite(shaped))
            return fail("Cabinet tone finite-output test failed");
        if (n >= 1000)
            cabinetToneDifference += std::abs(
                static_cast<double>(reference - shaped));
    }
    if (!(cabinetToneDifference > 1.0))
        return fail("Dedicated cabinet tone response test failed");

    // Confirm the gate is wired ahead of the actual AmpPreamp chain,
    // not merely working as an isolated helper.
    guitarsuite::dsp::AmpPreamp ungatedAmp;
    guitarsuite::dsp::AmpPreamp gatedAmp;
    ungatedAmp.prepare(48000.0);
    gatedAmp.prepare(48000.0);
    guitarsuite::dsp::AmpPreamp::Settings ungatedSettings;
    auto gatedSettings = ungatedSettings;
    ungatedAmp.setSettings(ungatedSettings);
    gatedAmp.setSettings(gatedSettings);
    gatedAmp.setGateThresholdDb(-40.0f);
    double ungatedNoiseEnergy = 0.0;
    double gatedNoiseEnergy = 0.0;
    for (int n = 0; n < 48000; ++n) {
        const float inputSample = 0.001f * std::sin(
            2.0f * 3.14159265358979323846f * 220.0f *
            static_cast<float>(n) / 48000.0f);
        const float ungated = ungatedAmp.processSample(inputSample);
        const float gated = gatedAmp.processSample(inputSample);
        if (!std::isfinite(ungated) || !std::isfinite(gated))
            return fail("Integrated amp noise gate finite-output test failed");
        if (n >= 24000) {
            ungatedNoiseEnergy += static_cast<double>(ungated) * ungated;
            gatedNoiseEnergy += static_cast<double>(gated) * gated;
        }
    }
    if (!(gatedNoiseEnergy < ungatedNoiseEnergy * 0.02))
        return fail("Integrated amp noise gate attenuation test failed");

    shapedPreamp.reset();
    for (int n = 0; n < 64; ++n) {
        const float output = shapedPreamp.processSample(0.0f);
        if (!std::isfinite(output))
            return fail("Amp preamp reset/silence stability test failed");
    }

    // The MPC wrapper drives the preamp from its per-sample smoother. Verify
    // this overload accepts changing drive while keeping its dry latency.
    guitarsuite::dsp::AmpPreamp dynamicDrivePreamp;
    guitarsuite::dsp::AmpPreamp fixedDrivePreamp;
    dynamicDrivePreamp.prepare(48000.0);
    fixedDrivePreamp.prepare(48000.0);
    double dynamicDriveDifference = 0.0;
    for (int n = 0; n < 4096; ++n) {
        const float inputSample = 0.3f * std::sin(
            2.0f * 3.14159265358979323846f * 180.0f *
            static_cast<float>(n) / 48000.0f);
        const float drive = (n < 2048) ? 2.0f : 28.0f;
        float delayedDry = 0.0f;
        float fixedDry = 0.0f;
        const float output = dynamicDrivePreamp.processSample(
            inputSample, drive, delayedDry);
        const float fixedOutput = fixedDrivePreamp.processSample(
            inputSample, 2.0f, fixedDry);
        if (!std::isfinite(output) || !std::isfinite(delayedDry) ||
            !std::isfinite(fixedOutput) || !std::isfinite(fixedDry))
            return fail("Amp preamp dynamic-drive finite-output test failed");
        if (n == guitarsuite::dsp::AmpPreamp::latencySamples &&
            !near(delayedDry, 0.0f, 1.0e-5f))
            return fail("Amp preamp dynamic-drive dry-latency test failed");
        if (n >= 2048)
            dynamicDriveDifference += std::abs(
                static_cast<double>(output - fixedOutput));
    }
    if (!(dynamicDriveDifference > 0.1))
        return fail("Amp preamp dynamic-drive response test failed");

    // Optional second nonlinear gain stage must remain transparent when
    // disabled and produce a measurable change when explicitly enabled.
    guitarsuite::dsp::AmpPreamp singleStageAmp;
    guitarsuite::dsp::AmpPreamp dualStageAmp;
    singleStageAmp.prepare(48000.0);
    dualStageAmp.prepare(48000.0);
    guitarsuite::dsp::AmpPreamp::Settings singleStageSettings;
    singleStageSettings.drive = 14.0f;
    singleStageSettings.secondStageDrive = 0.0f;
    auto dualStageSettings = singleStageSettings;
    dualStageSettings.secondStageDrive = 2.5f;
    dualStageSettings.secondStageMode = guitarsuite::dsp::SaturationMode::Harder;
    singleStageAmp.setSettings(singleStageSettings);
    dualStageAmp.setSettings(dualStageSettings);
    double secondStageDifference = 0.0;
    for (int n = 0; n < 8192; ++n) {
        const float inputSample = 0.55f * std::sin(
            2.0f * 3.14159265358979323846f * 173.0f *
            static_cast<float>(n) / 48000.0f);
        const float single = singleStageAmp.processSample(inputSample);
        const float dual = dualStageAmp.processSample(inputSample);
        if (!std::isfinite(single) || !std::isfinite(dual))
            return fail("Second nonlinear stage finite-output test failed");
        if (n >= 1000)
            secondStageDifference += std::abs(
                static_cast<double>(single - dual));
    }
    if (!(secondStageDifference > 0.5))
        return fail("Second nonlinear stage activation test failed");

    // Changing clipping curves and enabling/disabling stage two must
    // interpolate rather than switch abruptly, including interrupted ramps.
    guitarsuite::dsp::OversampledSaturator2x morphingSaturator;
    float previousMorphOutput = 0.0f;
    for (int n = 0; n < 512; ++n) {
        float dry = 0.0f;
        const float inputSample = 0.25f * std::sin(
            2.0f * 3.14159265358979323846f * 220.0f *
            static_cast<float>(n) / 48000.0f);
        previousMorphOutput = morphingSaturator.processSample(
            inputSample, 12.0f, dry);
    }
    morphingSaturator.setMode(guitarsuite::dsp::SaturationMode::Asymmetric, 720);
    morphingSaturator.setSecondStage(
        2.5f, guitarsuite::dsp::SaturationMode::Harder, 720);
    float maxMorphStep = 0.0f;
    for (int n = 0; n < 1200; ++n) {
        if (n == 180) {
            morphingSaturator.setMode(
                guitarsuite::dsp::SaturationMode::Harder, 720);
            morphingSaturator.setSecondStage(
                0.0f, guitarsuite::dsp::SaturationMode::Asymmetric, 720);
        }
        float dry = 0.0f;
        const float inputSample = 0.25f * std::sin(
            2.0f * 3.14159265358979323846f * 220.0f *
            static_cast<float>(n + 512) / 48000.0f);
        const float output = morphingSaturator.processSample(
            inputSample, 12.0f, dry);
        if (!std::isfinite(output) || !std::isfinite(dry))
            return fail("Saturation topology morph finite-output test failed");
        maxMorphStep = std::max(maxMorphStep,
                                std::abs(output - previousMorphOutput));
        previousMorphOutput = output;
    }
    if (!(maxMorphStep < 0.20f))
        return fail("Saturation topology morph continuity test failed");

    // All fourteen exposed amp voices must be measurably different configurations,
    // not aliases of one preset name. Compare their complete prototype responses.
    using guitarsuite::dsp::AmpVoicing;
    constexpr std::array<AmpVoicing, 14> ampVoicings{
        AmpVoicing::ModernTight, AmpVoicing::ModernLead,
        AmpVoicing::ThrashEdge, AmpVoicing::DoomSludge,
        AmpVoicing::BritishClassicCrunch, AmpVoicing::VintageComboBreakup,
        AmpVoicing::GrittyPunk, AmpVoicing::AmericanClean,
        AmpVoicing::BlackfaceClean, AmpVoicing::BritishChime,
        AmpVoicing::BritishHotRoddedLead, AmpVoicing::AmericanModernHighGain,
        AmpVoicing::BoutiqueSmoothOverdrive, AmpVoicing::Grunge
    };
    constexpr std::array<guitarsuite::dsp::SaturationMode, 14> expectedModes{
        guitarsuite::dsp::SaturationMode::Symmetric,
        guitarsuite::dsp::SaturationMode::Symmetric,
        guitarsuite::dsp::SaturationMode::Asymmetric,
        guitarsuite::dsp::SaturationMode::Harder,
        guitarsuite::dsp::SaturationMode::Asymmetric,
        guitarsuite::dsp::SaturationMode::Symmetric,
        guitarsuite::dsp::SaturationMode::Harder,
        guitarsuite::dsp::SaturationMode::Symmetric,
        guitarsuite::dsp::SaturationMode::Symmetric,
        guitarsuite::dsp::SaturationMode::Symmetric,
        guitarsuite::dsp::SaturationMode::Asymmetric,
        guitarsuite::dsp::SaturationMode::Asymmetric,
        guitarsuite::dsp::SaturationMode::Symmetric,
        guitarsuite::dsp::SaturationMode::Asymmetric
    };
    for (std::size_t i = 0; i < ampVoicings.size(); ++i) {
        if (guitarsuite::dsp::settingsFor(ampVoicings[i]).saturationMode != expectedModes[i])
            return fail("Amp voicing nonlinear topology assignment test failed");
    }
    std::array<guitarsuite::dsp::AmpPreamp, 14> ampVoices;
    for (std::size_t i = 0; i < ampVoices.size(); ++i) {
        ampVoices[i].prepare(48000.0);
        ampVoices[i].setSettings(guitarsuite::dsp::settingsFor(ampVoicings[i]));
    }
    std::array<double, 91> pairwiseDifferences{};
    for (int n = 0; n < 8192; ++n) {
        const float time = static_cast<float>(n) / 48000.0f;
        const float inputSample = 0.22f * std::sin(2.0f * 3.14159265358979323846f * 110.0f * time)
                                + 0.12f * std::sin(2.0f * 3.14159265358979323846f * 880.0f * time)
                                + 0.05f * std::sin(2.0f * 3.14159265358979323846f * 4100.0f * time);
        std::array<float, 14> outputs{};
        for (std::size_t i = 0; i < ampVoices.size(); ++i) {
            outputs[i] = ampVoices[i].processSample(inputSample);
            if (!std::isfinite(outputs[i]))
                return fail("Amp voicing produced non-finite output");
        }
        std::size_t pair = 0;
        for (std::size_t i = 0; i < outputs.size(); ++i) {
            for (std::size_t j = i + 1; j < outputs.size(); ++j) {
                if (n >= 1000)
                    pairwiseDifferences[pair] += std::abs(
                        static_cast<double>(outputs[i] - outputs[j]));
                ++pair;
            }
        }
    }
    for (const double difference : pairwiseDifferences) {
        if (!(difference > 0.5))
            return fail("All amp voicings must have distinct responses");
    }

    // Exercise repeated amp-voice retunes before the 15 ms interpolation
    // completes, matching real users scrolling through voices quickly.
    guitarsuite::dsp::AmpPreamp transitionAmp;
    transitionAmp.prepare(48000.0);
    for (int pass = 0; pass < 2; ++pass) {
        for (std::size_t step = 0; step < ampVoicings.size(); ++step) {
            const std::size_t index = (pass == 0)
                ? step : (ampVoicings.size() - 1 - step);
            transitionAmp.setSettings(
                guitarsuite::dsp::settingsFor(ampVoicings[index]));
            for (int n = 0; n < 256; ++n) {
                const float time = static_cast<float>(n) / 48000.0f;
                const float inputSample = 0.22f * std::sin(
                    2.0f * 3.14159265358979323846f * 110.0f * time)
                    + 0.12f * std::sin(
                    2.0f * 3.14159265358979323846f * 880.0f * time)
                    + 0.05f * std::sin(
                    2.0f * 3.14159265358979323846f * 4100.0f * time);
                const float output = transitionAmp.processSample(inputSample);
                if (!std::isfinite(output) || std::abs(output) > 3.0f) {
                    std::fprintf(stderr,
                        "Rapid amp transition exceeded bound: pass=%d voice=%zu sample=%d output=%g\n",
                        pass, index, n, static_cast<double>(output));
                    return fail("Rapid amp-voice transition stability test failed");
                }
            }
        }
    }

    // Power-stage supply sag should respond to sustained level and recover
    // after the signal stops. This is a dynamics prototype, not a tube model.
    guitarsuite::dsp::PowerStageSag sagOff;
    guitarsuite::dsp::PowerStageSag sagOn;
    sagOff.prepare(48000.0);
    sagOn.prepare(48000.0);
    guitarsuite::dsp::PowerStageSag::Settings noSag;
    noSag.amount = 0.0f;
    sagOff.setSettings(noSag);
    guitarsuite::dsp::PowerStageSag::Settings strongSag;
    strongSag.amount = 0.70f;
    strongSag.attackMs = 10.0f;
    strongSag.releaseMs = 120.0f;
    sagOn.setSettings(strongSag);
    float noSagOutput = 0.0f;
    float sagOutput = 0.0f;
    for (int n = 0; n < 24000; ++n) {
        noSagOutput = sagOff.processSample(0.8f);
        sagOutput = sagOn.processSample(0.8f);
    }
    if (!(sagOutput < noSagOutput * 0.65f) ||
        !(sagOn.envelope() > 0.7f))
        return fail("Power-stage sag sustained-load response test failed");
    const float loadedEnvelope = sagOn.envelope();
    for (int n = 0; n < 4800; ++n)
        (void)sagOn.processSample(0.0f);
    if (!(sagOn.envelope() < loadedEnvelope * 0.5f))
        return fail("Power-stage sag release recovery test failed");
    if (!std::isfinite(sagOn.processSample(
            std::numeric_limits<float>::quiet_NaN())))
        return fail("Power-stage sag non-finite recovery test failed");

    // Verify that the sag stage is actually wired into AmpPreamp, rather than
    // only testing PowerStageSag as an isolated utility.
    guitarsuite::dsp::AmpPreamp ampWithoutSag;
    guitarsuite::dsp::AmpPreamp ampWithSag;
    ampWithoutSag.prepare(48000.0);
    ampWithSag.prepare(48000.0);
    guitarsuite::dsp::AmpPreamp::Settings ampDrySettings;
    ampDrySettings.drive = 16.0f;
    ampDrySettings.powerSagAmount = 0.0f;
    auto ampSagSettings = ampDrySettings;
    ampSagSettings.powerSagAmount = 0.70f;
    ampSagSettings.powerSagAttackMs = 10.0f;
    ampSagSettings.powerSagReleaseMs = 120.0f;
    ampWithoutSag.setSettings(ampDrySettings);
    ampWithSag.setSettings(ampSagSettings);
    double ampWithoutSagEnergy = 0.0;
    double ampWithSagEnergy = 0.0;
    constexpr int ampSagSamples = 24000;
    for (int n = 0; n < ampSagSamples; ++n) {
        const float inputSample = 0.65f * std::sin(
            2.0f * 3.14159265358979323846f * 220.0f *
            static_cast<float>(n) / 48000.0f);
        const float withoutSag = ampWithoutSag.processSample(inputSample);
        const float withSag = ampWithSag.processSample(inputSample);
        if (!std::isfinite(withoutSag) || !std::isfinite(withSag))
            return fail("Amp preamp integrated sag finite-output test failed");
        if (n >= 12000) {
            ampWithoutSagEnergy += static_cast<double>(withoutSag) * withoutSag;
            ampWithSagEnergy += static_cast<double>(withSag) * withSag;
        }
    }
    if (!(ampWithSagEnergy < ampWithoutSagEnergy * 0.80))
        return fail("Amp preamp integrated sag response test failed");

    // Cabinet FIR: exact impulse response, bounded size, invalid-data safety,
    // and identity fallback. This validates the short FIR foundation, not a
    // production-length partitioned cabinet convolution engine.
    guitarsuite::dsp::CabinetFir cabinet;
    constexpr std::array<float, 4> testIr{0.5f, -0.25f, 0.125f, 0.0625f};
    if (!cabinet.setImpulseResponse(testIr.data(), testIr.size()) ||
        cabinet.tapCount() != testIr.size())
        return fail("Cabinet FIR IR setup test failed");
    if (!near(cabinet.processSample(1.0f), testIr[0]) ||
        !near(cabinet.processSample(0.0f), testIr[1]) ||
        !near(cabinet.processSample(0.0f), testIr[2]) ||
        !near(cabinet.processSample(0.0f), testIr[3]))
        return fail("Cabinet FIR impulse response test failed");
    if (cabinet.setImpulseResponse(testIr.data(),
            guitarsuite::dsp::CabinetFir::maxTaps + 1))
        return fail("Cabinet FIR maximum-tap guard test failed");
    constexpr std::array<float, 2> invalidIr{
        1.0f, std::numeric_limits<float>::quiet_NaN()
    };
    if (cabinet.setImpulseResponse(invalidIr.data(), invalidIr.size()))
        return fail("Cabinet FIR non-finite IR rejection test failed");
    cabinet.clear();
    if (cabinet.tapCount() != 1 || !near(cabinet.processSample(0.375f), 0.375f))
        return fail("Cabinet FIR identity fallback test failed");

    // AmpPreamp owns and runs the cabinet FIR as its final stage.
    guitarsuite::dsp::AmpPreamp ampWithCabinet;
    ampWithCabinet.prepare(48000.0);
    if (!ampWithCabinet.setCabinetImpulseResponse(testIr.data(), testIr.size()))
        return fail("Amp preamp cabinet IR configuration test failed");
    ampWithCabinet.reset();
    if (!std::isfinite(ampWithCabinet.processSample(0.25f)))
        return fail("Amp preamp cabinet FIR finite-output test failed");

    // Peak/RMS telemetry: finite-safe input, bounded ballistics and dB conversion.
    guitarsuite::dsp::LevelMeter meter;
    meter.prepare(48000.0);
    guitarsuite::dsp::LevelMeter::Settings meterSettings;
    meterSettings.peakReleaseMs = 50.0f;
    meterSettings.rmsWindowMs = 100.0f;
    meter.setSettings(meterSettings);
    std::array<float, 48000> meterTone{};
    meterTone.fill(0.5f);
    meter.processBlock(meterTone.data(), meterTone.size());
    if (!near(meter.peakLinear(), 0.5f, 1.0e-4f) ||
        !near(meter.rmsLinear(), 0.5f, 1.0e-3f) ||
        !near(meter.peakDb(), -6.0206f, 0.01f) ||
        !near(meter.rmsDb(), -6.0206f, 0.01f))
        return fail("Level meter steady-state peak/RMS and dB test failed");
    meter.processSample(1.0f);
    if (!near(meter.peakLinear(), 1.0f, 1.0e-4f))
        return fail("Level meter peak attack test failed");
    for (int n = 0; n < 48000; ++n)
        meter.processSample(0.0f);
    if (!(meter.peakLinear() < 0.02f) || !(meter.rmsLinear() < 0.02f))
        return fail("Level meter peak/RMS release test failed");
    meter.processSample(std::numeric_limits<float>::quiet_NaN());
    meter.processSample(std::numeric_limits<float>::infinity());
    meter.processSample(0.25f);
    if (!std::isfinite(meter.peakDb()) || !std::isfinite(meter.rmsDb()) ||
        !(meter.peakLinear() >= 0.25f))
        return fail("Level meter non-finite recovery test failed");
    meter.reset();
    meter.processBlock(nullptr, meterTone.size());
    if (!near(meter.peakLinear(), 0.0f) || !near(meter.rmsLinear(), 0.0f) ||
        !near(meter.peakDb(), -120.0f, 1.0e-3f))
        return fail("Level meter reset/null-block safety test failed");

    // AmpPreamp exposes pre-gate input and post-cabinet output telemetry.
    guitarsuite::dsp::AmpPreamp meteredAmp;
    meteredAmp.prepare(48000.0);
    for (int n = 0; n < 48000; ++n) {
        const float sample = 0.45f * std::sin(
            2.0f * 3.14159265358979323846f * 110.0f *
            static_cast<float>(n) / 48000.0f);
        (void)meteredAmp.processSample(sample);
    }
    std::fprintf(stderr, "METER DEBUG inPeak=%.6f inRms=%.6f outPeak=%.6f outRms=%.6f\\n", meteredAmp.inputPeak(), meteredAmp.inputRms(), meteredAmp.outputPeak(), meteredAmp.outputRms());
    if (!near(meteredAmp.inputPeak(), 0.45f, 1.0e-3f) ||
        !(meteredAmp.inputRms() > 0.25f && meteredAmp.inputRms() < 0.34f) ||
        !(meteredAmp.outputPeak() > 0.0f) ||
        !(meteredAmp.outputRms() > 0.0f) ||
        !std::isfinite(meteredAmp.outputRms()))
        return fail("Amp preamp integrated input/output metering test failed");
    meteredAmp.reset();
    if (!near(meteredAmp.inputPeak(), 0.0f) ||
        !near(meteredAmp.outputPeak(), 0.0f))
        return fail("Amp preamp meter reset test failed");

    return 0;
}
