# TRIDENT 0.1.23 — Parallel amp mixer

The approved UHG 0.4.94 guarded simultaneous long-tailed-pair solver is now used by all three Light amp lanes. Matched tests show 14.50% median amp-lane processing saving and worst null -131.72 dB relative; 42 further live-control/overload cases had zero feedback-limit events and worst null -124.59 dB. No physical circuit, routing, iron or supply changes. See [PI validation](docs/pi-joint-0123/README.md).

The common current solver incorporates UHG 0.4.93's high-precision Koren lookup for Light. The 36-case matched lane test returned a 5.24% median DSP CPU saving and worst relative null of -148.48 dB. No circuit or routing changes. The pinned core also uses UHG 0.4.91 grid derivatives to seed the next transformer voltage on feedback replays. Multicore runs each audible amp, its cabinet and post-filter as one job in the current block, including offline rendering. Mixing and console processing stay on the host thread. A single audible lane runs directly. Multicore defaults off.

Blend three fixed UHG-derived amplifier lanes for hard rock and pop punk. This is a separate VST3, not a replacement for Ultimate High Gain.

- American Diamond Modern (early red), Velociraptor Modded 80s (switchable native Boost, default off), Emerald (Modern/Classic preamp and independent Tight/Loose damping switches).
- Each lane: gain, bass, mid, treble, master, presence (Emerald also has resonance), independent mono IR, HP/LP, polarity, alignment, pan, level, input mono/L/R, on/solo.
- Exactly three mono amp engines at maximum. Disabled and inaudible lanes skip rendering after a short fade; no duplicated stereo processing.
- Main build: Light, uniform 1x/2x/4x with selectable short FIR or HIIR-style allpass, default 2x FIR. Import your own IRs; no bundled IRs.
- Each amplifier uses the nonlinear output iron, winding copper loss, leakage and lumped parasitics from UHG's Power-edition modelling. The previous supply/bias model is retained intentionally for this first listening build; there is no newly enabled rectified supply/choke modelling.

## Circuit detail
Emerald uses the same corrected Trial 6 preamp and loaded master as UHG 0.4.85, linked to Diamond Modern 50W. The dedicated feedback network in 0.1.19 switches 80k (Tight, default) or 330k (Loose), fixed 330nF presence and 4.7nF resonance capacitors selected from the middle options of UHG's Modern cap switches. These are deliberate component choices, not a digital EQ. The Diamond Modern power profile uses the larger-core iron. Legacy supply policy remains as in TRIDENT 0.1.0. Modern is the default, Classic is selectable; both share one preamp and power engine. The other two lanes are unchanged.

## Building
Windows x64 VST3 artifacts are uploaded by the GitHub Actions build for Light 1x and 2x. To build locally:
```
cmake -S . -B /path/to/build
cmake --build /path/to/build --config Release --target Trident_VST3
```
For 2x add `-DTRIDENT_PREAMP_2X=ON`. For standalone DSP diagnostics use `-DTRIDENT_BUILD_PLUGIN=OFF`, build and run ctest. All tests and measurements are in [docs](docs/validation.md).

## Shared core
The vendored core includes the UHG 0.4.85 Boutique gain-wiper correction. The previous variable Boutique mid resistor remains in the vendored legacy EQ primitive for its existing diagnostics only. Emerald has its own passive TMB circuit and does not use this primitive. Transformer parameters remain partly estimated. Previous 0.1.0 and 0.1.1 plugin IDs remain distinct.

### 0.1.2 correction
Emerald Boutique gain wiper now has the 1.5nF ground capacitor and 470k grid stopper (Stray Cat October 2019 layout), with matching UHG solver-state correction. Emerald HG is unchanged; all three lane and both Emerald voice DSP tests passed locally at 48/96kHz and 1x/2x. Windows VST3 and listening remain unverified.

### 0.1.3 mode names
Modern (previously HG) and Classic (previously Boutique) are presented by a two-item selector. The original parameter ID and serialized 0/1 meaning are retained. No DSP changes; new VST3 identities preserve previous audition builds.

### 0.1.4 — Modern Ultra coupling
Shared UHG 0.4.87 Modern preamp uses 510pF and 3nF in the first and second coupling networks, realistic nominal equivalents to Diamond Ultra. Classic and all other circuitry unchanged. Full local DSP test passed. Matched sweep: 80Hz normalized to 1kHz increases 3.23dB at gain 3 clean, .96dB at gain 7 driven. Windows build/listening and CPU benchmarking pending.

### 0.1.5 — Wider Emerald TMB
Shared UHG 0.4.88 tone stack uses a 220pF treble cap and 50k linear mid pot in both modes; 68k slope and 22nF caps unchanged. At EQ 5 the 1kHz preamp fundamental rises 4.29dB. Local DSP tests passed; Windows/listening and CPU checks pending. Other lanes unchanged.


### 0.1.6 — Studio front ends and console bus
- Each lane has its own optional SD-1-inspired overdrive (ported from Guitar Overdrive), with original asymmetric silicon feedback clipping, Open mod (lower feedback corner and asymmetric two-silicon/LED clipping), Drive, Tone and independent post-pedal Level (-36 to +18 dB). The pedal runs before the preamp at the existing lane oversampling rate and is bypassed by default. No additional amp engines.
- After cabinet filtering, alignment, panning and summing, an independently bypassable stereo console EQ offers broad low shelf (60/110/220 Hz), mid bell (360/700/1.6k/3.2k/4.8k Hz), 12 kHz shelf, and HP (off/50/80/120 Hz). Bands are adjustable ±12 dB. This is a console-inspired response approximation, not a component-level tapped-inductor circuit.
- Separate output iron and drive (-12 to +24 dB) reuse the Saturator LO1166 stage at fixed character and healthy supply, with independent stereo state. Both bus sections default to off; the master output trim remains last. Amplifier circuits and cab mix controls are unchanged.
- Local tests cover exact bypass, output level, measured distortion, stereo isolation, finite output, 48/96 kHz and both amp processing factors. Actual DAW CPU, listening, and Windows artifact validation remain pending.


### 0.1.7 — 16 V Open overdrive
Stock remains at 9 V (positive/negative swing +4.1/-3.9 V). Open uses a 16 V supply (+7.6/-7.4 V), following the existing Guitar Overdrive supply scaling. The 480 Hz feedback corner and two-silicon/LED asymmetry are untouched. Higher rail headroom does not change diode thresholds or low-level gain. Independent post-pedal Level is unchanged. In a 48 kHz 1 kHz sine test (Drive .15, peak input .8 FS), the Open 9/12/16 V variants spent 64.6/41.7/0% of steady-state samples above the rail knee; THD was 12.66/6.51/5.91%. At lower levels there is no change when the rails are not approached, and at high Drive diode and op-amp distortion interact (THD is not uniformly lower). These are isolated DSP measurements, not DAW or hardware measurements.


### 0.1.8 — Circuit-derived pedal level
Supersedes the unrestricted digital pedal-level gain and 1.25 makeup. Both modes use the actual post-tone passive output level network (R10 series resistor and 10k linear Level pot into a high-impedance unity buffer approximation). R10 changes from 4.7k to 470 ohms, C7 from 1uF to 2.2uF, reducing insertion loss by approximately 2.95dB in the passband and retaining bass. The unchanged drive/clip and approximate tone stages determine available voltage; there is no extra op-amp or digital boost. Level is now a 0–1 pot (default .75). Stock retains 9V silicon clipping, Open retains 16V two-silicon/LED clipping and 480Hz feedback corner. The circuit-inspired tone approximation is not a full SD-1 schematic solution. Earlier audition versions retain separate plugin identities.


### 0.1.9 — SD-1 feedback resistance
Both pedal modes now model the 33k fixed feedback resistor plus 1M Drive pot over 4.7k (minimum high-frequency small-signal gain 8.02, maximum 220.79). Existing quadratic effective knob taper retained. Diode feedback I/V strength scales with resistance, preserving the previous calibration at 470k; existing solver/rail/filter topology unchanged. Stock and Open retain their respective 9V/16V rails, diode choices and feedback HP corners. Passive output modification stays unchanged. This is a reduced-order model; the active tone stage and individual diode parameters are not measured circuit equivalents.

At 48 kHz, full Level, zero Drive, Tone .5, 1 kHz sine at .03 FS peak: Stock +13.94 dB insertion gain / 9.26% THD; Open +15.93 dB / 1.80% THD. At .01 FS peak both modes are effectively linear in the model. These are isolated DSP results, not measured hardware. The previous 0.1.8 output resistor/coupling cap modification remains in both modes.

## 0.1.10 listening build
Each lane selects Yellow Drive (default, SD-1 inspired, optional Open 16V) or Black Drive (9V RAT inspired, clockwise darkening Filter). OD bypass remains independent. Level, Drive and Tone/Filter positions are shared across the two choices within each lane. Open is retained but ignored on Black Drive. Switching uses a 5 ms crossfade within the existing 1x/2x path. New plugin IDs preserve 0.1.9 as a separate audition build.

Yellow Drive uses the revised active tone network and existing passive Level mod. Black Drive reuses the Ultimate Distortion Collection 0.2.2 RAT feedback circuit and diode response with the same fixed 0.60 output calibration. No automatic normalization. Black Drive is the stock RAT voicing only. The three amps, console and IR routing are unchanged.

At 48k, 1kHz, .03 FS peak, Tone .5, Drive 0 and full Level, Yellow measured +11.14dB (Open +13.15dB). At 4kHz the Black filter sweep reduced output by 18.97dB. A two-tone comparison against the collection RAT at 48/96k, four Drive positions and three Filter positions showed <0.00062% relative RMS error at full Level. These are isolated DSP results. Windows hosts and listening remain unverified.


## 0.1.11 — Black Drive modes
Each lane stores its own Black Drive mode. Yellow Drive retains its Open setting independently. Switching modes fades between the two circuit outputs over 5 ms. Outside transitions only the selected Black circuit runs.
- Stock 9V uses a silicon pair and the original 100k Drive pot.
- 2Si/LED 16V uses two series silicon junctions on the positive side, one red LED on the negative side, and +7.5/-7.2 V modelled swing.
- Fat LED 12V uses a red LED pair, +5.5/-5.2 V swing, and the full collection Fat setting (14.1uF instead of 4.7uF on the 560 ohm leg).

Both boost modes use a 10k equivalent Drive pot to spread low-gain settings over more knob travel. Filter, Level and fixed output calibration are unchanged. There is no automatic level compensation. Zero Drive still has insertion loss. At 48 kHz, 1 kHz sine, .05 FS peak, .13 Drive, .5 Filter and full Level, the three modes measured +2.90, +3.41 and +3.39 dB respectively. At .30 Drive the gains were +3.01, +8.41 and +9.03 dB. These are isolated DSP measurements. The boost depends on input level and frequency.

## 0.1.12 — Black Drive output

Removed the inherited 0.60 output multiplier from all Black modes (+4.44 dB at nonzero output). Filter loading and the Level pot remain. With Filter open, Drive zero and Level full, a 1 kHz sine at 0.05 FS peak measures +0.03 dB in each mode at 48 kHz. The supply changes the op-amp swing limits. Downstream diodes can still clip before those limits are reached.

## 0.1.13 — Black Drive

- Stock 9V retains the 100k pot and opposed silicon diodes.
- Open 12V uses two series silicon junctions on the positive side and one red LED on the negative side.
- Fat Blue 12V uses opposed blue LEDs and the 14.1 uF feedback leg.
- Both mods retain the 10k effective Drive pot. The Black mode indices are unchanged. Yellow Open stays at 16V.

The 1k current limiter, 4.7 uF coupling capacitor and 1M load feed a forward diode equation with series resistance. Representative room-temperature curves approximate the Vishay 1N4148, Kingbright WP7113ID and KPT-1608VBC-D datasheets. These are estimates without reverse breakdown, thermal drift or junction capacitance. A representative 1 uF output coupling capacitor into 100k blocks DC from asymmetric clipping. Level remains passive with no makeup gain.

At 48 kHz, 1 kHz sine, 0.05 FS peak, open Filter and full Level, Open at Drive 0.30 delivered +16.38 dB at both 12 and 16 V. At maximum Drive the 16 V trial delivered about 0.26 dB more. Op-amp clipping and harmonics can still differ. With Filter halfway at Drive 0.13 the 100k Stock circuit is slightly louder and more distorted than the mods. Both mods exceed its output at 0.20.

## 0.1.14 — Hardware editor

The three lanes keep the same signal path and parameter IDs as 0.1.13. Each lane starts with routing, On and Solo. The pedal panel contains the drive selector, OD enable and a separate row of pedal mods. Switching between Yellow and Black recalls each pedal's own mode. The amp's switches are below its six main controls. Velociraptor has Boost Off/On, Emerald has Resonance and Modern/Classic, and American Diamond has a fixed Modern voice.

Each cabinet panel holds the IR file, bypass, polarity, filters, alignment, pan and level fader. The blue console strip controls the shared EQ, high-pass and output iron. Hover or drag a rotary control to see its value. The mixer readouts remain editable.

The editor opens at a size based on the display and resizes proportionally from 888 × 672 to 2220 × 1680. Both Light builds have separate release IDs so earlier audition versions can stay installed. A host may list 0.1.14 separately from earlier releases.
