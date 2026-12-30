#pragma once

#include "AmpPreamp.hpp"

namespace guitarsuite::dsp {

// Starting-point gain/filter voicings for the first amp-preamp engine.
// These are parameter sets for the current prototype, not circuit models
// or claims of equivalence to particular commercial amplifiers.
enum class AmpVoicing {
    ModernTight,
    ModernLead,
    ThrashEdge,
    DoomSludge,
    BritishClassicCrunch,
    VintageComboBreakup,
    GrittyPunk
};

[[nodiscard]] inline AmpPreamp::Settings settingsFor(AmpVoicing voicing) noexcept {
    AmpPreamp::Settings settings;
    switch (voicing) {
    case AmpVoicing::ModernTight:
        settings.inputHighPassHz = 110.0f;
        settings.preampLowPassHz = 7200.0f;
        settings.drive = 24.0f;
        settings.bassDb = -2.0f;
        settings.midDb = 3.0f;
        settings.trebleDb = 2.0f;
        settings.outputLowPassHz = 8500.0f;
        settings.powerSagAmount = 0.12f;
        settings.powerSagAttackMs = 7.0f;
        settings.powerSagReleaseMs = 75.0f;
        break;
    case AmpVoicing::ModernLead:
        settings.inputHighPassHz = 75.0f;
        settings.preampLowPassHz = 9800.0f;
        settings.drive = 30.0f;
        settings.bassDb = 1.0f;
        settings.midDb = 3.5f;
        settings.trebleDb = 1.5f;
        settings.outputLowPassHz = 10500.0f;
        settings.powerSagAmount = 0.30f;
        settings.powerSagAttackMs = 18.0f;
        settings.powerSagReleaseMs = 180.0f;
        break;
    case AmpVoicing::ThrashEdge:
        settings.inputHighPassHz = 100.0f;
        settings.preampLowPassHz = 8000.0f;
        settings.drive = 22.0f;
        settings.bassDb = -1.0f;
        settings.midDb = 4.0f;
        settings.trebleDb = 3.0f;
        settings.outputLowPassHz = 9200.0f;
        settings.powerSagAmount = 0.16f;
        settings.powerSagAttackMs = 5.0f;
        settings.powerSagReleaseMs = 80.0f;
        break;
    case AmpVoicing::DoomSludge:
        settings.inputHighPassHz = 42.0f;
        settings.preampLowPassHz = 6200.0f;
        settings.drive = 32.0f;
        settings.bassDb = 4.0f;
        settings.midDb = 1.0f;
        settings.trebleDb = -2.0f;
        settings.outputLowPassHz = 7600.0f;
        settings.powerSagAmount = 0.48f;
        settings.powerSagAttackMs = 28.0f;
        settings.powerSagReleaseMs = 260.0f;
        break;
    case AmpVoicing::BritishClassicCrunch:
        settings.inputHighPassHz = 65.0f;
        settings.preampLowPassHz = 10500.0f;
        settings.drive = 10.0f;
        settings.bassDb = 1.0f;
        settings.midDb = 2.5f;
        settings.trebleDb = 2.0f;
        settings.outputLowPassHz = 11500.0f;
        settings.powerSagAmount = 0.26f;
        settings.powerSagAttackMs = 15.0f;
        settings.powerSagReleaseMs = 160.0f;
        break;
    case AmpVoicing::VintageComboBreakup:
        settings.inputHighPassHz = 55.0f;
        settings.preampLowPassHz = 11500.0f;
        settings.drive = 5.0f;
        settings.bassDb = 1.5f;
        settings.midDb = 1.0f;
        settings.trebleDb = 1.5f;
        settings.outputLowPassHz = 12500.0f;
        settings.powerSagAmount = 0.20f;
        settings.powerSagAttackMs = 20.0f;
        settings.powerSagReleaseMs = 220.0f;
        break;
    case AmpVoicing::GrittyPunk:
        settings.inputHighPassHz = 90.0f;
        settings.preampLowPassHz = 6800.0f;
        settings.drive = 18.0f;
        settings.bassDb = 0.0f;
        settings.midDb = 3.0f;
        settings.trebleDb = 2.5f;
        settings.outputLowPassHz = 8200.0f;
        settings.powerSagAmount = 0.10f;
        settings.powerSagAttackMs = 4.0f;
        settings.powerSagReleaseMs = 65.0f;
        break;
    }
    return settings;
}

} // namespace guitarsuite::dsp
