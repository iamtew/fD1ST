# fD1ST

Product name: **fD1ST**  
Spoken / short: **DIST** (from **distortion**). The leading **f** is **fx**. Stylized `D1ST` is the same letters as DIST (`1` = I). Never “fist.”  
Tagline: **Watch the signal break.**  
Kind: stereo multiband distortion / saturation  
Framework: JUCE (Projucer, no CMake)  
Language: C++17  
Targets: VST3, Standalone  
I/O: stereo audio in, stereo audio out

Forest Depth chrome. Behavior classes come from public saturator docs (bands, spectrum splits, per-band drive). DSP, names, and look are original. Not Path / Focus / Motion.

---

## 1. Identity

Id: `forest-depth`  
Name: **Forest Depth**

Main **is** the plugin: burgundy chrome, not a black skin with a red logo.

Ship **only** these six hexes. Mix and alpha of them is allowed.

| Label | Hex | Role |
|-------|-----|------|
| Main | `#900020` | background, chrome, large surfaces |
| Deep Emerald | `#0F6B4E` | wet / processed, selection |
| Soft Sage | `#A8C5B0` | text, dry ghost |
| Dark Forest | `#1A3C32` | wells, nested panels |
| Black | `#000000` | voids, plot interior |
| White | `#FFFFFF` | peaks, readouts |

### Stack

- JUCE from `%USERPROFILE%\JUCE`. Projucer only. `juce_dsp` for crossovers and FFT.
- APVTS for host parameters.
- Host sample rates 44.1 / 48 / 88.2 / 96 / 176.4 / 192 kHz. Block sizes 32–2048.
- Denormal flush on the audio thread. No allocations on the audio thread after `prepareToPlay`.

### Non-goals

- AU, AAX, CLAP, VST2, iOS.
- Catalog tile on audio.stupid.systems until the Meat Bag asks.
- CMake.
- Third-party trademarks, factory banks, or look-alike chrome.
- Reverse-engineering binaries.

---

## 2. Signal flow (this slice)

Fixed **3 bands**. Complementary Linkwitz-Riley **24 dB/oct**, min-phase.

```
in stereo
  -> LR24 split at xover1_hz, then high side at xover2_hz
  -> per band: Glow (tanh) with drive + mix vs dry band
  -> sum bands
  -> Out gain (out_db, default 0 dB)
  -> out stereo
```

Host bypass copies input to output.

Shaper: `y = tanh(x * 10^(drive_db/20))`, then `lerp(dryBand, y, mix)`.  
**Missing this slice:** auto makeup on drive (public saturators compensate level as drive rises).

Splits: `xover1_hz` default **200**, `xover2_hz` default **2000**, 20 Hz–20 kHz, strictly increasing, ≥1/6 octave gap. Clamp in DSP if they cross.

Style this slice: **Glow** (tanh) on every band. Later styles stay original (Glow, Ember, Print, Crush). Do not ship trademarked amp names.

---

## 3. Parameters

| ID | Range | Default |
|----|-------|---------|
| `out_db` | −24…+24 dB | 0 |
| `xover1_hz` | 20…20 kHz log | 200 |
| `xover2_hz` | 20…20 kHz log | 2000 |
| `b0_drive_db` `b1_drive_db` `b2_drive_db` | 0…36 dB | 0 |
| `b0_mix` `b1_mix` `b2_mix` | 0…1 | 1 |

Selected band is editor state, not a host parameter.

---

## 4. Spectrum

Log frequency **20 Hz–20 kHz**. Dry is a dark Forest fill; wet overlays as a lighter sage wash with a sharp white outline so the difference is readable. Two vertical splits at the xovers; drag X writes the param. Click a region to select Lo / Mid / Hi. One Drive + Mix strip for the selected band.

FFT on the message thread from a lock-free probe. Audio thread only writes the ring.

---

## 5. Later (not this binary)

Still this product: 3-band Glow + spectrum. Not Path / Focus / Motion. Not six topologies.

1. Glow auto makeup (RMS vs a 200 Hz sine as drive rises).
2. Listen: Wet / Dry / Delta. Dry is latency-matched input. Delta is `wet − dry`. Caustic waits until Delta is useful.
3. Oversampling Off / 2× (`juce::dsp::Oversampling`). Not 8× / 32× / linear-phase FIR until 2× is not enough.
4. Global mix after the band sum (and after Listen).
5. Band solo (mute if needed). Enable/disable can wait.
6. Short original styles: Glow, Ember, Print, Crush. No amp-brand names.
7. Heat: ±12 dB offset on all three band drives.
8. Self-test: silence in/out, makeup RMS, Prism sum flatness, no alloc in `processBlock`, Delta silent at mix 0.

Keep FFT 2048. No OpenGL. No factory bank until the Meat Bag asks.

Do not add: extra bands, per-split slope, lin-phase, Cavity, Ring, per-band tone/filter/dyn, M/S routes, Motion/Wiring, sidechain, Spread/Motion macros, A/B morph.

---

## 6. Build order

- [x] **Step 0** — compiling VST3 + Standalone: burgundy editor, stereo thru, `out_db`.
- [x] **This slice** — 3-band Glow, spectrum + splits, per-band drive/mix.
