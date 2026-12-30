# Presets and User Experience

## Modes

### Quick
Fast selection of instrument, style, and sound family. Expose a compact set of useful macros. Example macro roles: Drive, Tone, Body/Depth, Attack, Presence, Modulation, Ambience, Output/Mix. Labels and mapping may adapt to the selected preset.

### Advanced
Expose amp, cabinet, dynamics, EQ, modulation, delay, reverb, and routing modules individually.

### Studio
Expose full signal graph, parallel paths, IR selection, detailed modulation/dynamics parameters, and advanced routing.

## Style coverage

Initial style families:
- Rock: clean, crunch, rhythm, lead.
- Pop: bright, warm, chorus, modern.
- Grunge: dirty, fuzzy, heavy, lo-fi.
- Singer-songwriter: natural, warm, intimate, ambient.
- Metal: tight, rhythm, heavy, lead.
- Funk: clean, muted, wah, filter.
- Blues: clean, edge, overdrive, lead.
- Ambient/experimental: space, texture, shimmer-like effects (subject to DSP design), shoegaze.
- Later expansion: indie, punk, hard rock, post-rock, jazz, soul, and other useful families.

Avoid artist/song/album imitation names. Use descriptive technical and musical names.

## Preset target

A first library target of approximately 80–120 presets is a product goal, not a release gate. Distinctness and quality take precedence. Build a smaller verified core first, then expand.

Each preset should:
- State intended instrument(s) and pickup/input assumptions.
- Have a clear style and tonal purpose.
- Be gain-staged and loudness-matched against related presets.
- Avoid excessive output level.
- Use only assets with clear redistribution rights.
- Remain editable in Advanced and Studio modes.

## Instrument-specific families

- Electric guitar: clean, edge-of-breakup, crunch, high gain, fuzz, modulation, ambient.
- Spanish/classical guitar: natural, fingerstyle, nylon pop, intimate, percussive, ambient, lo-fi, creative.
- Bass: clean, punch, warm, driven, parallel grit, synth-like/filter, ambient.
- Ukulele: natural, bright, warm strumming, fingerstyle, pop, chorus, lo-fi, ambient, creative/electric.
- Universal: flexible experimental chains without automatic corrective assumptions.

## Style Morph

Planned feature: transition between compatible presets or parameter scenes without clicks or abrupt level jumps. Investigate dual-chain crossfade versus parameter interpolation. Test CPU and memory on MPC Live II. If two full amp/convolution chains exceed budget, provide a lighter morph mode or restrict transitions to compatible modules.
