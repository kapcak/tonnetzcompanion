# AGENTS.md — Tonnetz Companion

VST3 instrument plugin (JUCE 8, C++17) that visualizes harmony on an Euler Tonnetz
grid from live MIDI and exports chords via drag-and-drop .mid files. Target host:
Ableton Live (Windows). See `docs/implementation-plan.md` for the full plan.

## Build & test

Toolchain: VS 2022 Build Tools (no Visual Studio IDE). CMake and Ninja ship
inside Build Tools and are NOT on PATH — prepend before building:

```bash
export PATH="/c/Program Files (x86)/Microsoft Visual Studio/2022/BuildTools/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin:$PATH"
cmake -B build -G "Visual Studio 17 2022"
cmake --build build --config Release                     # plugin + standalone
cmake --build build --config Release --target TonnetzTests
build/TonnetzTests_artefacts/Release/TonnetzTests.exe    # tests: quote the output
```

VST3 artefact: `build/TonnetzPlugin_artefacts/Release/VST3/Tonnetz Companion.vst3`
(no auto-copy to the system VST3 folder — it needs admin; Ableton's custom VST3
folder points at the build dir).

## Checks before every commit

1. Tests: `TonnetzTests` must be green (0 failed). Test output is the proof of work.
2. Build: `cmake --build build --config Release` must succeed with no new warnings
   introduced by the change.
3. No DAW is required for automated checks. Ableton testing is done by the user —
   mark those acceptance items "for manual test" instead of claiming them.

## Architecture rules (settled decisions — do not change without asking)

- Plugin is a **VST3 instrument** (`IS_SYNTH TRUE`), silent audio output. NOT a
  MIDI effect — Ableton rejects third-party VST3 MIDI effects.
- Chord insertion: drag-and-drop of a generated .mid file from the UI. No MIDI-out
  bus in v1.
- Chords: **major/minor triads only**. No 7ths/extensions in v1.
- Voicing: `chordPitches()` folds every triad into **one octave** — each pitch
  class maps to `60 + pc` (C4..B4), then sorted ascending. Used for both the
  preview sound and the exported .mid.
- Analysis: **live MIDI only** (note-ons/offs in `processBlock`). Plugins cannot
  read clips offline — accepted limitation.
- Preview synth presets are selected by the APVTS choice parameter
  `previewSound` (8 presets, default "Sine"); the processor forwards the index
  to `PreviewSynth` atomically. Persistence comes free with APVTS.
- Duplicate highlight: a current triad is highlighted at **every** visible
  lattice occurrence with the same `(triangleRoot, mode)`. P/L/R neighbour
  outlines + letters are drawn only for the canonical `triangleForTriad`; the
  white selection stroke stays single.
- Pure-logic modules (`ChordDetector`, `NeoRiemannian`, `MidiExport`) must stay
  free of JUCE UI/audio types (juce_core ok) and be covered by unit tests.
- Lattice math (exact): `pitchClass(u,v) = ((7*u + 3*v) mod 12 + 12) mod 12`
  (each row down is a minor third). Up-triangle at (u,v) = nodes
  `(u,v),(u+1,v),(u,v+1)` = **minor** triad rooted at `p = pitchClass(u,v)`
  (`{p, p+7, p+3}`). Down-triangle at (u,v) = nodes
  `(u+1,v),(u,v+1),(u+1,v+1)` = **major** triad rooted at `(p+3) mod 12`
  (`{p+7, p+3, p+10}`). Rows: v=0 is C G D A; v=-1 is A E B F#; v=+1 is
  D# A# F C. NRT classification table lives in the plan.
- A single progression (`Progression` in `src/Progression.h`) is editor-only and
  never persisted. Both sources push into it: live-MIDI triad transitions (a step
  on appearing after inactive or changing triad) and every triangle click (click
  still selects + previews). Caps: 32 chords, 32 transform tokens; transforms are
  derived from the chord sequence (recompute after undo), never stored. Undo pops
  the last step regardless of source; reset clears sequence + trail without
  touching detector state.
- Trail occurrence placement: manual-click steps pin the exact clicked
  `Triangle` (jump = `!relation(prev, cur).has_value()`); `placeStep` is used only
  for live-MIDI steps (no clicked cell) — adjacent steps use the filtered
  `edgeNeighbors` candidate with smallest `(v,u)`, jumps take the nearest visible
  occurrence, falling back to `triangleForTriad` (flagged as a jump). All steps
  use `trailMidi`; colours/widths live in `UiTheme.h` (`trailArrow*`, `jumpDash*`)
  and never replace the current-chord highlight or selection stroke.
- Progression presets (`src/Presets.h`, pure data + `resolve()`): a PRESET combo
  (17 entries, item 1 "— preset —" = unset) fills the progression after a reset.
  Each preset is a list of `(semitone offset, mode)` steps; ROOT (C..B, default C)
  is the **tonal centre** — the major tonic for major-key presets, the minor tonic
  for i-based ones — not necessarily the first chord. Selecting a preset pushes
  step 0 pinned at `triangleForTriad`, the rest as live steps (trail arrows), then
  centers the grid on the last step. Changing ROOT while a preset is selected
  re-fills; ROOT alone or re-selecting "— preset —" is a no-op. Presets: Axis,
  Sensitive, Doo-wop, Three-chord, Pachelbel Canon, Jazz ii–V–I, Mixolydian,
  Andalusian, minor i–VI–III–VII, Royal Road, Komuro, Marusa, Evangelion, Mario,
  Zelda, Epic rise, Interstellar.
- Live steps centre the grid viewport on the placed occurrence via a ~300 ms
  tween (`TonnetzGrid::centerOn` + `tickPan` driven by the editor's 30 Hz timer);
  no re-tween when the centroid is already in the central 50% of the viewport.
  Manual clicks do not recentre.
- Progression history fields scroll horizontally (wheel deltaX + deltaY mapped to
  pixels); both fields follow the tail independently after an append via a ~200 ms
  `tickScroll` lerp on the 30 Hz timer. Scrolling back into history unfollows and
  shows a "↓ N new" pill at the right edge; clicking it re-arms follow and animates
  to the tail. Undo clamps the offset in place, Reset returns to the tail, the
  "32/32" counter stays a fixed overlay, and the fade sits on whichever side still
  has hidden content. Scroll state is widget-local — it never touches progression
  data, selection, trails or sound.
- Transport: a TRANSPORT play/pause button (disabled at 50% alpha while the
  progression is empty) loops the progression through the preview synth. Editor-
  owned on the 30 Hz timer: `deltaSeconds * hostBpm / 60` beats accumulate and
  advance one step per `LENGTH` beats. `hostBpm` is an atomic read in
  `processBlock` from `getPosition()`, 120 fallback when absent; no parameters.
  The playing step's trail occurrence gets a 2px accent ring on the grid, and both
  history fields scroll to it. Pause keeps the step; play resumes it; play from a
  stopped state starts at step 0. Reset, Undo, preset fill, or any new step push
  stops playback and clears the playhead (no hot-swap). Closing the editor window
  stops playback (accepted limitation).
- A HELP button in the title bar toggles a centered ASCII-only quick-reference
  overlay (HelpOverlay in `src/PluginEditor.h`); Esc, the X, or HELP closes it.
- Cross-platform code only in shared modules (macOS/AU port is planned later).
  No Win32 API outside an explicitly named `*_Win32` file.

## Conventions

- C++17, clang-format-ish style consistent with JUCE examples (4-space indent,
  braces on same line for control flow).
- Commit messages: `type: description` (feat/fix/test/docs/refactor/chore).
- Commits after every completed task in a phase.
- Test policy: unit tests mock/need nothing external — no network, no DAW, no
  audio devices. `juce::UnitTest` + console runner target `TonnetzTests`.
