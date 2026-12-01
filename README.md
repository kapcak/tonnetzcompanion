# Tonnetz Companion

A MIDI companion plugin (VST3 instrument, silent) that shows the harmony of the
notes on the track on an Euler **Tonnetz** grid — major/minor triads light up as
triangles, with neo-Riemannian (P/L/R) transition targets highlighted. Chords can
be dragged out of the plugin straight into the DAW piano roll as MIDI clips.

- Target host: Ableton Live (Windows); macOS/AU (Logic Pro) is a planned port.
- Built with [JUCE 8](https://juce.com) (Starter license applies while
  non-commercial; JUCE is GPLv3-or-commercial dual).
- See `docs/implementation-plan.md` for design and phases.

## Build

```bash
cmake -B build -G "Visual Studio 17 2022"
cmake --build build --config Release
```

Requires Visual Studio 2022 Build Tools (C++ workload) and CMake ≥ 3.22.
The VST3 lands in `build/TonnetzPlugin_artefacts/Release/VST3/` — point
Ableton's "Use custom VST3 plugin folder" at it (copying to the system VST3
folder needs admin, so auto-copy is off).

## Tests

```bash
cmake --build build --config Release --target TonnetzTests
build/TonnetzTests_artefacts/Release/TonnetzTests.exe
```
