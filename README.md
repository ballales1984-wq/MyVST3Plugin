# MyVST3Plugin - Dual Oscillator Synthesizer (VST3)

JUCE-based VST3/Standalone synthesizer for Windows (and macOS via CI).

## Current Features

- 16-voice polyphonic synthesis via `juce::Synthesiser`
- Two oscillators with 7 waveforms: Sine, Square, Saw, Triangle, Pulse, FM, Organ
- PolyBLEP anti-aliasing on saw/square (band-limited step integration)
- Oscillator 2 Detune (±50 cents)
- PWM: variable pulse width for Pulse wave (0.05-0.95)
- Sub-oscillator sine one octave below with dedicated level
- Unison: 1-8 voices with detune (0-50 cents), phase spread, and stereo width control (pan per voice)
- ADSR envelope (attack/decay/sustain/release)
- Portamento/glide (0-2 s) with frequency smoothing
- Low-pass filter `juce::dsp::StateVariableTPTFilter` with cutoff, resonance, envelope amount, pre-filter saturation drive, and key tracking
- Two independent LFOs: rate, depth, and selectable target (Pitch / Filter / Amp) each
- Master gain with polyphonic compensation `1/sqrt(n)` to avoid saturation on chords
- MIDI input + virtual keyboard (`juce::MidiKeyboardState`)
- State save/restore via `juce::AudioProcessorValueTreeState` (APVTS)
- Stereo output bus, `isBusesLayoutSupported` mono/stereo
- No allocations or locks in `processBlock` (pre-allocated unison phases)

## Effects Chain

- 3-band EQ: low-shelf 200 Hz, peak 1 kHz, high-shelf 4 kHz (±12 dB), block-smoothed gains
- Stereo delay with feedback, cross-feedback for stereo width and mix, time 0.01-1 s
- Schroeder reverb (`juce::Reverb`): size, damping, mix
- Stereo chorus: LFO-modulated delay (mix, rate, depth)
- Master soft-clipping saturation (tanh) before limiter
- Output peak limiter (threshold ~0.95, attack 0.5 ms, release 80 ms, zero latency)

Anti-zipper smoothing: `juce::SmoothedValue` (50 ms) for audio-rate parameters, one-pole per block for EQ/reverb.

## Build (Windows, MSVC)

```bat
.\scripts\quick_build.bat
```

## Install (Reaper, local user)

```powershell
.\scripts\install_vst3_local.ps1
```

## Quick Standalone Test

```bat
.\scripts\test_plugin.bat
```

## PC Keyboard Mapping

Two one-octave manuals, laid out like a piano (white and black keys):

| Lower Manual (C4-B4) | C | C# | D | D# | E | F | F# | G | G# | A | A# | B |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Key | Z | S | X | D | C | V | G | B | H | N | J | M |

| Upper Manual (C5-B5) | C | C# | D | D# | E | F | F# | G | G# | A | A# | B |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Key | Q | 2 | W | 3 | E | R | 5 | T | 6 | Y | 7 | U |

- `-` / `+` shift octave down / up (base C4, range C2..C6); works with both main keyboard and numpad. Current octave is shown above the keyboard.
- Editor must have keyboard focus; played notes light up on the drawn keyboard.

## Parameters Exposed to Host

| Group | Parameter | Range | Default |
|---|---|---|---|
| Oscillators | Osc1 Wave | Sine/Square/Saw/Triangle/Pulse/FM/Organ | Sine |
| | Osc2 Wave | Sine/Square/Saw/Triangle/Pulse/FM/Organ | Saw |
| | Osc1 Level | 0.0 - 1.0 | 0.8 |
| | Osc2 Level | 0.0 - 1.0 | 0.6 |
| | Osc2 Detune (cents) | -50 - +50 | 5 |
| | Pulse Width | 0.05 - 0.95 | 0.25 |
| | Sub Osc Level | 0.0 - 1.0 | 0.0 |
| Unison | Unison Voices | 1 - 8 | 2 |
| | Unison Detune (cents) | 0 - 50 | 7 |
| | Unison Stereo Width | 0.0 - 1.0 | 0.7 |
| ADSR | Attack (s) | 0.001 - 2.0 | 0.01 |
| | Decay (s) | 0.001 - 2.0 | 0.2 |
| | Sustain | 0.0 - 1.0 | 0.7 |
| | Release (s) | 0.001 - 4.0 | 0.3 |
| | Portamento (s) | 0.0 - 2.0 | 0.0 |
| Filter | Filter Cutoff (Hz) | 20 - 18000 | 8000 |
| | Filter Resonance | 0.0 - 1.0 | 0.2 |
| | Filter Env Amount | 0 - 8000 Hz | 0 |
| | Filter Drive | 0.0 - 1.0 | 0.0 |
| | Filter Key Track | 0.0 - 1.0 | 0.0 |
| LFO | LFO Rate (Hz) | 0.1 - 20.0 | 2.0 |
| | LFO Depth | 0.0 - 1.0 | 0.0 |
| | LFO Target | Pitch/Filter/Amp | Filter |
| | LFO2 Rate (Hz) | 0.1 - 20.0 | 5.0 |
| | LFO2 Depth | 0.0 - 1.0 | 0.0 |
| | LFO2 Target | Pitch/Filter/Amp | Filter |
| Output | Master Gain | 0.0 - 1.0 | 0.7 |
| | Saturation | 0.0 - 1.0 | 0.0 |
| EQ | EQ Low (dB) | -12 - +12 | 0 |
| | EQ Mid (dB) | -12 - +12 | 0 |
| | EQ High (dB) | -12 - +12 | 0 |
| Delay | Delay Time (s) | 0.01 - 1.0 | 0.25 |
| | Delay Feedback | 0.0 - 0.9 | 0.3 |
| | Delay Mix | 0.0 - 1.0 | 0.0 |
| Reverb | Reverb Size | 0.0 - 1.0 | 0.5 |
| | Reverb Damping | 0.0 - 1.0 | 0.5 |
| | Reverb Mix | 0.0 - 1.0 | 0.0 |
| Chorus | Chorus Mix | 0.0 - 1.0 | 0.0 |
| | Chorus Rate (Hz) | 0.1 - 8.0 | 1.0 |
| | Chorus Depth | 0.0 - 1.0 | 0.5 |

## CI

GitHub Actions builds in Release on Windows (`windows-latest`, MSVC/NMake) and macOS (`macOS-latest`, Unix Makefiles) on every push/PR to `master`, uploading the VST3 artifact.
