# Tonnetz Companion — UI Design Spec (A2: Neural DSP × Material)

Source of truth for the visual redesign. Derived from the approved mockup
`sketches/002-neural-material/index.html` (browser-verified). Where the mockup
and this file disagree, this file wins.

All values below are tokens: implement them in ONE header (`src/UiTheme.h`)
as constants — no magic values scattered through paint code.

## Color tokens

| Token | Value | Use |
|---|---|---|
| bg | `0xff0e0f11` | editor background |
| panel | `0xff131417` | title bar, control surfaces |
| surface | `0xff1a1c20` | combo/button fill |
| hover | `0xff22242a` | hover fill (buttons) |
| hairline | `0xff212327` | 1px separators, control borders |
| border | `0xff2a2c31` | hover border, dashed drag border |
| text | `0xffe9eaee` | primary text, node note names (`0xffc9ccd4`) |
| muted | `0xff787d88` | chord labels, units, secondary text |
| faint | `0xff565b65` | micro-labels |
| accent | `0xff7d8bff` | current value text, P/L/R, focus/hover accents |
| majorFill | `0x1f7d8bff` (12%) | up/minor triangles — see triangle mapping below |
| majorStroke | `0xff333a5e` | triangle edges (major) |
| minorFill | `0x06ffffff` (2.5%) | down triangles |
| minorStroke | `0xff24262c` | triangle edges (minor) |
| curMajorFill | `0x667d8bff` (40%) | current chord, major |
| curMajorStroke | `0xff8b98ff` | current chord stroke + glow color |
| curMinorFill | `0x427d8bff` (26%) | current chord, minor |
| curMinorStroke | `0xff6d79e0` | current stroke, minor |
| neighborStroke | `0xff8b98ff` @ 75% | P/L/R neighbour outlines |
| selectedStroke | `0xffffffff` | selected triangle, 2.4px |
| nodeFill / nodeStroke | `0xff16171b` / `0xff2b2e34` | node circles (r=11) |

NOTE: on the current lattice up-triangles are MINOR and down-triangles are
MAJOR — the "major/minor" token names refer to the CHORD, not the direction.
Keep the mapping from `TonnetzGrid` as is (up=minor, down=major).

## Typography (Chakra Petch, OFL — embed in BinaryData)

Download static TTFs (Regular 400, Medium 500, SemiBold 600, Bold 700) from
`https://github.com/google/fonts/tree/main/ofl/chakrapetch` into
`assets/fonts/` (include `OFL.txt`), embed via `juce_add_binary_data`. Fallback
to default JUCE font if the typeface fails to load.

| Role | Size / weight / tracking |
|---|---|
| Wordmark "TONNETZ COMPANION" | 12px, 700 (TONNETZ) + 400 (COMPANION), uppercase, letter-spacing 3.5px |
| Micro-labels (LENGTH, SOUND, EXPORT, FILE, SELECTED, CURRENT) | 9px, 600, uppercase, letter-spacing 1.8px, color faint |
| Status values ("G major") | 16px, 600, letter-spacing 0.6px; unit suffix 11px muted |
| Combo / button text | 13px / 12.5px, 500 |
| Node note names | 10.5px, 600, color `0xffc9ccd4` |
| Chord names in triangles | 9.5px, 500, color muted, letter-spacing 0.8px, **mixed case** ("Am", "F#m" — never uppercase-transformed) |
| P/L/R letters | 11px, 700, accent color, with dark halo (draw text twice: 3px bg-colored stroke behind, via GlyphArrangement) |

Letter-spacing in JUCE: use `juce::GlyphArrangement` with `extraKerningFactor`
(spacing_px / font_height).

## Layout

- Status block: two label/value stacks side by side (gap 56px), padding 22px
  26px 6px. "CURRENT" value is accent-colored with muted "· live" suffix.
- Controls row: groups `LENGTH | SOUND | EXPORT | FILE`, separated by 1px
  hairline vertical dividers; group padding-x 26px, gap between label and
  control 9px; row padding 20px 26px 24px; wrap when narrow (min combo width
  128px).
- Combo: rounded 10px, surface fill, hairline border, chevron right (muted);
  hover = border color `border` + white 5.5% state-layer overlay.
- Drag handle: rounded 10px, 1px DASHED border `border`, two lines
  ("⤳ DRAG" micro / "to DAW"); hover = accent border + text.
- Save button: same box as combo; two lines ("SAVE" micro / ".mid…").
- Grid fills the rest; node circles r=11 (scaled with zoom, as now).
- Current-chord glow: approximate the mockup's drop-shadow by stroking the
  triangle path 3x with the stroke color at low alpha and increasing widths
  (e.g. 8px @ 8%, 5px @ 12%, 2.2px @ 100%) — cheap and aliasing-free.

## State / interaction (unchanged behavior)

- Hover on triangles: brightness lift (~1.5x) — implement as a lighter fill
  variant on hover, repaint on mouse-move enter/leave of triangle id.
- Click triangle = select (white stroke) + preview sound (unchanged).
- Combos, drag-out, save, persistence — behavior unchanged; only visuals.

## Deliverable checklist

- [ ] `src/UiTheme.h` holds every token above (named constants)
- [ ] Chakra Petch embedded + used everywhere (fallback safe)
- [ ] Editor layout matches the mockup (status stacks, grouped controls with
      hairline dividers, wrapped when narrow)
- [ ] Grid visuals per tokens (fills/strokes/halo/glow), hover feedback
- [ ] All existing tests still green; build green
- [ ] Screenshot comparison by the orchestrator against
      `sketches/002-neural-material/index.html`
