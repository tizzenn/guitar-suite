// GuitarSuite.cpp
// SPDX-License-Identifier: GPL-3.0-only
//
// First host-integration prototype: a clean, gain-staged stereo utility effect.
// This deliberately does not pretend to be the finished amp or acoustic engine.

#include "mpc_plugin.h"
#include "dsp/smoother.h"
#include "../../../include/guitarsuite/dsp/OversampledSaturator2x.hpp"

#include <algorithm>
#include <cmath>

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
        info.latencySamples = guitarsuite::dsp::OversampledSaturator2x::latencySamples;\n        info.tailSamples = 16; // Flush the short FIR history after input stops.
        return info;
    }

    GuitarSuite() : mpc::Plugin(makeInfo())
    {
        addParam(mpc::floatParam("input", "Input", -24.0f, 24.0f, 0.0f, "dB", 1));
        addParam(mpc::floatParam("output", "Output", -24.0f, 12.0f, 0.0f, "dB", 1));
        addParam(mpc::floatParam("drive", "Drive", 0.0f, 36.0f, 0.0f, "dB", 1));
        addParam(mpc::floatParam("mix", "Mix", 0.0f, 100.0f, 100.0f, "%", 0));
        addParam(mpc::boolParam("bypass", "Bypass", false));
    }

    void prepare(double sampleRate, int /*maxBlockSize*/) override
    {
        inputGain_.setTime(20.0f, sampleRate);
        outputGain_.setTime(20.0f, sampleRate);
        drive_.setTime(20.0f, sampleRate);
        mix_.setTime(20.0f, sampleRate);
        active_.setTime(10.0f, sampleRate);
        inputGain_.snap(1.0f);
        outputGain_.snap(1.0f);
        drive_.snap(1.0f);
        mix_.snap(1.0f);
        active_.snap(1.0f);
    }

    void reset() override
    {
        inputGain_.snap(dbToGain(get(kInputTrim)));
        outputGain_.snap(dbToGain(get(kOutputTrim)));
        drive_.snap(dbToGain(get(kDrive)));
        mix_.snap(get(kMix) * 0.01f);
        active_.snap(getBool(kBypass) ? 0.0f : 1.0f);
    }

    void process(mpc::ProcessContext& ctx) override
    {
        // Effects on MPC are hosted as 2-in/2-out inserts. Still guard the
        // host contract so malformed/empty calls never dereference null data.
        if (ctx.numFrames <= 0 || ctx.numInputs < 2 || ctx.numOutputs < 2 ||
            ctx.inputs == nullptr || ctx.outputs == nullptr ||
            ctx.inputs[0] == nullptr || ctx.inputs[1] == nullptr ||
            ctx.outputs[0] == nullptr || ctx.outputs[1] == nullptr)
            return;

        inputGain_.setTarget(dbToGain(get(kInputTrim)));
        outputGain_.setTarget(dbToGain(get(kOutputTrim)));
        drive_.setTarget(dbToGain(get(kDrive)));
        mix_.setTarget(std::clamp(get(kMix) * 0.01f, 0.0f, 1.0f));
        active_.setTarget(getBool(kBypass) ? 0.0f : 1.0f);

        const float* inL = ctx.inputs[0];
        const float* inR = ctx.inputs[1];
        float* outL = ctx.outputs[0];
        float* outR = ctx.outputs[1];

        for (int frame = 0; frame < ctx.numFrames; ++frame)
        {
            // MPC processes effects in place. Read both channels before writing
            // either output sample so no input data is overwritten prematurely.
            const float dryL = inL[frame];
            const float dryR = inR[frame];

            const float input = inputGain_.process();
            const float output = outputGain_.process();
            const float drive = drive_.process();
            const float wet = mix_.process();
            const float active = active_.process();

            // The current processor is intentionally a gain-only parallel path. Input
            // trim feeds the wet branch, Mix blends it with the untrimmed dry
            // branch, and Output trim controls the combined signal. Future DSP
            // modules will sit after input trim and before this blend.
            const float wetL = guitarsuite::dsp::SoftSaturator::processSample(dryL * input, drive);
            const float wetR = guitarsuite::dsp::SoftSaturator::processSample(dryR * input, drive);
            const float blendedL = (dryL + (wetL - dryL) * wet) * output;
            const float blendedR = (dryR + (wetR - dryR) * wet) * output;

            // Smoothed bypass avoids an abrupt discontinuity when toggled.
            outL[frame] = dryL + (blendedL - dryL) * active;
            outR[frame] = dryR + (blendedR - dryR) * active;
        }
    }

private:
    static float dbToGain(float decibels)
    {
        const float safeDb = std::isfinite(decibels) ? std::clamp(decibels, -60.0f, 24.0f) : 0.0f;
        return std::pow(10.0f, safeDb * 0.05f);
    }

    mpc::dsp::Smoother inputGain_;
    mpc::dsp::Smoother outputGain_;
    mpc::dsp::Smoother drive_;
    mpc::dsp::Smoother mix_;
    mpc::dsp::Smoother active_;\n    guitarsuite::dsp::OversampledSaturator2x saturatorL_;\n    guitarsuite::dsp::OversampledSaturator2x saturatorR_;
};

MPC_PLUGIN_ENTRY(GuitarSuite)
