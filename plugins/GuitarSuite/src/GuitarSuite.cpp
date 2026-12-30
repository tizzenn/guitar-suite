// GuitarSuite.cpp
// SPDX-License-Identifier: GPL-3.0-only
//
// First host-integration prototype: a clean, gain-staged stereo utility effect.
// This deliberately does not pretend to be the finished amp or acoustic engine.

#include "mpc_plugin.h"
#include "dsp/smoother.h"

#include <cmath>

class GuitarSuite final : public mpc::Plugin
{
public:
    enum Parameter
    {
        kInputTrim,
        kOutputTrim,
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
        info.tailSamples = 0;
        return info;
    }

    GuitarSuite() : mpc::Plugin(makeInfo())
    {
        addParam(mpc::floatParam("input", "Input", -24.0f, 24.0f, 0.0f, "dB", 1));
        addParam(mpc::floatParam("output", "Output", -24.0f, 12.0f, 0.0f, "dB", 1));
        addParam(mpc::floatParam("mix", "Mix", 0.0f, 100.0f, 100.0f, "%", 0));
        addParam(mpc::boolParam("bypass", "Bypass", false));
    }

    void prepare(double sampleRate, int /*maxBlockSize*/) override
    {
        inputGain_.setTime(20.0f, sampleRate);
        outputGain_.setTime(20.0f, sampleRate);
        mix_.setTime(20.0f, sampleRate);
        inputGain_.snap(1.0f);
        outputGain_.snap(1.0f);
        mix_.snap(1.0f);
    }

    void reset() override
    {
        inputGain_.snap(dbToGain(get(kInputTrim)));
        outputGain_.snap(dbToGain(get(kOutputTrim)));
        mix_.snap(get(kMix) * 0.01f);
    }

    void process(mpc::ProcessContext& ctx) override
    {
        inputGain_.setTarget(dbToGain(get(kInputTrim)));
        outputGain_.setTarget(dbToGain(get(kOutputTrim)));
        mix_.setTarget(get(kMix) * 0.01f);

        const float* inL = ctx.inputs[0];
        const float* inR = ctx.numInputs > 1 ? ctx.inputs[1] : ctx.inputs[0];
        float* outL = ctx.outputs[0];
        float* outR = ctx.numOutputs > 1 ? ctx.outputs[1] : ctx.outputs[0];
        const bool bypass = getBool(kBypass);

        for (int frame = 0; frame < ctx.numFrames; ++frame)
        {
            const float dryL = inL[frame];
            const float dryR = inR[frame];

            if (bypass)
            {
                outL[frame] = dryL;
                outR[frame] = dryR;
                continue;
            }

            const float input = inputGain_.process();
            const float output = outputGain_.process();
            const float wet = mix_.process();
            const float processedL = dryL * input * output;
            const float processedR = dryR * input * output;

            outL[frame] = dryL + (processedL - dryL) * wet;
            outR[frame] = dryR + (processedR - dryR) * wet;
        }
    }

private:
    static float dbToGain(float decibels)
    {
        return std::pow(10.0f, decibels * 0.05f);
    }

    mpc::dsp::Smoother inputGain_;
    mpc::dsp::Smoother outputGain_;
    mpc::dsp::Smoother mix_;
};

MPC_PLUGIN_ENTRY(GuitarSuite)
