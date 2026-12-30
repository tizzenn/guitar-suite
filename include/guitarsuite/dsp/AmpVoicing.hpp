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
    GrittyPunk,
    AmericanClean,
    BlackfaceClean,
    BritishChime,
    BritishHotRoddedLead,
    AmericanModernHighGain,
    BoutiqueSmoothOverdrive,
    Grunge
};

[[nodiscard]] inline AmpPreamp::Settings settingsFor(AmpVoicing voicing) noexcept {
    AmpPreamp::Settings settings;
    switch (voicing) {
    case AmpVoicing::ModernTight:
        settings.cabinetHighPassHz = 80.0f;
        settings.cabinetLowPassHz = 6800.0f;
        settings.cabinetPresenceDb = 1.2f;
        settings.cabinetBodyDb = -1.0f;
        settings.secondStageDrive = 2.0f;
        settings.secondStageMode = SaturationMode::Harder;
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
        settings.cabinetHighPassHz = 75.0f;
        settings.cabinetLowPassHz = 6400.0f;
        settings.cabinetPresenceDb = 1.0f;
        settings.cabinetBodyDb = 0.0f;
        settings.secondStageDrive = 2.4f;
        settings.secondStageMode = SaturationMode::Asymmetric;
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
        settings.cabinetHighPassHz = 90.0f;
        settings.cabinetLowPassHz = 6500.0f;
        settings.cabinetPresenceDb = 2.0f;
        settings.cabinetBodyDb = -1.0f;
        settings.secondStageDrive = 2.2f;
        settings.secondStageMode = SaturationMode::Harder;
        settings.saturationMode = SaturationMode::Asymmetric;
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
        settings.cabinetHighPassHz = 55.0f;
        settings.cabinetLowPassHz = 5200.0f;
        settings.cabinetPresenceDb = -0.5f;
        settings.cabinetBodyDb = 2.0f;
        settings.secondStageDrive = 3.0f;
        settings.secondStageMode = SaturationMode::Harder;
        settings.saturationMode = SaturationMode::Harder;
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
        settings.cabinetHighPassHz = 70.0f;
        settings.cabinetLowPassHz = 6800.0f;
        settings.cabinetPresenceDb = 1.2f;
        settings.cabinetBodyDb = 0.5f;
        settings.secondStageDrive = 1.8f;
        settings.secondStageMode = SaturationMode::Asymmetric;
        settings.saturationMode = SaturationMode::Asymmetric;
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
        settings.cabinetHighPassHz = 75.0f;
        settings.cabinetLowPassHz = 7200.0f;
        settings.cabinetPresenceDb = 0.5f;
        settings.cabinetBodyDb = 1.0f;
        settings.secondStageDrive = 1.25f;
        settings.secondStageMode = SaturationMode::Symmetric;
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
        settings.cabinetHighPassHz = 85.0f;
        settings.cabinetLowPassHz = 6000.0f;
        settings.cabinetPresenceDb = 1.0f;
        settings.cabinetBodyDb = -0.5f;
        settings.secondStageDrive = 2.0f;
        settings.secondStageMode = SaturationMode::Harder;
        settings.saturationMode = SaturationMode::Harder;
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
    case AmpVoicing::AmericanClean:
        settings.cabinetHighPassHz = 65.0f;
        settings.cabinetLowPassHz = 8000.0f;
        settings.cabinetPresenceDb = 0.8f;
        settings.cabinetBodyDb = 0.5f;
        settings.inputHighPassHz = 55.0f;
        settings.preampLowPassHz = 14500.0f;
        settings.drive = 1.0f;
        settings.bassDb = 0.5f;
        settings.midDb = 0.0f;
        settings.trebleDb = 1.0f;
        settings.outputLowPassHz = 15500.0f;
        settings.powerSagAmount = 0.05f;
        settings.powerSagAttackMs = 24.0f;
        settings.powerSagReleaseMs = 240.0f;
        break;
    case AmpVoicing::BlackfaceClean:
        settings.cabinetHighPassHz = 65.0f;
        settings.cabinetLowPassHz = 8200.0f;
        settings.cabinetPresenceDb = 1.5f;
        settings.cabinetBodyDb = 0.5f;
        settings.inputHighPassHz = 62.0f;
        settings.preampLowPassHz = 15500.0f;
        settings.drive = 1.0f;
        settings.bassDb = 1.0f;
        settings.midDb = -2.5f;
        settings.trebleDb = 2.5f;
        settings.outputLowPassHz = 16500.0f;
        settings.powerSagAmount = 0.08f;
        settings.powerSagAttackMs = 22.0f;
        settings.powerSagReleaseMs = 210.0f;
        break;
    case AmpVoicing::BritishChime:
        settings.cabinetHighPassHz = 75.0f;
        settings.cabinetLowPassHz = 7800.0f;
        settings.cabinetPresenceDb = 2.0f;
        settings.cabinetBodyDb = 0.0f;
        settings.inputHighPassHz = 72.0f;
        settings.preampLowPassHz = 15000.0f;
        settings.drive = 2.5f;
        settings.bassDb = -0.5f;
        settings.midDb = 1.5f;
        settings.trebleDb = 3.0f;
        settings.outputLowPassHz = 15800.0f;
        settings.powerSagAmount = 0.12f;
        settings.powerSagAttackMs = 16.0f;
        settings.powerSagReleaseMs = 150.0f;
        break;
    case AmpVoicing::BritishHotRoddedLead:
        settings.cabinetHighPassHz = 80.0f;
        settings.cabinetLowPassHz = 6500.0f;
        settings.cabinetPresenceDb = 1.0f;
        settings.cabinetBodyDb = -0.5f;
        settings.secondStageDrive = 2.2f;
        settings.secondStageMode = SaturationMode::Asymmetric;
        settings.saturationMode = SaturationMode::Asymmetric;
        settings.inputHighPassHz = 82.0f;
        settings.preampLowPassHz = 9200.0f;
        settings.drive = 22.0f;
        settings.bassDb = -0.5f;
        settings.midDb = 4.0f;
        settings.trebleDb = 1.5f;
        settings.outputLowPassHz = 10200.0f;
        settings.powerSagAmount = 0.28f;
        settings.powerSagAttackMs = 14.0f;
        settings.powerSagReleaseMs = 150.0f;
        break;
    case AmpVoicing::AmericanModernHighGain:
        settings.cabinetHighPassHz = 90.0f;
        settings.cabinetLowPassHz = 6200.0f;
        settings.cabinetPresenceDb = 0.5f;
        settings.cabinetBodyDb = -1.0f;
        settings.secondStageDrive = 3.0f;
        settings.secondStageMode = SaturationMode::Harder;
        settings.saturationMode = SaturationMode::Asymmetric;
        settings.inputHighPassHz = 105.0f;
        settings.preampLowPassHz = 8500.0f;
        settings.drive = 26.0f;
        settings.bassDb = -1.0f;
        settings.midDb = 1.5f;
        settings.trebleDb = 1.0f;
        settings.outputLowPassHz = 9800.0f;
        settings.powerSagAmount = 0.18f;
        settings.powerSagAttackMs = 9.0f;
        settings.powerSagReleaseMs = 105.0f;
        break;
    case AmpVoicing::Grunge:
        settings.cabinetHighPassHz = 75.0f;
        settings.cabinetLowPassHz = 6200.0f;
        settings.cabinetPresenceDb = 1.5f;
        settings.cabinetBodyDb = 0.5f;
        settings.secondStageDrive = 2.0f;
        settings.secondStageMode = SaturationMode::Asymmetric;
        settings.saturationMode = SaturationMode::Asymmetric;
        // Raw, mid-forward alternative/grunge voice: looser and rougher than
        // the tight metal channels, with enough low end for drop-D riffs.
        settings.inputHighPassHz = 78.0f;
        settings.preampLowPassHz = 7600.0f;
        settings.drive = 20.0f;
        settings.bassDb = 1.5f;
        settings.midDb = 3.8f;
        settings.trebleDb = 1.8f;
        settings.outputLowPassHz = 9000.0f;
        settings.powerSagAmount = 0.14f;
        settings.powerSagAttackMs = 8.0f;
        settings.powerSagReleaseMs = 95.0f;
        break;
    case AmpVoicing::BoutiqueSmoothOverdrive:
        settings.cabinetHighPassHz = 70.0f;
        settings.cabinetLowPassHz = 7300.0f;
        settings.cabinetPresenceDb = 0.7f;
        settings.cabinetBodyDb = 0.8f;
        settings.secondStageDrive = 1.3f;
        settings.secondStageMode = SaturationMode::Symmetric;
        settings.inputHighPassHz = 68.0f;
        settings.preampLowPassHz = 11200.0f;
        settings.drive = 6.5f;
        settings.bassDb = 0.5f;
        settings.midDb = 2.8f;
        settings.trebleDb = 0.5f;
        settings.outputLowPassHz = 12000.0f;
        settings.powerSagAmount = 0.24f;
        settings.powerSagAttackMs = 20.0f;
        settings.powerSagReleaseMs = 190.0f;
        break;
    }
    return settings;
}

} // namespace guitarsuite::dsp
