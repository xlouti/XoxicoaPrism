# Xoxicoa Prism

Granular + spectral effect: live granular engine (capture buffer, freeze, scan, grid clusters, scale-locked pitch
spread, reverse, shape, width, feedback) and STFT spectral tools (blur, formant-preserving harmonizer, formant
shift, partial stretch, thin), three routings and a Morph knob, GENERATE (7 styles + Wild), 19 presets.
VST3 / AU / Standalone. JUCE 8.0.4, CMake. See FEATURE_LIST.md.

## Build (macOS, same as the other Xoxicoa plugins)
```
cmake -S . -B build -G Xcode -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" -DXP_JUCE_DIR=/path/to/JUCE
cmake --build build --config Release
```
CI: .github/workflows/build-mac.yml builds a universal binary on macos-15-intel (10.15 deployment target, weak
os_workgroup imports for Catalina), runs `auval -v aufx XxPr Xoxi`, and on a pushed `v*` tag publishes
XoxicoaPrism_mac_vst3_au.zip and XoxicoaPrism_mac_universal.zip.

## Tests (Linux or macOS)
Configure with `-DXP_BUILD_TESTS=ON`, build `XoxicoaPrismAudit` and `XoxicoaPrismUISnapshot`, then `tests/run_all.sh <buildDir>`.
- `XoxicoaPrismAudit knobs|safety|generate|stftdbg|demos <out>`
- `XoxicoaPrismUISnapshot out.png [scale] [preset] [rage|pluggnb] [freeze]`

## Engine
- Grains: stereo capture ring (>= 14 s), 48 voices, cubic interpolation, table envelope (Shape), read-head guard so
  pitched-up / reversed grains never read past the write head, bar-synced Scan, host-ppq Grid, tanh + 70 Hz HP feedback.
- Spectral: Hann/Hann STFT, 75 % overlap, FFT 2048 (<= 50 kHz) / 4096 (<= 100 kHz) / 8192, latency = FFT size.
  Phase-vocoder bin remap (Shift / Stretch) with envelope re-applied at the destination (max-filter + average envelope),
  energy-matched; Thin = relative spectral gate; Blur = magnitude smear + drifting phase.
- Routing with latency compensation on the dry path and the grain path, 12 ms fade on route changes.
