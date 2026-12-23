# GreasyCratez Brazz 0.1.0

![Brazz](docs/screenshots/brazz.png)

Standalone instrument • own 3D hardware skin • MPE ready

A hybrid experimental brass synthesizer for Akai MPC standalones that fuses classic detuned analog poly-brass with
physical lip-reed waveguide overblowing, resonant phase distortion, self-FM cyber-brass, Chebyshev / West-Coast
wavefolding, Burgers acoustic shockwave steepening, morphable mutant bores, a 3-input diode filter,
Vox-Brass talking formants, a metallic gong diffuser, one-tap **FORGE** patch invention, full **MPE** with
selectable Press/Slide destinations, and an exposed circuit-bent **BENT** board (`REV GC-101`).

## What makes Brazz playable

- **Five Brass Exciter Engines (`HORN` → `DRIVER`)**:
  - **Analog**: dual detuned PolyBLEP brass sawtooths + pulse bite for warm 80s poly-brass stabs and lush swells.
  - **Lip-Reed**: 2nd-order mass-spring-damper lip valve coupled nonlinearly to the returning bore waveguide pressure,
    with lip-buzz harmonics, note-on air spit, and playable embouchure tension.
  - **Hybrid (default)**: blends the fat poly-saw foundation with the living physical lip-reed valve.
  - **Phase-D**: pinched-cosine resonant phase distortion for rubbery, glossy retro-sci-fi horns.
  - **Cyber-FM**: self-feedback FM operator pair that moves from punchy metallic brass to spitting edge-of-chaos horns.
- **Dynamic Harmonic Bloom (`HORN` → `BLOOM`)**:
  - **Chebyshev / West-Coast Wavefolder (`Fold`, `Symmetry`)**: smooth amplitude-driven Chebyshev harmonic bloom at low
    settings morphing into a multi-stage liquid-chrome wavefolder at high settings.
  - **Burgers Acoustic Shockwave Steepener (`Shockwave`)**: period-scaled amplitude-modulated propagation delay that
    physically tilts peaks earlier and troughs later into screaming N-wave brass blasts (*cuivré* blat to colossal
    foghorns).
- **Mutant Bore, Bell, Split-Tones & Mutes (`HORN` → `MUTANT BORE`)**:
  - Five bore models: **Trumpet**, **Fr. Horn**, **Foghorn** (octave-lower 60ft tube), **Glass** (crystalline inharmonic
    cylinder modes), and **Gong** (stretched bronze bell modes).
  - **Split** injects a secondary multiphonic overblow tap into the waveguide bore; **Mute** shapes the bell across
    **Open**, **Straight**, **Wah**, **Plunger**, and **Bucket**; **Growl** and **Flutter** add vocal throat rattle
    and rolled-R flutter-tongue.
- **3-Input Diode Filter & Vox-Brass Formants (`FILTER`)**:
  - Simultaneous 3-input diode-clipping resonant filter (**LP**, **LP+BP**, **BP**, **LP+HP**, **ALL 3**, **HP**) with
    **Diode Drive**, **Brass Env**, **Key Track**, **Vel Bloom**, and note-on **Scoop Pitch**.
  - Parallel 3-band **Vox-Brass Formant** shaper (`A → E → I → O → U` vowel morph + **Throat Shift** + **Formant Q**) for
    talking plunger horns and throat-singing trombones.
- **Metallic Gong Diffuser & Studio FX (`FX`)**:
  - 4-line inharmonic bronze **Gong Diffuser**, 3-phase stereo **Ensemble Chorus** + M/S **Width**, tempo-synced stereo
    ping-pong **Delay**, 4-line Hadamard **Hall Reverb**, Low/High shelves, and tape-console **Warmth**.
- **Full MPE (`BRAZZ` → `MPE` button)**:
  - Per-note pitch bend, **Press**, and **Slide** with 8 selectable destinations (**Breath**, **Shockwave**, **Fold**,
    **Cutoff**, **Vowel**, **Split**, **Vibrato**, **Pitch**). Turn MPE on for the track in the MPC's MPE settings
    (the MPC sets zone and bend range automatically) or open Brazz's **MPE** sub-page via the **MPE** button under
    **FORGE**.
- **One-Tap `FORGE` & Circuit-Bent `BENT` Board (`REV GC-101`)**:
  - Tap **FORGE** on `BRAZZ` to invent a fresh musical brass patch scaled by **Forge Amt** (leaving Volume and BENT
    intact).
  - Exposed gunmetal-bronze PCB (`REV GC-101`, coiled French horn copper mascot) with six hardware bends (`Valve Stick`,
    `Shock Leak`, `Lip Starve`, `Gong Ring`, `Diode Bleed`, `Clock Jitter`), 3-way `Bore Mod` (**Stock** /
    **Split Bore** / **Feed Horn** — patches bell output back into the lip exciter), and master **Bend** toggle. With
    **Bend Off**, output is proven **100% bit-identical** to stock.

## Status (honest)

- **Tested on an MPC Key 61** (MPC OS 3.11). No hardware CPU figure is claimed, and no other MPC model has been tried.
- **PC-verified**:
  - Native DSP probe (`tests/probe.cpp`): 0 failures — all 5 exciters, 5 mutant bores, 5 mutes, and 6 diode filter
    modes finite and audible; Burgers Shockwave and Chebyshev/West-Coast Wavefolder measurably steepen high harmonics;
    **BENT Off** proven 100% bit-identical across all 5 engines and 3 Bore Mod positions; **BENT On + Feed Horn**
    bounded and decays cleanly to silence; all 24 factory programs finite, stereo-balanced, peak-safe, and loudness-leveled;
    20 s random fuzz stress test clean; **PC CPU: 3.96% of 1 core (25.2x real time)** for 6 simultaneous Hybrid voices
    with full FX.
  - Full SDK build (`arm32` + `arm64`, GLIBC <= 2.27): validator **0 errors, 0 warnings**.
  - `host_sim`: **29 passed, 0 warnings, 0 failures** (including full MPE Get/Set, Param Lock, 3-channel bend/press/slide,
    and channel-matched note-off tests; average 1.11% CPU per 128-frame block on PC).
  - `preset_report_check`: **PASS** (98/98 parameters reported cleanly after preset picks).
  - `logo_check`: **PASS** (Greasy.wtf mark drawn via `gc_mark.py`, no text logo).
  - `preview_ui`: **0 problems** across all 8 tabs (including MPE page).
  - Desktop host build (`tools/desktop_all.py Brazz --snap`): **1/1 built**, `editor:yes`, 7-tab desktop snapshot clean.
- **Not in this version**: no dedicated MPC desktop software `--desktop` GUI layout (`GUI-Popout.json`), no WSL/Linux
  ASan run yet. Because Brazz is an **instrument**, it does **not** run on the MPC Sample (which loads effects only).

## Changes

- **0.1.0** (2026-12-22): first public release.

## Pages (6 function keys, vertical Q-Link columns of 4 on every page)

| Key | Page | What is on it |
|---|---|---|
| F1 | **BRAZZ** | Live **Horn & Shockwave Scope** (5 mutant bore cutaways, standing-wave glow, mute badge, 25-frame Burgers N-wave oscilloscope, `BREATH` & `BLAT` LED bars) + 3D **FORGE** key, **Forge Amt**, and **MPE** button · `EXCITER`: Engine, Breath, Shockwave, Fold · `HORN`: Bore, Cutoff, Formant, Split · `OUT`: Attack, Release, Reverb, Volume |
| F1 again | **MPE** | Standard MPC MPE settings page (MIDI Settings + MPE Performance with selectable Press/Slide destinations & depths) |
| F2 | **HORN** | `DRIVER`: Engine, Detune, Lip Tension, Air Noise · `BLOOM`: Breath, Shockwave, Fold, Symmetry · `MUTANT BORE`: Bore, Bell Flare, Mute, Split · `GONG & GRIT`: Gong Mix, Gong Decay, Growl, Flutter |
| F3 | **FILTER** | `DIODE`: Filter Mix, Cutoff, Snarl Reso, Diode Drive · `VOX FORMANT`: Formant, Vowel, Formant Q, Throat Shift · `BRASS ENV`: Attack, Decay, Sustain, Env Depth · `TONGUE`: Scoop Pitch, Scoop Time, Key Track, Vel Bloom |
| F4 | **MOD** | `AMP ENV`: Attack, Decay, Sustain, Release · `VIBRATO`: Rate, Depth, Delay, Breath Air · `MOD LFO`: Rate, Shape, Sync, Depth · `ROUTE`: LFO Target, Env Target, Mod Wheel, Aftertouch |
| F4 again | **PLAY** | `VOICES`: Voice Mode (Poly 6 / Poly 4 / Unison 3 / Mono / Legato), Glide, Spread, Drift · `TUNING`: Octave, Fine Tune, Bend Range, Vel Level · Reference guide panels (`HYBRID BRASS`, `MPE & EXPRESSION`) |
| F5 | **FX** | `ENSEMBLE`: Chorus, Rate, Depth, Width · `DELAY`: Mix, Time, Repeats, Tone · `HALL`: Reverb, Size, Damp, Pre-Delay · `MASTER`: Low Shelf, High Shelf, Warmth, Volume |
| F6 | **BENT** | Exposed gunmetal-bronze PCB (`REV GC-101`, coiled French horn mascot): `MOD A` (Valve Stick, Shock Leak, Lip Starve, Gong Ring) · `MOD B` (Diode Bleed, Clock Jitter, Bore Mod, **BEND MASTER**) |

## Factory Programs (24)

Golden Poly, Arena Stab, Neon Rain Swell, Desert Foghorn, Solo Lip Trumpet, Chrome Wavefold, Talking Plunger, Smoky
Wah, Diode Snarl Lead, Bronze Gong Halo, Alien Phase Horn, Cyber FM Brass, Glass Trombone, Velvet Bucket, Overblow
Split, Throat Choir Horn, Flutter Fanfare, Sub Tuba Bass, West Coast Horn, Brass Cathedral, plus 4 circuit-bent
programs (`Bent: Feedback Horn`, `Bent: Starved Valves`, `Bent: Plasma Rupture`, `Bent: Broken Clockwork`).

## Browser Images

- `browser_images/soundsmode.png` (270 × 110): Sounds mode tile featuring flaring brass bell rings and a glowing
  Burgers shockwave over warm bronze-crimson tones, with clear space in the top-right corner for the MPC's **MPE** pill.
  Find Brazz under **Sounds → Plugins**.
- `browser_images/trackedit.png` (64 × 64): Circular Track Edit icon in matching burnished bronze-gold with the white
  MPC right arrow.

## Install

1. Unzip the release download and copy the folder `GreasyCratez - VST - Brazz` into `VST2 Plugins` at the top of an
   MPC drive.
2. Requires **MPC OS 3.10.1 or later** with **Preferences → Enhancements (Beta) → Enable Enhancements** and
   **External Plugin Support** switched on.
3. Because Brazz is an **instrument**, it does **not** run on the MPC Sample.
4. For MPE: enable MPE on the track in the MPC's MPE settings, or open the **MPE** page via the **MPE** button on
   `BRAZZ`.

## Build

```bash
python tools/build_all.py
```

3D chassis plates in `tools/chassis/` are pre-baked with Blender 5.1 (`python tools/panel_paint.py` then
`blender -b -P tools/render_plates.py -- --all`); `build_all.py` never needs Blender.

## Contact

Found a bug? Open an issue here with the plugin version, your MPC model and MPC OS version.
Anything else: [support@greasy.wtf](mailto:support@greasy.wtf). New releases and announcements:
[Discord](https://greasy.wtf/discord). Made something with it? We love being tagged:
[X @GreasyCratez](https://x.com/GreasyCratez) · [Instagram @greasy.wtf](https://instagram.com/greasy.wtf) ·
[Reddit u/GreasyCratez](https://www.reddit.com/user/GreasyCratez/),
or post it in #show-and-tell on [Discord](https://greasy.wtf/discord).
All GreasyCratez plugins: [greasy.wtf/cratez](https://greasy.wtf/cratez).

## Licence

MIT (see [LICENSE](LICENSE)). Copyright (c) 2026 GreasyCratez.
Fonts: Barlow Semi Condensed and Titillium Web (SIL Open Font License, `tools/fonts/`).
All DSP, skins, and presets are original work drawing on brass synthesis and acoustic physical-modeling
literature; not affiliated with or endorsed by any other maker.
