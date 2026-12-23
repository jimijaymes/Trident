# TRIDENT 0.1.0 — first standalone listening prototype

Blend three fixed UHG-derived amplifier lanes for hard rock and pop punk. This is a separate VST3, not a replacement for Ultimate High Gain.

- American Diamond Modern (early red), Velociraptor Modded 80s (switchable native Boost, default off), Boutique High Gain.
- Each lane: gain, bass, mid, treble, master, presence (Boutique uses native Cut), independent mono IR, HP/LP, polarity, alignment, pan, level, input mono/L/R, on/solo.
- Exactly three mono amp engines at maximum. Disabled and inaudible lanes skip rendering after a short fade; no duplicated stereo processing.
- Main build: Light, 1x preamp / 1x power. Independent 2x preamp comparison build, around 64 samples FIR latency, distinct plugin ID. Use 48 kHz and 1x for first listening, particularly with all three lanes. Import your own IRs; no bundled IRs.
- Each amplifier uses the nonlinear output iron, winding copper loss, leakage and lumped parasitics from UHG's Power-edition modelling. The previous supply/bias model is retained intentionally for this first listening build; there is no newly enabled rectified supply/choke modelling.

## Circuit detail
Boutique High Gain originally had passive bass/treble plus a fixed 10k mid resistor; the old TRIDENT mid knob was a mix EQ after the IR. The same native AC50EQ mode-5 stack now varies that mid resistance from a 100-ohm floor to 20k (linear rheostat, exact 10k at noon). No digital mid boost, no independent compensating gain; the existing master and loading remain. Cut uses the existing 4.7nF cross-PI plate network and 1M control, minimum cut at zero. The other two amp controls remain native.

## Building
Windows x64 VST3 artifacts are uploaded by the GitHub Actions build for Light 1x and 2x. To build locally:
```
cmake -S . -B /path/to/build
cmake --build /path/to/build --config Release --target Trident_VST3
```
For 2x add `-DTRIDENT_PREAMP_2X=ON`. For standalone DSP diagnostics use `-DTRIDENT_BUILD_PLUGIN=OFF`, build and run ctest. All tests and measurements are in [docs](docs/validation.md).

## Shared core
Vendored UHG v0.4.83 core from revision 841828329462f415884686c997fc2765b0c536cb. Only core/Preamp.h is modified for TRIDENT's variable mid resistor and its cached MNA key. Other DSP changes are in TridentDSP.h and TridentPlugin.cpp. No UHG repository changes are made. Transformer parameters are partly estimated, not measured complete transformer characteristics.
