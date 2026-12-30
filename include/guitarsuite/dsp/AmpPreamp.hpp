#pragma once

#include "Biquad.hpp"
#include "CabinetFir.hpp"
#include "OversampledSaturator2x.hpp"
#include "NoiseGate.hpp"
#include "LevelMeter.hpp"
#include "PowerStageSag.hpp"

#include <algorithm>
#include <cmath>

namespace guitarsuite::dsp {

// Amp-preamp signal-chain prototype. It includes an envelope-based supply-sag
// approximation and a bounded short cabinet FIR; circuit-specific power stages,
// speaker interaction and production-length partitioned cabinet convolution
// are not implemented yet.
class AmpPreamp final {
public:
    struct Settings {
        float inputHighPassHz = 70.0f;
        float preampLowPassHz = 9000.0f;
        float drive = 8.0f;
        SaturationMode saturationMode = SaturationMode::Symmetric;
        float secondStageDrive = 0.0f;
        SaturationMode secondStageMode = SaturationMode::Asymmetric;
        float bassDb = 0.0f;
        float midDb = 0.0f;
        float trebleDb = 0.0f;
        float outputLowPassHz = 10000.0f;
        float gateThresholdDb = -100.0f;
        float cabinetHighPassHz = 70.0f;
        float cabinetLowPassHz = 7000.0f;
        float cabinetPresenceDb = 1.0f;
        float cabinetBodyDb = 0.0f;
        float powerSagAmount = 0.22f;
        float powerSagAttackMs = 12.0f;
        float powerSagReleaseMs = 120.0f;
    };

    static constexpr int latencySamples = OversampledSaturator2x::latencySamples;

    void prepare(double sampleRate) noexcept {
        sampleRate_ = std::isfinite(sampleRate)
            ? std::clamp(sampleRate, 8000.0, 192000.0) : 48000.0;
        reset();
        powerStage_.prepare(sampleRate_);
        noiseGate_.prepare(sampleRate_);
        inputMeter_.prepare(sampleRate_);
        outputMeter_.prepare(sampleRate_);
        setSettings(Settings{});
    }

    // Call at a safe block boundary, not from inside the per-sample loop.
    // Filter coefficients are designed here; processSample() is allocation-free.
    void setSettings(const Settings& settings) noexcept {
        const float highPassHz = finiteClamp(settings.inputHighPassHz, 20.0f, 250.0f, 70.0f);
        const float preLowPassHz = finiteClamp(settings.preampLowPassHz, 2000.0f, 18000.0f, 9000.0f);
        const float postLowPassHz = finiteClamp(settings.outputLowPassHz, 2500.0f, 18000.0f, 10000.0f);
        const float bassDb = finiteClamp(settings.bassDb, -12.0f, 12.0f, 0.0f);
        const float midDb = finiteClamp(settings.midDb, -12.0f, 12.0f, 0.0f);
        const float trebleDb = finiteClamp(settings.trebleDb, -12.0f, 12.0f, 0.0f);
        const float cabinetHighPassHz = finiteClamp(
            settings.cabinetHighPassHz, 25.0f, 250.0f, 70.0f);
        const float cabinetLowPassHz = finiteClamp(
            settings.cabinetLowPassHz, 2000.0f, 12000.0f, 7000.0f);
        const float cabinetPresenceDb = finiteClamp(
            settings.cabinetPresenceDb, -6.0f, 6.0f, 1.0f);
        const float cabinetBodyDb = finiteClamp(
            settings.cabinetBodyDb, -6.0f, 6.0f, 0.0f);
        drive_ = finiteClamp(settings.drive, 1.0f, 64.0f, 8.0f);
        NoiseGate::Settings gateSettings;
        gateSettings.thresholdDb = finiteClamp(
            settings.gateThresholdDb, -100.0f, -25.0f, -100.0f);
        noiseGate_.setSettings(gateSettings);

        const int coefficientSmoothingSamples = std::clamp(
            static_cast<int>(std::lround(sampleRate_ * 0.015)), 1, 8192);
        saturator_.setMode(settings.saturationMode, coefficientSmoothingSamples);
        saturator_.setSecondStage(
            finiteClamp(settings.secondStageDrive, 0.0f, 16.0f, 0.0f),
            settings.secondStageMode, coefficientSmoothingSamples);
        inputHighPass_.setCoefficientsSmoothed(
            Biquad::highPass(sampleRate_, highPassHz, 0.70710678f),
            coefficientSmoothingSamples);
        preampLowPass_.setCoefficientsSmoothed(
            Biquad::lowPass(sampleRate_, preLowPassHz, 0.70710678f),
            coefficientSmoothingSamples);
        outputLowPass_.setCoefficientsSmoothed(
            Biquad::lowPass(sampleRate_, postLowPassHz, 0.70710678f),
            coefficientSmoothingSamples);
        bass_.setCoefficientsSmoothed(
            Biquad::peak(sampleRate_, 120.0f, 0.7f, bassDb),
            coefficientSmoothingSamples);
        mid_.setCoefficientsSmoothed(
            Biquad::peak(sampleRate_, 750.0f, 0.8f, midDb),
            coefficientSmoothingSamples);
        treble_.setCoefficientsSmoothed(
            Biquad::peak(sampleRate_, 3200.0f, 0.7f, trebleDb),
            coefficientSmoothingSamples);
        cabinetHighPass_.setCoefficientsSmoothed(
            Biquad::highPass(sampleRate_, cabinetHighPassHz, 0.70710678f),
            coefficientSmoothingSamples);
        cabinetLowPass_.setCoefficientsSmoothed(
            Biquad::lowPass(sampleRate_, cabinetLowPassHz, 0.70710678f),
            coefficientSmoothingSamples);
        cabinetPresence_.setCoefficientsSmoothed(
            Biquad::peak(sampleRate_, 3200.0f, 0.8f, cabinetPresenceDb),
            coefficientSmoothingSamples);
        cabinetBody_.setCoefficientsSmoothed(
            Biquad::peak(sampleRate_, 160.0f, 0.8f, cabinetBodyDb),
            coefficientSmoothingSamples);
        PowerStageSag::Settings powerSettings;
        powerSettings.amount = finiteClamp(settings.powerSagAmount, 0.0f, 0.85f, 0.22f);
        powerSettings.attackMs = finiteClamp(settings.powerSagAttackMs, 1.0f, 100.0f, 12.0f);
        powerSettings.releaseMs = finiteClamp(settings.powerSagReleaseMs, 10.0f, 1000.0f, 120.0f);
        powerStage_.setSettings(powerSettings);
    }

    void setGateThresholdDb(float thresholdDb) noexcept {
        noiseGate_.setThresholdDb(thresholdDb);
    }

    void reset() noexcept {
        noiseGate_.reset();
        inputMeter_.reset();
        outputMeter_.reset();
        inputHighPass_.reset();
        preampLowPass_.reset();
        outputLowPass_.reset();
        bass_.reset();
        mid_.reset();
        treble_.reset();
        cabinetHighPass_.reset();
        cabinetLowPass_.reset();
        cabinetPresence_.reset();
        cabinetBody_.reset();
        saturator_.reset();
        powerStage_.reset();
        cabinet_.reset();
    }

    // Configure/copy the cabinet response outside the audio callback.
    [[nodiscard]] bool setCabinetImpulseResponse(const float* impulse,
                                                 std::size_t tapCount) noexcept {
        return cabinet_.setImpulseResponse(impulse, tapCount);
    }

    void clearCabinetImpulseResponse() noexcept { cabinet_.clear(); }

    [[nodiscard]] float processSample(float input) noexcept {
        float delayedDry = 0.0f;
        return processSample(input, drive_, delayedDry);
    }

    // The host may smooth Drive per sample. Keep filter coefficients static
    // during the audio callback while allowing the nonlinear stage's drive
    // amount to follow that smoothed control.
    [[nodiscard]] float processSample(float input, float drive,
                                      float& delayedDry) noexcept {
        const float finiteInput = std::isfinite(input) ? input : 0.0f;
        inputMeter_.processSample(finiteInput);
        const float safeInput = noiseGate_.processSample(finiteInput);
        const float preFiltered = preampLowPass_.processSample(
            inputHighPass_.processSample(safeInput));
        const float saturated = saturator_.processSample(preFiltered, drive, delayedDry);
        const float powerOutput = powerStage_.processSample(saturated);
        float output = outputLowPass_.processSample(powerOutput);
        output = bass_.processSample(output);
        output = mid_.processSample(output);
        output = treble_.processSample(output);
        output = cabinetHighPass_.processSample(output);
        output = cabinetLowPass_.processSample(output);
        output = cabinetBody_.processSample(output);
        output = cabinetPresence_.processSample(output);
        output = cabinet_.processSample(output);
        outputMeter_.processSample(output);
        return output;
    }

    // Audio-thread snapshots only; cross-thread UI publication belongs in the host wrapper.
    [[nodiscard]] float inputPeak() const noexcept { return inputMeter_.peakLinear(); }
    [[nodiscard]] float inputRms() const noexcept { return inputMeter_.rmsLinear(); }
    [[nodiscard]] float inputPeakDb() const noexcept { return inputMeter_.peakDb(); }
    [[nodiscard]] float inputRmsDb() const noexcept { return inputMeter_.rmsDb(); }
    [[nodiscard]] float outputPeak() const noexcept { return outputMeter_.peakLinear(); }
    [[nodiscard]] float outputRms() const noexcept { return outputMeter_.rmsLinear(); }
    [[nodiscard]] float outputPeakDb() const noexcept { return outputMeter_.peakDb(); }
    [[nodiscard]] float outputRmsDb() const noexcept { return outputMeter_.rmsDb(); }

private:
    static float finiteClamp(float value, float minimum, float maximum,
                             float fallback) noexcept {
        return std::isfinite(value) ? std::clamp(value, minimum, maximum) : fallback;
    }

    double sampleRate_ = 48000.0;
    float drive_ = 8.0f;
    NoiseGate noiseGate_;
    LevelMeter inputMeter_;
    LevelMeter outputMeter_;
    Biquad inputHighPass_;
    Biquad preampLowPass_;
    Biquad outputLowPass_;
    Biquad bass_;
    Biquad mid_;
    Biquad treble_;
    Biquad cabinetHighPass_;
    Biquad cabinetLowPass_;
    Biquad cabinetPresence_;
    Biquad cabinetBody_;
    OversampledSaturator2x saturator_;
    PowerStageSag powerStage_;
    CabinetFir cabinet_;
};

} // namespace guitarsuite::dsp
