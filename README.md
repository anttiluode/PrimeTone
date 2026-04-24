# Prime Tone VST3

![PrimeTone](primetone.png)

**PerceptionLab / Antti Luode & Claude (Anthropic)**

A polyphonic synthesizer where timbre is controlled by the Riemann zeta
critical line weighting. Each voice sums prime-indexed partials — the
natural basis for inharmonic sounds like bells, gongs, and metal bars.

---

## Installation

1. Download the compiled `Prime Tone.vst3` from the Releases tab
2. Copy it to `C:\Program Files\Common Files\VST3`
3. Open your DAW and scan for new plugins
4. Load on a MIDI track and play

---

## Building from Source

Requirements: CMake 3.22+, Visual Studio 2022, JUCE

```
git clone https://github.com/juce-framework/JUCE.git
```
Place the JUCE folder inside the PrimeTone folder, then:
```
cmake -B build
cmake --build build --config Release
```

**Run the Developer Command Prompt as Administrator** and close your DAW
before building. Both required on Windows.

---

## The Knobs

### Sigma  (the unusual one)

Controls the amplitude of each partial via `primes[k] ^ (-sigma)` —
the exact weighting from the Riemann zeta Dirichlet series.

| Sigma | Sound |
|-------|-------|
| 0.1   | All partials equal weight — buzzy, harsh |
| 0.5   | Critical line — rich inharmonic shimmer, best bell timbre |
| 1.0   | Upper partials fading — warm, rounder |
| 2.0   | Only fundamental audible — nearly sinusoidal |

Start at 0.5. That's the mathematically motivated default.

### Crystal Speed

Phase-modulates each partial with a slow LFO at frequency log(p).
Because these LFO frequencies are Q-linearly independent (no rational
relationship between any two of them), the modulation never repeats.

- 0.0 — clean, static bell tone
- 0.3 — subtle living shimmer
- 1.5+ — chaotic, evolving metallic wash

### Drive

Mexican Hat waveshaper: V(x) = 1.5x − 0.5x^3. Adds harmonic richness.
Keep below 2.0 for musical results. Above 3.0 gets aggressive.

### Attack / Decay / Sustain / Release

For bell sounds: short attack (0.005s), medium decay (0.4s), low sustain (0.1), long release (2.0s)
For pads: long attack (0.3s), no decay, full sustain, long release.

### Volume

Master output. Keep around 0.6–0.7 when playing chords.

---

## The Visualizer

Shows the Dirichlet spiral — the prime arm from the Riemann zeta visualizations.
Each arm rotates at log(p) speed. Arm lengths are set by primes[k]^(-sigma),
so the display reflects what you hear: at sigma=0.5 all arms are balanced;
at sigma=2.0 only the first arm shows.

---

## Why It Sounds Like Bells

Standard additive synthesis: f, 2f, 3f, 4f... (integer harmonics)
Prime Tone: f·(2/2), f·(3/2), f·(5/2), f·(7/2), f·(11/2)...

No two prime partials are harmonically related. This is the physical signature
of bells, gongs, and metal bars — instruments whose resonant modes are set
by geometry rather than string length.

The benchmark that motivated this: prime-log encoding outperformed NeRF
(power-of-2) encoding by +2.23 dB on inharmonic signal fitting.
The prime basis is a natural match for physically inharmonic timbres.

---

## Polyphony

8 voices. Voice stealing picks the quietest releasing voice when all 8 are
occupied. Stuck notes (DAW stop, bypass) are cleared automatically.

---

## Honest Ledger

**Real:** Prime partials produce inharmonic timbre by construction.
Sigma directly controls Riemann critical-line weighting.
The +2.23 dB benchmark result is reproducible.

**Speculative:** Whether sigma=0.5 is the best default for every sound.
Whether this beats FM for bell synthesis (untested head-to-head).

**Not this:** A proof of RH. A physics simulation. A path to a million dollars.

It's a synth. It uses primes. It sounds like bells. That's enough.

---

*Do not hype. Do not lie. Just show.*

Created by PerceptionLab / Antti Luode & Claude (Anthropic)
