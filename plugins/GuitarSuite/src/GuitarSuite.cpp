// GuitarSuite.cpp
// SPDX-License-Identifier: GPL-3.0-only
//
// MPC host integration prototype: selectable amp voicings, filtered preamp,
// 2x oversampled nonlinear stage and latency-aligned parallel mix. The
// power-stage and cabinet stages remain bounded DSP prototypes.

#include "mpc_plugin.h"
#include "dsp/smoother.h"
#include "../../../include/guitarsuite/dsp/AmpPreamp.hpp"
#include "../../../include/guitarsuite/dsp/AmpVoicing.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include <utility>

class GuitarSuite final : public mpc::Plugin
{
public:
    enum Parameter
    {
        kInputTrim,
        kOutputTrim,
        kDrive,
        kMix,
        kBypass,
        kAmpVoice,
        kGate,
        kParameterCount
    };

    static mpc::PluginInfo makeInfo()
    {
        mpc::PluginInfo info;
        info.name = "Guitar Suite";
        info.vendor = "tizzenn";
        info.uniqueId = MPC_FOURCC('G', 't', 'S', '1');
        info.version = 100;
        info.isInstrument = false;
        info.numInputs = 2;
        info.numOutputs = 2;
        info.latencySamples = guitarsuite::dsp::AmpPreamp::latencySamples;
        info.tailSamples = 1; // No time-based effect tail; cabinet FIR is identity by default.
        return info;
    }

    GuitarSuite() : mpc::Plugin(makeInfo())
    {
        addParam(mpc::floatParam("input", "Input", -24.0f, 24.0f, 0.0f, "dB", 1));
        addParam(mpc::floatParam("output", "Output", -24.0f, 12.0f, 0.0f, "dB", 1));
        addParam(mpc::floatParam("drive", "Drive", 0.0f, 200.0f, 100.0f, "%", 0));
        addParam(mpc::floatParam("mix", "Mix", 0.0f, 100.0f, 100.0f, "%", 0));
        addParam(mpc::boolParam("bypass", "Bypass", false));
        addParam(mpc::floatParam("gate", "Gate", 0.0f, 100.0f, 0.0f, "%", 0));
        addParam(mpc::choiceParam("amp", "Amp", {
            "Modern Tight", "Modern Lead", "Thrash Edge", "Doom / Sludge",
            "British Crunch", "Vintage Combo", "Gritty Punk",
            "American Clean", "Blackface Clean", "British Chime",
            "British Hot-Rod Lead", "American Modern High Gain",
            "Boutique Smooth OD", "Grunge"
        }, 0));

        // Factory programs are complete parameter snapshots. Amp voicings
        // remain independently selectable/editable after loading a program.
        auto program = [this](const char* name, int voice,
                              float inputDb, float outputDb,
                              float mixPercent, float gatePercent) {
            std::vector<float> values;
            values.reserve(kParameterCount);
            for (int i = 0; i < kParameterCount; ++i)
                values.push_back(param(i).def);
            values[kInputTrim] = inputDb;
            values[kOutputTrim] = outputDb;
            values[kDrive] = 100.0f;
            values[kMix] = mixPercent;
            values[kAmpVoice] = static_cast<float>(voice);
            values[kGate] = gatePercent;
            addProgram(name, std::move(values));
        };
        program("Modern Tight Rhythm", 0, 0.0f, -3.0f, 100.0f, 18.0f);
        program("Modern Lead Sustain", 1, 0.0f, -4.0f, 100.0f, 12.0f);
        program("Thrash Attack", 2, 0.0f, -3.0f, 100.0f, 25.0f);
        program("Doom Wall", 3, 0.0f, -5.0f, 100.0f, 8.0f);
        program("British Classic Crunch", 4, 0.0f, -2.0f, 100.0f, 8.0f);
        program("Vintage Combo Breakup", 5, 0.0f, -1.0f, 100.0f, 0.0f);
        program("Gritty Punk", 6, 0.0f, -2.0f, 100.0f, 18.0f);
        program("American Clean", 7, 0.0f, -1.0f, 100.0f, 0.0f);
        program("Blackface Sparkle", 8, 0.0f, -1.0f, 100.0f, 0.0f);
        program("British Chime", 9, 0.0f, -1.5f, 100.0f, 0.0f);
        program("British Hot-Rod Lead", 10, 0.0f, -3.0f, 100.0f, 12.0f);
        program("American Modern Gain", 11, 0.0f, -3.0f, 100.0f, 20.0f);
        program("Boutique Smooth Drive", 12, 0.0f, -1.5f, 100.0f, 0.0f);
        program("Grunge Wall", 13, 0.0f, -2.0f, 100.0f, 8.0f);
    }

    void prepare(double sampleRate, int /*maxBlockSize*/) override
    {
        inputGain_.setTime(20.0f, sampleRate);
        outputGain_.setTime(20.0f, sampleRate);
        drive_.setTime(20.0f, sampleRate);
        mix_.setTime(20.0f, sampleRate);
        active_.setTime(10.0f, sampleRate);
        ampDrive_.setTime(20.0f, sampleRate);
        inputGain_.snap(1.0f);
        outputGain_.snap(1.0f);
        drive_.snap(100.0f);
        mix_.snap(1.0f);
        active_.snap(1.0f);
        ampL_.prepare(sampleRate);
        ampR_.prepare(sampleRate);
        applyAmpVoice(getInt(kAmpVoice));
        ampDrive_.snap(activeAmpDrive_);
    }

    void reset() override
    {
        inputGain_.snap(dbToGain(get(kInputTrim)));
        outputGain_.snap(dbToGain(get(kOutputTrim)));
        drive_.snap(std::clamp(get(kDrive), 0.0f, 200.0f));
        mix_.snap(get(kMix) * 0.01f);
        active_.snap(getBool(kBypass) ? 0.0f : 1.0f);
        ampL_.reset();
        ampR_.reset();
        applyAmpVoice(getInt(kAmpVoice));
        ampDrive_.snap(activeAmpDrive_);
    }

    void process(mpc::ProcessContext& ctx) override
    {
        if (ctx.numFrames <= 0 || ctx.numInputs < 2 || ctx.numOutputs < 2 ||
            ctx.inputs == nullptr || ctx.outputs == nullptr ||
            ctx.inputs[0] == nullptr || ctx.inputs[1] == nullptr ||
            ctx.outputs[0] == nullptr || ctx.outputs[1] == nullptr)
            return;

        const int requestedVoice = getInt(kAmpVoice);
        if (requestedVoice != activeAmpVoice_)
            applyAmpVoice(requestedVoice);

        inputGain_.setTarget(dbToGain(get(kInputTrim)));
        outputGain_.setTarget(dbToGain(get(kOutputTrim)));
        drive_.setTarget(std::clamp(get(kDrive), 0.0f, 200.0f));
        mix_.setTarget(std::clamp(get(kMix) * 0.01f, 0.0f, 1.0f));
        active_.setTarget(getBool(kBypass) ? 0.0f : 1.0f);
        ampDrive_.setTarget(activeAmpDrive_);
        const float gateAmount = std::clamp(get(kGate), 0.0f, 100.0f);
        const float gateThresholdDb = gateAmount <= 0.0f
            ? -100.0f : -80.0f + gateAmount * 0.35f;
        ampL_.setGateThresholdDb(gateThresholdDb);
        ampR_.setGateThresholdDb(gateThresholdDb);

        const float* inL = ctx.inputs[0];
        const float* inR = ctx.inputs[1];
        float* outL = ctx.outputs[0];
        float* outR = ctx.outputs[1];

        for (int frame = 0; frame < ctx.numFrames; ++frame)
        {
            // MPC normally processes inserts in-place: read both channels
            // before writing either output sample.
            // Keep invalid host samples out of both the wet and delayed-dry
            // paths. The waveshaper guards its own input, but the parallel
            // path must be sanitized too or NaNs could bypass the DSP safely.
            const float rawL = inL[frame];
            const float rawR = inR[frame];
            const float dryL = std::isfinite(rawL) ? rawL : 0.0f;
            const float dryR = std::isfinite(rawR) ? rawR : 0.0f;

            const float input = inputGain_.process();
            const float output = outputGain_.process();
            const float driveMultiplier = drive_.process() * 0.01f;
            const float voiceDrive = ampDrive_.process();
            const float drive = std::clamp(voiceDrive * driveMultiplier, 1.0f, 64.0f);
            const float wet = mix_.process();
            const float active = active_.process();

            float delayedDryL = 0.0f;
            float delayedDryR = 0.0f;
            const float wetL = ampL_.processSample(dryL * input, drive, delayedDryL);
            const float wetR = ampR_.processSample(dryR * input, drive, delayedDryR);

            const float blendedL = (delayedDryL + (wetL - delayedDryL) * wet) * output;
            const float blendedR = (delayedDryR + (wetR - delayedDryR) * wet) * output;

            // Both paths share the declared 15-sample latency, keeping Mix
            // and the smoothed bypass time-aligned.
            outL[frame] = delayedDryL + (blendedL - delayedDryL) * active;
            outR[frame] = delayedDryR + (blendedR - delayedDryR) * active;
        }
    }

private:
    void applyAmpVoice(int voice) noexcept
    {
        using guitarsuite::dsp::AmpVoicing;
        static constexpr AmpVoicing voices[] = {
            AmpVoicing::ModernTight, AmpVoicing::ModernLead,
            AmpVoicing::ThrashEdge, AmpVoicing::DoomSludge,
            AmpVoicing::BritishClassicCrunch,
            AmpVoicing::VintageComboBreakup, AmpVoicing::GrittyPunk,
            AmpVoicing::AmericanClean, AmpVoicing::BlackfaceClean,
            AmpVoicing::BritishChime, AmpVoicing::BritishHotRoddedLead,
            AmpVoicing::AmericanModernHighGain,
            AmpVoicing::BoutiqueSmoothOverdrive, AmpVoicing::Grunge
        };
        const int safeVoice = std::clamp(voice, 0, 13);
        const auto settings = guitarsuite::dsp::settingsFor(voices[safeVoice]);
        activeAmpDrive_ = settings.drive;
        ampL_.setSettings(settings);
        ampR_.setSettings(settings);
        activeAmpVoice_ = safeVoice;
    }

    static float dbToGain(float decibels)
    {
        const float safeDb = std::isfinite(decibels)
            ? std::clamp(decibels, -60.0f, 24.0f)
            : 0.0f;
        return std::pow(10.0f, safeDb * 0.05f);
    }

    mpc::dsp::Smoother inputGain_;
    mpc::dsp::Smoother outputGain_;
    mpc::dsp::Smoother drive_;
    mpc::dsp::Smoother mix_;
    mpc::dsp::Smoother active_;
    mpc::dsp::Smoother ampDrive_;
    int activeAmpVoice_ = -1;
    float activeAmpDrive_ = 8.0f;
    guitarsuite::dsp::AmpPreamp ampL_;
    guitarsuite::dsp::AmpPreamp ampR_;
};

MPC_PLUGIN_ENTRY(GuitarSuite)
