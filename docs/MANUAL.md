# Metcha Iterum: Manual

[Español](MANUAL.es.md) · [Back to the README](../README.md)

Metcha Iterum is a percussion and drone voice for VCV Rack 2 built only from
sawtooth waves. A trigger fires an attack/decay envelope; the envelope shapes the
volume and, through **Bash**, the tone. With ENVELOPE fully clockwise the voice
runs freely as an oscillator.

## 1. Sound generation

Choose the engine with the **SKIN / LIQUID / METAL** button (LED green / amber / red):

* **Skin:** six sawtooth oscillators on the harmonic series (1×, 2×, … 6× the
  pitch), added together. Each one has its own decay: the higher ones die away
  sooner, so a hit starts bright and ends round.
* **Liquid:** Skin plus a pitch envelope. Every hit starts up to 2.2 octaves higher
  and falls to the set pitch. The fall is shorter with a short ENVELOPE.
* **Metal:** two chains of three oscillators. In each chain the third oscillator
  modulates the phase of the second and the second the phase of the first, at
  inharmonic ratios; the modulators decay sooner than the carriers. Every
  oscillator is two sawtooths at the same pitch added together, which gives a wave
  between sawtooth and square.

**BASS / ALTO / TREBLE** (LED green / amber / red) moves the pitch up 0, 2 or 4 octaves.

**Variable sample rate:** the engine does not run at Rack's sample rate. It runs at
a whole multiple of the frequency of its lowest oscillator (between about 1.6× and
3.5× Rack's rate), so the aliasing of the sawtooths, of Smash and of Saw Mod lands
on the harmonics of the note. Settings that are not harmonic (Metal, Profundity)
keep a little aliasing character, as intended. The result is brought back to Rack's
rate with a high-quality windowed-sinc filter, which adds no aliasing of its own
(10 samples of latency, compensated on the envelope).

## 2. Controls

* **PITCH:** C1 × 2^knob, from 2 octaves below C1 to 5 octaves above it (default C2, 65.4 Hz).
  The PITCH input is 1 V/oct and adds to the knob. Right-click → *Pitch knob in
  semitone steps* for coarse tuning.
* **ENVELOPE:** decay time of the envelope, from 6 ms (a short pop) to 6 s,
  exponential. Attack is 0.4 ms. A new trigger restarts the envelope from where it
  is, without clicks. The last few degrees (fully clockwise) are **free running**:
  the envelope no longer touches the volume and the voice sounds all the time; a
  trigger hard-resets the oscillators (useful for sync effects) and still fires the
  envelope for ENV OUT and Bash (6 s decay).
* **LPF:** low-pass filter made of two 2-pole non-resonant filters in series. The
  cutoff follows the pitch: fully counter-clockwise it sits just under the
  fundamental, and it opens over 9.5 octaves. Fully clockwise the filter is off.
* **SAW MOD:** every sawtooth x (0…1) becomes Frac((2·s + 1)·x): one tooth at 0,
  up to three at full, giving PWM and sync-like sweeps.
* **SMASH:** the summed wave is multiplied by up to 12× and wrapped back into range
  (modulo), instead of folded. Gentle at first, harsh and buzzy at full.
* **PROFUNDITY:** blends in a second set of oscillators half a cycle out of phase
  and slightly detuned (chorus), and makes the sample rate drift at random, which
  detunes the whole voice. The DEEP input is its CV.
* **BASH:** attenuverter for the envelope. 12:00 does nothing; to the right the
  envelope adds to SMASH, PROFUNDITY and LPF, to the left it subtracts from them.
* **HIT:** click either orange light to fire the envelope by hand.

## 3. Inputs and outputs

| Jack | Range |
|---|---|
| PITCH | 1 V/oct, adds to the knob |
| TRIG | Trigger or gate, rising edge above 1.8 V (reset below 0.6 V) |
| ENVELOPE, LPF, SAW MOD, SMASH, DEEP | 0–5 V = full knob range, added to the knob |
| BASH | −5…+5 V = full attenuverter range, added to the knob |
| S/L/M, B/A/T | 0–1.67 V: as the button; 1.67–3.33 V: one step further; 3.33–5 V: two steps further |
| OUT | Audio, up to about ±7 V |
| ENV OUT | Envelope, 0–5 V |

**Polyphony:** the number of channels on PITCH or TRIG (the larger, up to 16) sets
the number of voices. Every other CV is read per voice; a mono cable applies to all.

## 4. Lights

* Two red lights at the top: both on for about one second at start-up; then left =
  envelope, right = output level.
* Two orange HIT lights: flash on every trigger or click.
* Green / amber / red light beside each hexagonal button: current engine (Skin /
  Liquid / Metal) and range (Bass / Alto / Treble), including the CV offset.

## 5. Right-click menu

* *Pitch knob in semitone steps*
* *Skin / Liquid / Metal* and *Bass / Alto / Treble*: choose directly.
