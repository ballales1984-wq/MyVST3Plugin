# MyVST3Plugin - Sintetizzatore Dual Oscillatore (VST3)

Sintetizzatore VST3/Standalone basato su JUCE per Windows (e macOS via CI).

## Funzionalità attuali

- Sintesi polifonica a 16 voci tramite `juce::Synthesiser`
- Due oscillatori con 7 forme d'onda: Sine, Square, Saw, Triangle, Pulse, FM, Organ
- PolyBLEP anti-aliasing su saw/square (integrazione a gradini limitati di banda)
- Detune Oscillatore 2 (±50 centesimi)
- Unisono: 1-8 voci con detune (0-50 centesimi) e spread di fase
- Inviluppo ADSR (attack/decay/sustain/release)
- Filtro low-pass `juce::dsp::StateVariableTPTFilter` con cutoff, risonanza e quantità di inviluppo
- LFO: rate, depth e target selezionabile (Pitch / Filter / Amp)
- Guasto master con compensazione polifonica `1/sqrt(n)` per evitare saturazione sugli accordi
- Input MIDI + tastiera virtuale (`juce::MidiKeyboardState`)
- Salvataggio/ripristino stato via `juce::AudioProcessorValueTreeState` (APVTS)
- Bus di output stereo, `isBusesLayoutSupported` mono/stereo
- Nessuna allocazione né lock in `processBlock` (fasi unisono pre-allocate)

## Catena effetti

- EQ 3 bande: low-shelf 200 Hz, peak 1 kHz, high-shelf 4 kHz (±12 dB), guadagni smorzati a blocco
- Delay stereo con feedback, cross-feedback per larghezza stereo e mix, tempo 0.01-1 s
- Riverbero Schroeder (`juce::Reverb`): size, damping, mix

Smoothing anti-zipper: `juce::SmoothedValue` (50 ms) per i parametri audio-rate, one-pulse a blocco per EQ/riverbero.

## Build (Windows, MSVC)

```bat
.\scripts\quick_build.bat
```

## Install (Reaper, utente locale)

```powershell
.\scripts\install_vst3_local.ps1
```

## Test standalone rapido

```bat
.\scripts\test_plugin.bat
```

## Mappatura tastiera PC

Due manuali di un'ottava ciascuno, disposti come un pianoforte (tasti bianchi e neri):

| Manuale inferiore (C4-B4) | C | C# | D | D# | E | F | F# | G | G# | A | A# | B |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| tasto | Z | S | X | D | C | V | G | B | H | N | J | M |

| Manuale superiore (C5-B5) | C | C# | D | D# | E | F | F# | G | G# | A | A# | B |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| tasto | Q | 2 | W | 3 | E | R | 5 | T | 6 | Y | 7 | U |

- `-` / `+` spostano l'ottava giù / su (base C4, range C2..C6); funzionano sia la tastiera principale che il tastierino numerico. L'ottava corrente è mostrata sopra la tastiera.
- L'editor deve avere il focus della tastiera; le note suonate si illuminano sulla tastiera disegnata.

## Parametri esposti all'host

| Gruppo | Parametro | Range | Default |
|---|---|---|---|
| Oscillatori | Osc1 Wave | Sine/Square/Saw/Triangle/Pulse/FM/Organ | Sine |
| | Osc2 Wave | Sine/Square/Saw/Triangle/Pulse/FM/Organ | Saw |
| | Osc1 Level | 0.0 - 1.0 | 0.8 |
| | Osc2 Level | 0.0 - 1.0 | 0.6 |
| | Osc2 Detune (cents) | -50 - +50 | 5 |
| Unisono | Unison Voices | 1 - 8 | 2 |
| | Unison Detune (cents) | 0 - 50 | 7 |
| ADSR | Attack (s) | 0.001 - 2.0 | 0.01 |
| | Decay (s) | 0.001 - 2.0 | 0.2 |
| | Sustain | 0.0 - 1.0 | 0.7 |
| | Release (s) | 0.001 - 4.0 | 0.3 |
| Filtro | Filter Cutoff (Hz) | 20 - 18000 | 8000 |
| | Filter Resonance | 0.0 - 1.0 | 0.2 |
| | Filter Env Amount | 0 - 8000 Hz | 0 |
| LFO | LFO Rate (Hz) | 0.1 - 20.0 | 2.0 |
| | LFO Depth | 0.0 - 1.0 | 0.0 |
| | LFO Target | Pitch/Filter/Amp | Filter |
| Uscita | Master Gain | 0.0 - 1.0 | 0.7 |
| EQ | EQ Low (dB) | -12 - +12 | 0 |
| | EQ Mid (dB) | -12 - +12 | 0 |
| | EQ High (dB) | -12 - +12 | 0 |
| Delay | Delay Time (s) | 0.01 - 1.0 | 0.25 |
| | Delay Feedback | 0.0 - 0.9 | 0.3 |
| | Delay Mix | 0.0 - 1.0 | 0.0 |
| Reverb | Reverb Size | 0.0 - 1.0 | 0.5 |
| | Reverb Damping | 0.0 - 1.0 | 0.5 |
| | Reverb Mix | 0.0 - 1.0 | 0.0 |

## CI

GitHub Actions compila in Release su Windows (`windows-latest`, MSVC/NMake) e macOS (`macOS-latest`, Unix Makefiles) a ogni push/PR su `master`, caricando l'artefatto VST3.
