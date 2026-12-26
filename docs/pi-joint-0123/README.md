# TRIDENT 0.1.23 — phase inverter optimisation

User approved on 2026-12-26. Baseline TRIDENT 0.1.22,
a42a348797cf2cc83556c3eefc54553b6da1662d. Selective port from approved
UHG 0.4.94 (196f847f4599edc4de51a2f515edc653290f3d1d).
The shared guarded simultaneous LTP solve uses both plate-current equations
and the common cathode-tail equation; plate residual target 1e-13 A, tail
target 1e-8 V, original nested fallback and guarded refinement. No R/C
values, grid conduction laws, bias, power/iron/supply profiles, lane
routing, coupling, oversampling, pedals, console or mix changes. No
other newer UHG topology is copied into TRIDENT. The main plugin is
Light; both selectable uniform and legacy handoff code reuse the solver.
Paraphase, cathodyne, Economy and Max code paths are unchanged.

## Validation
- 36 matched UniformAmp lane cases, 48 kHz, 2/4/8x FIR (8x diagnostic
  only), three stimuli, all three lanes, Emerald Classic/Loose and
  Modern/Tight. GCC C++17 -O3 -DNDEBUG -DUHG_ISOLATION -pthread. Median
  CPU reduction 14.50%, measured as thread CPU time per host sample,
  median 128-sample block, including pedal/amp/resampling but not cab IR,
  console, GUI, host or worker dispatch. Worst relative float output null
  -131.72 dB. Zero outer feedback limit events on both paths. Timings
  are indicative and host-specific, not Cubase CPU measurements.
- 42 longish matched live-change cases: 44.1 kHz 1x, 48 kHz 4x FIR and
  96 kHz 4x IIR, sine mixture or filtered noise, 4096 host samples
  including gain/master/presence/resonance, boost and all Emerald voice
  and damping combinations, overload, mute and recovery. No nonfinite
  or out-of-bound signal events. Worst relative double output null
  -124.59 dB. Zero feedback-limit events in either version; 1,010,354
  -> 1,010,206 replay calls. Maximum feedback, primary and screen
  residuals remain within the existing acceptance tolerances. No physical
  modelling changes or claims of measured hardware fidelity.
- Existing dsp_test, studio and uniform_test compiled and passed.
  Includes exact legacy/split and serial/parallel parity, 30 rate/filter
  combinations, all active lane masks, selectable bank switches, and
  30 Emerald damping configurations. Windows VST3 and listening pending.

To reproduce, compile the two benchmark sources against each source
checkout with -I <checkout> and the flags above, output binaries into a
mktemp directory. Each accepts a raw output path (float32 for
precision_bench.cpp, double for pi_control_bench.cpp), and writes CSV to
stdout. The latter's config=0/1/2 corresponds to 44.1k1x/48k4xFIR/96k4xIIR;
setting for Emerald stores Classic (bit 0) and Loose (bit 1); Velociraptor
setting=Boost. Match output rows and compare RMS error relative to the
baseline. CPU comparison includes medians for each 128-sample block.

Release uses a new selectable uniform identity Tup7 to leave 0.1.22
available for A/B. Earlier non-production experimental build switches
and identities are preserved; no new builds are produced under them.
