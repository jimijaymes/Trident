# TRIDENT 0.1.1 — Emerald listening prototype

Blend three fixed UHG-derived amplifier lanes for hard rock and pop punk. This is a separate VST3, not a replacement for Ultimate High Gain.

- American Diamond Modern (early red), Velociraptor Modded 80s (switchable native Boost, default off), Emerald (HG/Boutique voicing switch).
- Each lane: gain, bass, mid, treble, master, presence (Emerald also has resonance), independent mono IR, HP/LP, polarity, alignment, pan, level, input mono/L/R, on/solo.
- Exactly three mono amp engines at maximum. Disabled and inaudible lanes skip rendering after a short fade; no duplicated stereo processing.
- Main build: Light, 1x preamp / 1x power. Independent 2x preamp comparison build, around 64 samples FIR latency, distinct plugin ID. Use 48 kHz and 1x for first listening, particularly with all three lanes. Import your own IRs; no bundled IRs.
- Each amplifier uses the nonlinear output iron, winding copper loss, leakage and lumped parasitics from UHG's Power-edition modelling. The previous supply/bias model is retained intentionally for this first listening build; there is no newly enabled rectified supply/choke modelling.

## Circuit detail
Emerald uses the same Trial 6 preamp and loaded master as UHG 0.4.84, linked to Diamond Modern 50W. The dedicated feedback network uses a fixed 115k resistor (approximately midpoint of UHG's damping control), fixed 330nF presence and 4.7nF resonance capacitors selected from the middle options of UHG's Modern cap switches. These are deliberate component choices, not a digital EQ. The Diamond Modern power profile uses the larger-core iron. Legacy supply policy remains as in TRIDENT 0.1.0. HG is the default, Boutique is selectable; both share one preamp and power engine. The other two lanes are unchanged.

## Building
Windows x64 VST3 artifacts are uploaded by the GitHub Actions build for Light 1x and 2x. To build locally:
```
cmake -S . -B /path/to/build
cmake --build /path/to/build --config Release --target Trident_VST3
```
For 2x add `-DTRIDENT_PREAMP_2X=ON`. For standalone DSP diagnostics use `-DTRIDENT_BUILD_PLUGIN=OFF`, build and run ctest. All tests and measurements are in [docs](docs/validation.md).

## Shared core
The UHG 0.4.83 vendored core has the same Emerald integration changes as UHG 0.4.84. The previous variable Boutique mid resistor remains in the vendored legacy EQ primitive for its existing diagnostics only. Emerald has its own passive TMB circuit and does not use this primitive. Transformer parameters remain partly estimated. Previous 0.1.0 plugin IDs remain distinct.
