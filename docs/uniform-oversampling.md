# TRIDENT production 0.1.17

One new distinct VST3 (Tup1) with selectable 1x, 2x (default), 4x, short
linear-phase FIR or existing HIIR-style polyphase allpass. The filter control
is bypassed at 1x. One shared input interpolation bank, each pedal, existing
Light preamp and power solver at the selected full rate, and identical
decimation for each lane before its native-rate IR and post-processing.
Console stays host rate. FIR converter delays 0/16/24 host samples; HIIR
approximate 0/2/3 (frequency-dependent delay). No circuit changes.

Five preprepared banks, only selected bank runs DSP. 64-sample transition;
inactive states are retained, so switch between takes rather than automate.
Host PDC, switching and deadline behaviour require Windows/Cubase verification.
Optional multicore off by default, no extra buffering, offline serial.
Legacy fixed builds and earlier numbered VST3 identities are retained;
3x and 8x are not production selector options.

Build:
```
cmake -S . -B build
cmake --build build --config Release --target Trident_VST3
```

Direct C++ tests: 30 factor/filter/sample-rate configurations including
historical 3x and 8x with exact serial/parallel outputs; production five-bank
switching smoke test passed at 48 kHz. JUCE source syntax passed.
