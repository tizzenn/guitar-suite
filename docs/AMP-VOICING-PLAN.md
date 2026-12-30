# Electric Amp & Distortion Voicing Plan

Status: fourteen selectable parameter-set prototypes now exist in `AmpVoicing.hpp` and the MPC UI; they are not finished separate amp models and have not been hardware-validated.

## Product goal

Guitar Suite should provide a small set of genuinely distinct, high-quality amplifier voices rather than a large list of near-duplicates. Four dedicated high-gain voices are a core requirement. They must remain articulate under fast palm-muted riffs, low tunings and dense chords, while also offering convincing sustain for leads.

The target is the MPC Live II as a standalone instrument. DSP cost, memory, latency and thermal/CPU headroom are design constraints. The Yamaha AG03 MK2 is the clean input reference; disable its amp simulation, compressor/EQ and reverb when evaluating Guitar Suite.

## Four dedicated metal voices

These are original voicing targets, not copies or claims of affiliation with commercial amplifiers.

| ID | Working name | Character and intended use |
|---|---|---|
| METAL-1 | Modern Tight | Very tight low end, fast transient, controlled saturation, clear pick attack and separated low-string notes. Modern rhythm, drop tunings and precise palm mutes. |
| METAL-2 | Modern Lead | More sustain and harmonic density, singing upper mids, smooth but present top end. Lead lines, legato and modern heavy rhythm with more saturation. |
| METAL-3 | Thrash Edge | Aggressive upper mids, dry punch, quick gate response and less low-end bloom. Classic thrash, speed metal, crossover and punk-metal. |
| METAL-4 | Doom / Sludge | Thick low mids, slower-feeling compression, dense harmonics and optional fuzzy edge. Doom, sludge, stoner and massive single-note riffs; must not become an indistinct low-frequency wash. |

Initial DSP parameter sets now exist for all four metal archetypes and the MPC exposes those four alongside ten additional classic/modern voices. Regression tests compare the response of all fourteen configurations through the filtered-preamp prototype. They now select among three generic nonlinear curves (symmetric, asymmetric and firmer rational clipping), and selected voices enable a second cascaded waveshaping stage inside the same 2x oversampled block. Curve changes and second-stage activation are ramped over 15 ms. They also specify distinct cabinet-tone starting points (speaker-band high/low cuts with body and presence shaping), followed by the lightweight envelope-based supply-sag stage. These are meaningful DSP differentiators, but remain generic waveshapers and parameter sets rather than physical amp circuits; there are no independent phase-inverter, output-transformer or speaker-load models. They must not be presented as four completed amp models. Each finished voice must ultimately have its own validated gain structure, frequency shaping, dynamic response and power-stage behaviour.

### Metal controls

- Gain: useful range without a narrow unusable maximum; preserve pick dynamics at moderate settings.
- Tight: controls preamp low-frequency damping / low-end restraint, not just a static bass cut.
- Bite: upper-mid attack and pick definition.
- Depth: power-stage low-frequency weight, kept under control.
- Presence: high-frequency power-stage feedback character.
- Gate: optional, with adjustable threshold/release and no hard chopping of sustained notes.
- Output: loudness compensation so A/B comparisons are level-matched.

The first Gate control is now implemented as a 0–100% hysteretic input gate before the preamp, with a smoothed attenuation floor. Factory programs use conservative starting amounts on selected high-gain voices. It still needs adjustment with real guitar pickup levels and the AG03 MK2 input chain; it must not cut sustained notes or soft picking.

Default voicings should already sound finished; controls refine them rather than rescue a poor base tone.

## Other essential electric-guitar families

Provide these as distinct amp voices or carefully differentiated variants:

1. American clean: wide, clear headroom; glassy attack; articulate chords and pedals.
2. Blackface-style clean: sparkling top, scooped/controlled mids, firm low end; country, funk, pop and clean ambient.
3. British chime: bright upper mids, harmonic shimmer and edge-of-breakup response; indie, pop and jangly rhythm.
4. British classic crunch: elastic mids, responsive breakup and strong chord identity; classic rock and hard rock.
5. British hot-rodded lead: thicker sustain and focused mids; hard rock and melodic leads.
6. American modern high gain: firm low end, smooth saturation and a broad but controlled response for contemporary rock/metal outside the four signature metal voices.
7. Vintage combo / tweed-like breakup: softer compression, woody mids and touch-sensitive grit; blues, roots and garage.
8. Boutique smooth overdrive: rounded clipping, vocal mids and responsive cleanup; blues, fusion and expressive lead.
9. Gritty solid-state / punk voice: direct, abrasive and fast; punk and crossover.\n10. Grunge: raw, mid-forward distortion with a looser low end and rough upper-mid texture; alternative rock, drop-D riffs and dense open chords. It should stay distinct from the tighter modern metal voices and from the sharper, faster punk voice.

The current 14 selectable voices cover the main requested families; American clean, Blackface clean, British chime, British hot-rodded lead, American modern high gain and boutique smooth overdrive have been added to the first seven. These remain parameter-set voicings using a shared engine with selectable nonlinear curves and optional cascaded gain, not finished separate amp models. These names describe tonal families, not exact emulations of named products. Avoid trademarked model names and avoid implying endorsement.

## Gain and drive strategy

The four metal voices are amplifier channels, not four arbitrary distortion pedals. The signal path should support optional preamp pedals/boost before the amp, amp preamp distortion, power-stage dynamics and cabinet/IR coloration as separate concepts. The current sag block is only a first dynamics approximation; it is not power-stage saturation.

- A clean boost / tight overdrive can reduce bass before the amp and push the front end.
- Distortion character must be shaped by nonlinear stages and their filtering/dynamics, not by EQ alone.
- Use oversampling/anti-alias filtering around nonlinear stages. Evaluate 2x and 4x on the actual MPC ARM target before selecting the production setting.
- Keep dry/wet or parallel paths latency-aligned; measure and evaluate filter-induced phase response separately.
- Dedicated cabinet-tone filters are now in the chain, but cabinet and microphone IR selection is still essential to a finished high-gain sound; the current short FIR has no bundled factory IR and raw preamp output is not an acceptable final metal tone.
- Add a noise gate only as a musical, controllable utility; do not hide hiss or instability with an aggressive default gate.

## Cabinet and speaker direction

Build a compact, curated IR library with level-matched options:
- tight modern 4x12 character for METAL-1;
- broader/smoother 4x12 character for METAL-2;
- aggressive mid-forward 4x12 character for METAL-3;
- larger low-mid / vintage-style 4x12 character for METAL-4;
- open-back 1x12 and 2x12 clean/combo options;
- British 2x12 and 4x12 options for chime/crunch;
- speaker/mic/position variations only where they are audibly meaningful.

Use properly licensed IRs or create original captures. No unlicensed commercial captures. Provide a sensible default cab per amp voice.

## Preset families

Metal:
- Tight Modern Rhythm
- Tight Drop-Tuned
- Modern Lead Sustain
- Modern Heavy
- Thrash Rhythm
- Thrash Lead
- Doom Wall
- Sludge Fuzz

Classic/everyday:
- Sparkling Clean
- Warm Clean
- Edge of Breakup
- British Chime
- Classic Crunch
- Hard Rock Rhythm
- Blues Drive
- Boutique Lead
- Grunge Raw
- Punk Attack
- Funk Clean
- Indie Jangle
- Ambient Swell

Presets are starting points and remain fully editable. The initial preset count should be useful, not padded; quality and distinctiveness take priority over a target count.

## Validation gates

No voice is considered finished until it passes:
1. Level-matched A/B tests against the other Guitar Suite voices.
2. DI reamping with single notes, open chords, dense chords, palm mutes, pick dynamics and sustained notes.
3. Low-tuning tests for intermodulation and low-end blur.
4. Spectral/alias measurements at representative gain levels.
5. CPU, memory and latency measurements on the MPC Live II target, not only a desktop runner.
6. Listening tests at matched loudness through headphones and monitors.

Do not claim parity with commercial modelers or boutique hardware until independently tested on real hardware. First build one excellent voice end-to-end (preamp + power stage + cab), then derive and validate the four distinct metal archetypes and the classic families.
