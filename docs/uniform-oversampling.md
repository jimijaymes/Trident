# Uniform oversampling audition

The legacy target remains the default (0.1.14). The separate 0.1.15 targets
process the routed input with common interpolation, followed by each lane's
pedal, existing Light preamp and power solver at one rate, then identical
decimation ahead of each lane's native-rate IR and post-processing.
The console remains at host rate. No circuit values or gain compensation change.

Build separately, e.g.:
```
cmake -S . -B build-uniform2 -DTRIDENT_UNIFORM_FACTOR=2 -DTRIDENT_UNIFORM_FILTER=FIR
cmake --build build-uniform2 --config Release --target Trident_VST3
```
Factors 1, 2, 4, 8 and filter FIR (33 taps) or IIR (existing allpass)
have distinct VST3 identities. FIR converter delays are 0, 16, 24, 28 host
samples, respectively; IIR is approximately 0, 2, 3, 3 at low frequencies
and has frequency-dependent phase. These are not IR or host buffer delays.

Optional MULTICORE (off by default): two persistent workers and the callback
share three lane jobs. No extra audio block is buffered; the callback may
claim unclaimed work but must await already claimed jobs. Offline is serial.
Thread scheduling and callback deadline spikes remain a release blocker.
Do not assume reduced wall time means reduced total CPU.

Tests: direct C++ DSP test passed 24 factor/filter/rate combinations (44.1,
48, 96 kHz), including finite output, FIR impulse delay, and exact serial
versus worker output. Legacy DSP test passed. JUCE processor syntax checked;
no linked Windows VST3 or DAW timing validation yet. Full-load alias, response,
CPU and callback deadline comparison are still required before production.
