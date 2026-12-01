# Tonnetz MIDI Companion — Implementation Plan

> **For Hermes:** Use subagent-driven-development skill to implement this plan task-by-task (delegation unit = one `opencode run` per phase; each phase has a checklist).

**Goal:** A VST3 instrument plugin ("Tonnetz Companion") for Ableton Live that visualizes harmony on an Euler Tonnetz grid from live MIDI input (major/minor triads only) and lets the user drag-and-drop chords into the DAW piano roll.

**Architecture:** JUCE 8 (C++, CMake FetchContent) plugin built as a **VST3i (instrument)** — this is the only category Ableton accepts third-party plugins in that receives the track's MIDI. No audio output (silent instrument). UI is a custom-drawn Tonnetz lattice (triangular grid). Pure-logic modules (chord detection, neo-Riemannian math, SMF export) are UI-free and unit-tested in a separate console test target.

**Tech Stack:** C++17, JUCE 8 (GPLv3/Starter dual license — project is currently non-commercial, Starter applies), CMake ≥ 3.22, MSVC (VS 2022 Build Tools), juce::UnitTest for tests.

---

## Settled design decisions (NON-NEGOTiable — do not re-open)

1. Plugin category: **VST3 instrument** (`IS_SYNTH TRUE`, silent output). Not a MIDI effect — Ableton rejects third-party VST3 MIDI effects. The instrument receives all track MIDI, which is enough for live analysis.
2. Chord insertion into the DAW: **drag-and-drop of a generated .mid file** from the plugin UI (Scaler/Cthulhu style). No MIDI-out bus in v1.
3. Chord vocabulary: **major and minor triads only** (classic Tonnetz). No 7ths/extensions in v1.
4. Analysis mode: **live MIDI only** (note-ons/offs passing through `processBlock`). Offline reading of clips is impossible for plugins — accepted limitation.
5. Portability: code must not use Windows-only APIs in shared modules. macOS/AU (Logic Pro) is a **deferred phase**; drag-out must go through JUCE's cross-platform drag API so the port stays possible.
6. Tests are pure-logic (`juce::UnitTest`, console target `TonnetzTests`), run headless, no DAW needed. Manual Ableton testing is done by the user.
7. If JUCE `Component::startDragging` file-drag does not reach Ableton on Windows, fallback is a "Save .mid…" button; drag attempt remains primary. This is the one known platform risk (see Risks).

## Lattice mathematics (implement exactly this)

Grid coordinates `(u, v)` (integers). Pitch class of node:

```
pc(u, v) = (7*u + 4*v) mod 12        // u axis = perfect fifths (+7 right), v axis = major thirds (+4 up)
```

Triangles (each is a triad of pitch classes):

- **Upward triangle at (u,v)** — nodes `(u,v), (u+1,v), (u,v+1)` → pcs `{p, p+7, p+4}` = **major** triad, root `p = pc(u,v)`.
- **Downward triangle at (u,v)** — nodes `(u+1,v), (u,v+1), (u+1,v+1)` → pcs `{p+7, p+4, p+11}` = **minor** triad, root `(p+4) mod 12`.

Neo-Riemannian relations between edge-adjacent triangles (they always share 2 of 3 pcs). Classification table by mode and root delta (Δ = (rootB − rootA) mod 12):

| A → B | Δ=0 | Δ=4 | Δ=9 | Δ=3 | Δ=8 |
|---|---|---|---|---|---|
| major → minor | P | L | R | — | — |
| minor → major | P | — | — | R | L |

Each current triangle has exactly 3 edge-neighbors, one per relation (P, L, R); highlight all three as "possible transitions".

## Chord detection (live)

Maintain per-pitch-class sounding note count from `processBlock` MIDI (note-on ++, note-off --). A triad is recognized iff exactly 3 distinct pitch classes are sounding and the set equals `{r, r+4, r+7}` (major at r) or `{r, r+3, r+7}` (minor at r). Any other count/set → no chord highlighted. Publish the result as atomics read by the editor timer (~30 Hz).

## MIDI export

Standard MIDI File, format 0, one track, 96 ticks per quarter note. On insert: note-on (vel 100) at delta 0 for the 3 chord tones in ascending order, note-offs at `chordLengthBeats * 96` ticks (one combined note-off event per note, delta-encoded), End of Track meta. File name: `<Root><mode>_<beats>b.mid` (e.g. `Cmaj_4b.mid`) in the system temp dir. Chord length comes from the UI control (beats, 0.25–16, default 4).

---

## Project layout

```
tonnetz-plugin/
  CMakeLists.txt              # top-level: JUCE FetchContent, plugin + tests targets
  AGENTS.md                   # agent rules (build/test commands, conventions)
  README.md
  docs/implementation-plan.md # copy of this plan
  src/
    PluginProcessor.h/.cpp    # AudioProcessor, MIDI state tracking, APVTS params
    PluginEditor.h/.cpp       # editor: grid + controls layout
    TonnetzGrid.h/.cpp        # custom Component: lattice drawing, pan/zoom, hit-testing
    ChordDetector.h/.cpp      # pure logic: active pitch classes -> optional triad
    NeoRiemannian.h/.cpp      # pure logic: lattice math, triangle enumeration, P/L/R
    MidiExport.h/.cpp         # pure logic: SMF bytes builder + temp-file writer
  tests/
    TestMain.cpp              # juce::UnitTestRunner console entry
    ChordDetectorTests.cpp
    NeoRiemannianTests.cpp
    MidiExportTests.cpp
```

---

## Phases (one `opencode run` per phase; run sequentially)

### Phase 1 — Scaffold: buildable empty plugin

**Objective:** `cmake --build` produces a VST3 + Standalone that loads (silent), with test target wired.

**Tasks:**
1. `git init`, `CMakeLists.txt` with `FetchContent_Declare(JUCE ...)` (juce-framework/JUCE, tag `8.0.x` latest stable), `juce_add_plugin(TonnetzPlugin ... PRODUCT_NAME "Tonnetz Companion" COMPANY_NAME "kapbi" PLUGIN_MANUFACTURER_CODE Kpbi PLUGIN_CODE Tnzc FORMATS VST3 Standalone IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT FALSE COPY_PLUGIN_AFTER_BUILD FALSE)` (no auto-copy: the system VST3 folder needs admin; Ableton's custom VST3 folder points at the build artefacts dir instead).
2. Minimal `PluginProcessor` (silent `processBlock`: clears audio, passes MIDI untouched), `PluginEditor` (empty component, fixed size 900x600, resizable with limits).
3. `tests/` console target `TonnetzTests` linking `juce_core` + logic sources, with one placeholder test.
4. `AGENTS.md` (build/test commands, conventions, decisions list from above).

**Acceptance:**
- [ ] `cmake -B build -G "Visual Studio 17 2022" && cmake --build build --config Release` succeeds
- [ ] `build/TonnetzPlugin_artefacts/Release/VST3/Tonnetz Companion.vst3` exists
- [ ] `build/.../TonnetzTests.exe` runs and prints "1 test passed"
- [ ] Standalone launches without crash (quick smoke, then close)

### Phase 2 — Pure logic + tests (TDD, no UI)

**Objective:** ChordDetector, NeoRiemannian, MidiExport implemented and green.

**Tasks (TDD each: failing test → impl → green):**
1. `NeoRiemannianTests`: `pc(u,v)` formula; triangle → {pcs, mode, root} for known cells (e.g. (0,0) up = C major; (0,0) down = E minor); P/L/R classification matches the table above in both directions; each triangle has exactly 3 edge-neighbors with distinct relations.
2. `ChordDetectorTests`: {0,4,7}→C major; {9,0,4}→A minor; 2 notes / 4 notes / duplicates → none; note-on/note-off bookkeeping.
3. `MidiExportTests`: exported bytes parse back to 3 note-ons at 0 and 3 note-offs at `beats*96` (write a tiny SMF reader inside the test); varint encoding cases (0, 127, 128); End of Track present.

**Acceptance:**
- [ ] `TonnetzTests.exe` output: all tests passed, 0 failed (quote the output in the phase report)

### Phase 3 — Tonnetz UI grid

**Objective:** The lattice renders and is interactive.

**Tasks:**
1. `TonnetzGrid` component: draw nodes (circles + note names, enharmonic spelling via sharp names C..B), triangle edges, alternating up/down triangle tints; coordinate→pixel transform with zoom (wheel, 0.5–3.0) and pan (drag empty space).
2. Hit-testing: click selects the triangle under cursor (store selected triad), selected triangle drawn with accent stroke.
3. Static preview: hardcoded "current chord = C major" renders as filled triangle; neighbors P/L/R outlined with labels.

**Acceptance:**
- [ ] Standalone shows the grid; pan/zoom work; clicking any triangle selects it (selection visibly follows)
- [ ] C major triangle filled; its P/L/R neighbors outlined (manual screenshot by user or agent via standalone)

### Phase 4 — Live MIDI analysis → highlighting

**Objective:** Playing notes highlights the recognized triad in real time.

**Tasks:**
1. `PluginProcessor`: per-pitch-class sounding counters updated from `processBlock` MIDI; atomic `currentTriad` (root, mode, active flag) recomputed on change.
2. `PluginEditor` timer (30 Hz) reads state, updates `TonnetzGrid` current chord + neighbor highlights, repaints only on change.
3. Edge cases: held notes across many buffers; overlapping same-pitch notes (counter, not bool); all-notes-off / CC123 resets counters.

**Acceptance:**
- [ ] Unit tests still green
- [ ] Manual (user): in Ableton, notes on the track highlight the right triangle while playing
- [ ] Manual (user): playing a triad highlights it; adding a 4th note clears highlight

### Phase 5 — Chord insertion via drag-and-drop

**Objective:** Click a triangle, drag from the plugin, drop into Ableton piano roll.

**Tasks:**
1. UI controls bar: chord length control (beats: 0.25/0.5/1/2/4/8/16 or slider, default 4), selected chord name display, drag handle area ("Drag chord to DAW →").
2. `MidiExport`: build SMF bytes for the selected triad at chosen length; write temp file on drag start.
3. Drag-out: `Component::startDragging` with the temp file path (JUCE file-drag semantics), drag image = chord name. If external drop does not work in Ableton on Windows (risk!), implement fallback "Save .mid…" button that writes to a user-chosen folder via `FileChooser`.
4. P/L/R neighbor triangles clickable too: clicking a neighbor moves the selection there (composing a progression visually) — selection is what gets exported.

**Acceptance:**
- [ ] Unit tests for export still green (length parameter respected)
- [ ] Manual (user): drag from handle into Ableton arrangement/piano roll creates a MIDI clip with the 3 notes of correct length
- [ ] Fallback Save button writes a .mid that imports into Ableton correctly

### Phase 6 — State, polish, validation

**Objective:** Session recall works; pluginval passes; release build.

**Tasks:**
1. APVTS parameter `chordLengthBeats` (save/restore with the session); editor state (zoom/pan) persisted in `getStateInformation`/`setStateInformation` alongside.
2. Visual polish: dark theme, readable note names, current-chord label, resize handling with proper transform scaling.
3. Run `pluginval` (download release, strictness 5) on the VST3; fix any failures it reports.

**Acceptance:**
- [ ] Reopening a saved Ableton set restores chord length setting
- [ ] pluginval reports no errors at strictness 5 (quote the summary line)
- [ ] Full test suite green; release build artifacts present

### Phase 7 (DEFERRED) — macOS / AU for Logic Pro

Not in scope now. Constraints already respected (JUCE cross-platform drag, no Win32 API in shared code). Requires macOS build machine, signing, auval.

---

## Build & verification commands

```bash
cmake -B build -G "Visual Studio 17 2022"
cmake --build build --config Release            # plugin + standalone
cmake --build build --config Release --target TonnetzTests
build\TonnetzTests_artefacts\Release\TonnetzTests.exe    # or per CMake output path
```

VST3 install location (COPY_PLUGIN_AFTER_BUILD): `C:\Program Files\Common Files\VST3\` (Ableton rescans; or point Ableton's VST3 custom folder at the build artefacts dir to avoid elevation).

## Risks / open items

1. **Drag-out to Ableton (Windows)** — the only genuinely uncertain integration point. Mitigation: JUCE `startDragging` with file path; fallback Save button (Phase 5 task 3). Cthulhu/Scaler prove the approach exists.
2. **VS Build Tools / CMake availability** — being installed via winget (MSVC workload). If install fails, fallback is user-installed "Visual Studio 2022 Build Tools with C++ workload".
3. **Ableton MIDI timing** — instrument processes MIDI in audio callbacks; analysis lag should be imperceptible (single buffer). If Ableton sends MIDI only on playback (not when stopped), editing-in-place highlighting won't update while paused — accepted (live-analysis decision).
4. **pluginval download** — external dependency in Phase 6; skip gracefully if blocked, report to user.
