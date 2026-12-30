// GuitarSuite.cpp
// SPDX-License-Identifier: GPL-3.0-only
//
// MPC host integration prototype: gain staging and a 2x oversampled
// nonlinear stage. This is not yet the finished amp/acoustic engine.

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
        info.latencySamples = guitarsuite::dsp::OversampledSaturator2x::latencySamples;
        info.tailSamples = 16; // Flush the short FIR history after input stops.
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
        saturatorL_.reset();
        saturatorR_.reset();
    }

    void reset() override
    {
        inputGain_.snap(dbToGain(get(kInputTrim)));
        outputGain_.snap(dbToGain(get(kOutputTrim)));
        drive_.snap(dbToGain(get(kDrive)));
        mix_.snap(get(kMix) * 0.01f);
        active_.snap(getBool(kBypass) ? 0.0f : 1.0f);
        saturatorL_.reset();
        saturatorR_.reset();
    }

    void process(mpc::ProcessContext& ctx) override
    {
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
            const float drive = drive_.process();
            const float wet = mix_.process();
            const float active = active_.process();

            float delayedDryL = 0.0f;
            float delayedDryR = 0.0f;
            const float wetL = saturatorL_.processSample(dryL * input, drive, delayedDryL);
            const float wetR = saturatorR_.processSample(dryR * input, drive, delayedDryR);

            const float blendedL = (delayedDryL + (wetL - delayedDryL) * wet) * output;
            const float blendedR = (delayedDryR + (wetR - delayedDryR) * wet) * output;

            // Both paths share the declared 15-sample latency, keeping Mix
            // and the smoothed bypass phase-aligned.
            outL[frame] = delayedDryL + (blendedL - delayedDryL) * active;
            outR[frame] = delayedDryR + (blendedR - delayedDryR) * active;
        }
    }

private:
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
    guitarsuite::dsp::OversampledSaturator2x saturatorL_;
    guitarsuite::dsp::OversampledSaturator2x saturatorR_;
};

MPC_PLUGIN_ENTRY(GuitarSuite)
