# Initial validation — TRIDENT 0.1.0

Local GCC -O3, C++17 tests. No DAW/Windows runtime validation or subjective listening yet.

## DSP
- 24 paired cases: all three amps x 48/96 kHz x 1x/2x preamp x legacy/nonlinear iron. New streamlined handoff exact sample equality to generic UHG Split in every case; outputs finite and not silent. IR, GUI and host overhead are excluded.
- Cached Boutique passive stack equal to uncached nodal solve during resistor changes; original fixed 10k exactly preserved at noon.
- Routing, pan, mute ramp, delay arrival, boost mapping and native power model checks passed.
- Low-rate build keeps the native circuit AA and Light tube solvers. 2x independent build adds oversampling at extra CPU cost. No standalone oversampling alias sweep yet.
- Native mid resistance sweep with bass and treble .5, master .35: relative to noon at 48 kHz, 660 Hz -7.85/+3.47 dB, 1k -5.05/+2.90 dB, 82 Hz -1.00/+0.81 dB (minimum/maximum). Tone stack response only; clipping compresses differences in the complete amplifier.
- Full amp 330 Hz input, especially at lower input, native Velociraptor boost increases distortion. Fixed controls gain .65, master .35, input .025: fundamental -16.84 -> -11.17 dBFS, H2-H9 THD 3.08 -> 42.35%. At .15 input, preamp/amp already clips; boost mainly changes harmonics. These sine tests do not predict subjective guitar tone.
- Boutique power Cut defaults fully open (minimum cut); not a feedback presence knob. Native mid knob tonal differences at high gain are not equivalent to the prior mix-mid EQ.

## CPU
CSV variants: 0 = generic UHG Split, current shared core, legacy iron; 1 = streamlined TRIDENT lane, same core/legacy iron; 2 = streamlined TRIDENT lane, nonlinear iron. Matched settings, multitone at .025 or .15 normalized peak factor, 3 alternating run medians. All are amp-only wall-clock timings; sum per-lane realtime percentages approximates serial throughput but does not include IR, mixer, DAW, buffer spikes. Not system-wide CPU. Modest differences can be timing noise. New iron is not a reliably measurable additional cost in these tests. 96 kHz and 2x leave much less headroom.

Raw reproducible test programs in tests/. CPU data in cpu-*.csv; detailed response and harmonics in voicing.csv. Do not infer circuit accuracy from speed or claim the estimated iron parameters are measured B-H curves. 1x recommended for 3 active lanes until tested in a real host.
