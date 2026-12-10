# FH Vocal Chopper

A rhythmic vocal chopper (VST3, Windows) by Faderhaus, locked to the host tempo.

- **16-step pattern:** per step gate, pitch (±12 st), vowel (A E I O U formant filter) and stutter (the start of the step repeats).
  Click pads, drag pitch bars, click vowels to cycle, right-click resets.
- **Rhythm:** rate 1/8, 1/16, 1/32, length 1-16, swing, gate length; **slices:** attack, release, stutter 2x-8x.
- **Vowel filter:** per step or an A-E-I-O-U morph over 1/2 to 4 bars, amount, resonance; mix and output.
- Runs free at the host tempo when the host is stopped.
- **Presets:** Trance Gate Vox, Half-Time Stutter, Vowel Bounce, Formant Morph, Chop Lead, Pitch Ladder.
- Latency 25 ms (reported to the host). English by default, German in Faderhaus; light and dark; scalable window.

## Build

```
cmake -S . -B build -A x64
cmake --build build --config Release
build\PbVocalChopperTest_artefacts\Release\PbVocalChopperTest.exe
```

`kit/` and `design/` are copies of the shared plugin kit and design system.
