# Metcha Iterum: Module for VCV Rack 2

An aggressive percussion and drone voice built only from sawtooth waves. Three
engines (**Skin**, **Liquid** and **Metal**), a modulo wave destroyer (**Smash**),
a PWM/sync-like **Saw Mod**, a chorus and drift effect (**Profundity**), a low-pass
filter that follows the pitch, and **Bash**, which sends the envelope to Smash,
Profundity and the LPF. Like a hardware voice of this kind, the engine runs at a
sample rate that is a whole multiple of its lowest oscillator, so aliasing lands on
the harmonics of the sound. 10 HP, polyphonic, brand *Metcha*.

![Metcha Iterum](res/preview.png)

📖 **Full manual:** [English](docs/MANUAL.md) · [Español](docs/MANUAL.es.md) · 🔊 [Audio examples](#audio-examples)

## Controls

| Control | What it does |
|---|---|
| PITCH (+ 1 V/oct CV) | Base pitch, C1 × 2^knob over 7 octaves (−2…+5, default C2). Right-click: semitone steps. |
| ENVELOPE (+ CV) | Decay of the AD envelope, from a short pop (6 ms) to 6 s. Fully clockwise: free running (no envelope on the volume, a trigger hard-resets the oscillators). |
| LPF (+ CV) | Two 2-pole non-resonant low-pass filters that follow the pitch. Fully clockwise: off. |
| SAW MOD (+ CV) | Frac((2·s + 1)·x) on every sawtooth: PWM and sync-like timbres. |
| SMASH (+ CV) | Modulo wave destroyer: the wave is wrapped back into range, harder as you turn. |
| PROFUNDITY (+ DEEP CV) | Adds out-of-phase, slightly detuned oscillators (chorus) and random drift of the sample rate. |
| BASH (+ CV, −5…+5 V) | Attenuverter: sends the envelope to Smash, Profundity and LPF. 12:00 off, right positive, left negative. |
| SKIN / LIQUID / METAL (+ S/L/M CV) | Skin: 6 additive sawtooth partials, each with its own decay. Liquid: Skin with a pitch sweep. Metal: 2 chains of 3 phase-modulated oscillators. LED green / amber / red. |
| BASS / ALTO / TREBLE (+ B/A/T CV) | Shifts the pitch 0 / +2 / +4 octaves. LED green / amber / red. |
| TRIG / HIT | A trigger or gate (threshold 1.8 V) fires the envelope. Click either orange HIT light to fire it by hand. |
| OUT | Audio, up to about ±7 V depending on the settings. |
| ENV OUT | The envelope, 0 to 5 V. |

The S/L/M and B/A/T CVs add 0, 1 or 2 steps to the button setting (0–1.67 V,
1.67–3.33 V, 3.33–5 V). All knob CVs add 0–5 V = full knob range. PITCH and TRIG
set the number of polyphonic voices (up to 16).

**Lights:** the two red lights at the top flash together at start-up, then show the
envelope (left) and the output level (right). The orange HIT lights flash on every
trigger.

## Audio examples

Rendered with Iterum's own engine (`make demo`), 48 kHz mono WAV. These are
recordings of this plugin, not of any hardware.

| File | Settings |
|---|---|
| [1-skin-kick.wav](demos/1-skin-kick.wav) | Skin, Bass, short envelope, LPF and a little Smash and Bash |
| [2-liquid-kick.wav](demos/2-liquid-kick.wav) | Liquid: the same with the pitch sweep |
| [3-synth-bass.wav](demos/3-synth-bass.wav) | Skin, a sequence, Saw Mod and Smash with Bash |
| [4-crunchy-lead.wav](demos/4-crunchy-lead.wav) | Skin, higher, Saw Mod, Smash and Profundity |
| [5-metal-hihat.wav](demos/5-metal-hihat.wav) | Metal, very short envelope, LPF off |
| [6-metal-bell.wav](demos/6-metal-bell.wav) | Metal, longer envelope, Profundity |
| [7-free-running-drone.wav](demos/7-free-running-drone.wav) | Envelope fully clockwise (free running), Profundity, Smash and LPF slowly moving |

## Installing

1. Download the `.vcvplugin` for your system (Windows, Linux, or macOS Intel / Apple Silicon) from the [latest release](https://github.com/inforlk/Metcha-Iterum/releases/latest).
2. Copy it into the `plugins-<os>-<cpu>` folder of your Rack user folder (in Rack: *Help → Open user folder*).
3. Restart Rack. The module shows up in the browser as **Metcha Iterum** (brand *Metcha*).

## Building from source

1. Set up the build tools for your OS as described in the
   [VCV Rack plugin development guide](https://vcvrack.com/manual/Building#Building-Rack-plugins)
   and download the Rack SDK for your platform.
2. In the plugin folder:
   ```
   export RACK_DIR=/path/to/Rack-SDK
   make            # build the plugin
   make dist       # create dist/MetchaIterum-<version>-<os>-<cpu>.vcvplugin
   make install    # copy it to your Rack plugins folder
   ```
3. Engine tests without opening Rack: `make test` (220 checks: 1 V/oct tracking at 44.1, 48 and 96 kHz, envelope, free running, Liquid sweep, Bash, and stability of every mode at the extremes).
4. Audio examples without Rack: `make demo` writes the WAV files to `demos/`.
5. CPU benchmark with Rack's compiler flags: `make bench` (about 1 % of one core per voice at 48 kHz).

GitHub Actions (`.github/workflows/build-plugin.yml`) runs engine tests and builds all platforms on pushes to `main` and pull requests without changing any published release. For a test build, open **Actions → Build VCV Rack Plugin → Run workflow** and select `windows` (default) or `all`; the `.vcvplugin` files are available as workflow artifacts.

To publish an approved new version, update `plugin.json`, commit it to `main`, and push a new tag `v<plugin.json version>`. The workflow runs the tests, verifies all four packages, generates release notes from the commit history and publishes a new release. Existing releases are never overwritten.

## Files

| File | Contents |
|---|---|
| `src/IterumEngine.hpp` | Engine: oscillators, envelopes, Smash, Saw Mod, LPF, Profundity, variable sample rate and resampler. No Rack dependencies. |
| `src/MetchaIterum.cpp` | Module: controls, CV, buttons, lights, polyphony, panel widgets and menu. |
| `src/IterumLayout.hpp` | Component positions (generated by `tools/make_layout.py`). |
| `res/MetchaIterum.svg` | Panel. |
| `res/components/*.svg` | Knob, buttons and jack. |
| `tools/` | Scripts that drew the panel (`trace.py`, `make_panel.py`, `positions.py`), `make_layout.py` and `make_preview.py` (generates `res/preview.png`). |
| `tests/` | Tests (`make test`), audio examples (`make demo`) and benchmark (`make bench`). |

## Patch ideas

* **Kick:** Skin, Bass, ENVELOPE around 10:00, LPF around 1:00, BASH a little right.
* **Synth bass:** a sequencer into PITCH and TRIG, SAW MOD and SMASH a little, BASH right so each note opens up.
* **Hats and cymbals:** Metal, Treble, ENVELOPE short, LPF off.
* **Drone:** ENVELOPE fully clockwise, PROFUNDITY up, slow LFOs into SMASH and LPF.
* **Envelope follower:** ENV OUT into another module's filter or VCA so it moves with every hit.

### Example patch

[`patches/Iterum Basic.vcv`](https://github.com/inforlk/Metcha-Iterum/raw/main/patches/Iterum%20Basic.vcv) (click to download it, then open it with **File > Open**): SEQ3 plays a sequence into PITCH and TRIG; Iterum (Skin, Bass) goes straight to the AUDIO module. Pick your own audio device in the AUDIO module.

## License

Copyright © 2026 Pablo. Licensed under the GNU General Public License v3.0 or later; see [LICENSE](LICENSE).
