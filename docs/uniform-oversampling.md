# Uniform oversampling audition

TRIDENT 0.1.16 Uniform (VST3 code Tus1) is the default plugin target on this
experimental branch: one shared input interpolation bank, each pedal,
existing Light preamp and power solver at the selected rate, and identical
decimation ahead of each lane's independent native-rate IR and post-processing.
Console remains at host rate. No circuit changes or gain compensation.

Build:
```
cmake -S . -B build-uniform
cmake --build build-uniform --config Release --target Trident_VST3
```

The header controls select 1x, 2x, 3x, 4x and Short FIR/HIIR. Default 2x FIR.
HIIR is a binary halfband allpass and cannot implement 3x. 3x uses a 61-tap
Kaiser-windowed thirdband FIR (beta 6.5, unit gain with phase sums 1/3);
the filter selector is disabled at 1x and 3x, preserving the preference
when returning to 2x/4x. FIR converter delays: 0, 16, 20, 24 host samples.
HIIR: 0, about 2, 20 (FIR), about 3 host samples. IIR delay varies by frequency.
Latency is updated when the active bank changes; host PDC behavior must be
verified in Cubase. The six banks are preprepared; only the selected one is
processed. A 64-sample output transition mitigates clicks. Inactive circuit
states are retained, so use between takes, not as an automatable live effect.
The 0.1.14 legacy ID remains available with TRIDENT_SELECTABLE_OS=OFF.
The fixed 0.1.15 audition targets remain available with
TRIDENT_UNIFORM_FACTOR=1/2/4/8 and TRIDENT_UNIFORM_FILTER=FIR/IIR.

Optional MULTICORE (off by default): two persistent workers and the callback
share three lane jobs. No additional audio block buffered. Deadline spikes
remain a release blocker; offline renders serially.

Validation: direct DSP checks passed 30 factor/filter/rate configurations
(including 8x fixed trials), at 44.1/48/96 kHz, integer FIR impulse delays,
finite outputs, exact serial/parallel output parity. Bank selection and
switching smoke test, JUCE processor syntax checked. Windows VST3 link and
DAW PDC/deadline, audio switching, full response and alias tests remain pending.
