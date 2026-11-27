# Xoxicoa Prism v1.0: feature list

A Mac effect plugin (VST3 + AU) that pulls your sound apart in two ways: into **grains** (tiny pieces of
audio, sprayed into a cloud) and into its **spectrum** (all the harmonics, which it can shift, smear, thin out or
stretch). Put it on a melody, a lead, bells, keys or a vocal. Made for rage (150-170 BPM) and pluggnb (140-160 BPM).

## The screen (900 x 560, fits your 800 px screen)
- **Grain cloud (top left):** your audio scrolls in from the right (NOW). Every grain is a glowing dot at the spot
  it plays from. Higher dots are higher-pitched grains, bigger dots are louder grains, and a small tail marks a
  backwards grain. The amber READ line shows where the grains read from. The last second gets most of the width,
  so you can see the grains moving even when they sit close to NOW. When FREEZE is on, the waveform stops and
  says FROZEN.
- **Spectrum (top right):** the thin line is what goes in and the filled amber shape is what comes out. When
  Thin is up, a dashed THIN line shows the gate level.

## GRAIN ENGINE (live granular, all new)
The plugin keeps recording the last ~20 seconds of your audio and plays up to 48 grains from that recording.
| Knob | What it does |
|---|---|
| **Size** (10-600 ms) | Grain length. Short grains are buzzy and glitchy. Long grains are smooth, smeared copies of the melody. |
| **Density** (1-60 /s) | Grid Free: grains per second, from a light sprinkle to a thick cloud. Grid on: how many grains fire on each hit (1-8), from a single stutter to a chord stab. |
| **Position** (0-1 s) | How far back the grains read. 0 is right now, and turning it up plays echoes from earlier in the melody. |
| **Spray** (0-500 ms) | Random extra distance back for each grain, so the grains come from different moments of the melody. |
| **Pitch** (-24 to +24) | Pitch of every grain, locked to the Scale. Try +12 for sparkle or -12 for a dark double. |
| **Spread** (0-24 st) | Random pitch per grain, up or down, snapped to the Scale. This turns one note into a chord cloud. |
| **Scan** (-1 to 1x) | Speed the read point moves through each bar. 1 = live, 0.5 = **slowed half-speed melody with the pitch unchanged**, 0 = hold one spot, -1 = **melody backwards**. It re-syncs to FL's tempo on every bar. |
| **Reverse** (0-100 %) | Chance that a grain plays backwards. |
| **Shape** | The grain envelope. Left = plucky, clicky grains, middle = smooth, right = reversed-swell grains. |
| **Width** | Random left/right position for each grain. |
| **Feedback** | Feeds the cloud back into the recording. With Pitch +12 it climbs into shimmer ladders. |
| **Grid** | Free, or 1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32 locked to FL's tempo, for rhythmic stutters and triplet stabs. |
| **Scale** | Free (unsnapped / detuned), Chromatic, Octaves, Fifths, Minor Triad, Major Triad, Minor Pent, Minor. Pitch, Spread and Shift snap to these intervals. |
| **FREEZE** | Stops recording and loops the last bar. The grains keep playing that held moment, and Scan moves through it. |

## SPECTRAL (FFT tools, none of them are in your other plugins)
| Knob | What it does |
|---|---|
| **Blur** | Smears the spectrum over time (30 ms to 4 s) into a washed haze, like a reverb made from the notes themselves. |
| **Shift** (-12 to +12) | Pitch-shifts the harmonics, snapped to the Scale. It **keeps the original formants**, so it doesn't sound like a chipmunk. Tested: +7 on 440 Hz gives 659 Hz, and +12 gives 880 Hz. |
| **Harmony** | Balance of original and shifted: 0 = original only, 50 = **both together (a harmonizer, e.g. a 5th above)**, 100 = shifted only. |
| **Formant** (-12 to +12) | Moves the vowel and body of the sound without changing the notes. Down sounds huge and demonic, up sounds small and chipmunk-like. |
| **Stretch** | Pulls the harmonics apart (bell, metallic) or squeezes them together (hollow, tight). |
| **Thin** | Keeps only the strongest harmonics and drops the rest, for glassy, sparse, whistle-like tones. |
Shift, Formant and Stretch are level-matched, so turning them doesn't make the sound jump in volume.

## MIX
- **Route:** **Parallel** runs the grains and the spectral tools side by side on your sound. **Grain > Spec** runs the spectral tools on the grain cloud. **Spec > Grain** makes the grains play the spectral sound.
- **Morph:** wet sound from all grain (left) to all spectral (right).
- **Mix:** dry / wet. **Output:** -24 to +12 dB, with a soft safety ceiling at 0 dBFS.

## GENERATE
Pick a **Style** and hit **GENERATE** for a new musical setting. It works like the Synth's GENERATE.
- **Rage:** grid-locked 1/16 and triplet stutters, octave stabs, thinned partials.
- **Pluggnb:** soft clouds with octave or triad sparkle and light blur.
- **Shimmer:** rising octave ladders through feedback.
- **Glitch:** tiny sprayed grains on fast grids, scrambled pitches, gated spectrum.
- **Slow Pad:** slow-motion scan, long soft grains, heavy blur.
- **Reverse:** backwards swells and backwards scans.
- **Chaos:** anything goes, while staying level-safe.
- **Wild knob:** 0 stays close to the style. 100 strays far and can change the grid, scale and route.
- Results are named like "Gen: Rage 417" (no '#'). Tested: 350 rolls, all finite, no clipping, never silent.

## 19 presets
Init, Rage Stutter 1/16, Octave Grain Lead, Pluggnb Glitter Cloud, Shimmer Ladder, Slowed Half Speed,
Reverse Swell Cloud, Hold Pad, Spectral Choir 5th, Formant Demon, Chipmunk Keys, Glass Partials, Bell Stretch,
Blur Wash, Triplet Chord Stabs, Glitch Spray 1/32, Backwards Scan, Spec > Grain Harmony, Pluggnb Dream Bells.

## How it's different from what you already have
- **Cube's Grain Scatter face** is one simple grain spray: size, a fixed set of intervals, scatter and a ball to
  hang on a moment. Prism is a full granular engine. It adds Position, Spray, Density, grid-synced clusters,
  scale-selectable Spread, Reverse chance, grain Shape, Width, Feedback, a FREEZE loop, Scan (slow-motion and
  backwards melody) and a live grain-cloud display.
- **Cube's Spectral Freeze face** holds a spectrum and shifts it as a pad. Prism has **no freeze-pad**. Its
  spectral tools are new: Blur (continuous smear), a formant-preserving harmonizer (Shift + Harmony), a Formant
  shift, Stretch and Thin.
- It has no filter, drive, bitcrush, reverb, delay, chorus, gate, stutter slicer, de-harsh or tonal balance.
  Those already live in Shaper, FX and Glass.

## Specs
- **Latency 42.7 ms** (2048 samples at 48 kHz, 4096 at 96 kHz), **reported to FL**, so FL lines it up
  automatically. The dry signal is delayed by the same amount, so Mix stays phase-aligned. Tested: Mix 0 nulls perfectly.
- **CPU:** about 2 % of one core on Init and about 6 % in the worst case (48 grains plus every spectral tool), measured on
  the build box. On your 2015 i5, expect roughly 4-12 %. The screen redraws only its two displays, at 30 fps, without OpenGL.
- Mono or stereo, 44.1 to 96 kHz. All 24 sound controls (plus Style and Wild) are FL automation targets and save with the project.
- Mac universal build (Intel 10.15 Catalina and Apple Silicon), AU + VST3, same CI and auval check as your other plugins.

## Tests run on the build box
- Knob test: all 24 sound controls change the sound audibly at each of 3 points (report: knob_audit.txt).
- Every preset on 2 melodies at 44.1, 48 and 96 kHz: no clipping, no NaN, and level within -4 to +4 dB of the input.
- GENERATE: 350 rolls passed. Pitch accuracy of Shift and Formant passed. State save and restore passed.

## Honest limits
- The spectral side blurs very sharp attacks a little (normal for FFT effects). The grain side doesn't.
- Shift and Formant work best on melodic sounds. On noisy material they get phasey.
- Scan and Grid follow FL's tempo while playing. When FL is stopped, they keep time on their own clock at the last tempo.
- Not tried in FL Studio on your Mac yet. The CI build will check Catalina compatibility and run auval before release.
