# Virtual Cortex Windows builds

Current verified milestone **6.54.0**, code `d8bc560f1c735a6c0b808169bfbfae50270a7303`. See the [verification notes](../validation/GATE-LAYOUT-6.54.md) and [Windows CI and downloads](https://github.com/mikey423a/VirtualCortex/actions/runs/44722912165).

The existing workflow builds standalone EXE/VST3 with MSVC on Windows Server 2022, JUCE 8.0.10 and ASIO enabled. Regression tests, pluginval strictness 5, standalone startup, installation and uninstallation passed. Anubis hardware and Windows 11 interactive testing remain user-side. The installer is unsigned.

Current fullscreen uses the full display width at 2560x1440; controls preserve rounded-square blocks and circular knobs. F11 toggles standalone fullscreen and Esc restores windowed mode. See current routing notes for limitations. The historical notes below describe earlier versions and do not supersede the current status.

## Chordal Resonator (6.56 candidate)

The Voicing page now offers three editable chord shapes, transpose and optional MIDI chord following on channel 1. See [controls and recorded-guitar regression results](../validation/CHORDAL-VOICING-6.56.md).

Pick or sustain notes to excite six tunable voices in String, Tube or Bar mode. See [voicing suggestions and validation](../validation/CHORDAL-RESONATOR-6.56.md).

## Spectral Glitch (6.56 candidate)

Stutter a selected band of the guitar signal with **Spectral Glitch**. See [controls and local measurements](../validation/SPECTRAL-GLITCH-6.56.md).

## Sympathetic Strings (6.56 candidate)

Choose **Sympathetic Strings** in the playable catalog for six resonances tuned to a major or minor chord. See [controls and local validation](../validation/SYMPATHETIC-STRINGS-6.56.md).

## Shred Lead factory rig (6.56 candidate)

Choose **Shred Lead** from the preset dropdown to load Tight High Gain, Cabinet, Low/High Cut, Grid Stereo Delay and Stereo Plate Reverb in series. Save your current rig before switching. Use a bridge humbucker as a starting point. Lower Gain and raise Tight if the bottom strings get loose, or lower Tight and raise Gain slightly for a lower-output pickup. The Cabinet works with its built-in filter and can also load your own IR.

See [Shred Lead verification](../validation/SHRED-LEAD-6.56.md).

## New grid devices (6.56 candidate)

Find both blocks under **Catalog → Playable Only**. Put Auto Swell before delay and reverb for pad-like volume swells. Place Octave Fuzz ahead of the amp and turn up Octave Blend for upper-octave overtones on single notes. See the [controls and verification notes](../validation/SWELL-AND-FUZZ-6.56.md).

**Stereo ADT** adds a short, drifting double after the cabinet. **High Band Tamer** softens bright peaks when the upper band exceeds its threshold. Both are available in the grid. See the [controls and verification notes](../validation/ADT-AND-HIGH-BAND-6.56.md).

**Glitch Repeat** slices the previous step into tempo-synced stutters, gated chops or alternating forward and reverse bursts. **Feedback Overtone** adds a gradually rising harmonic to held single notes. See the [controls and verification notes](../validation/GLITCH-AND-OVERTONE-6.56.md).

## Advanced effects in the offline WAV renderer (6.55 candidate)

Use the exact grid device name in quotes. The optional `advanced` line sets a control by ID in native units. Switches take `0` or `1`. The renderer uses the effect defaults for omitted controls.

Add a `tempo 150` line to supply one BPM for all synced effects in that render. The supported range is 20–300 BPM, including fractional values. Without this line, synced effects use their per-slot fallback BPM. Effects with Sync off retain their manual timing.

```text
lane 0 on
slot 0 0 "Polyphonic Pitch Shift" on
advanced 0 0 ppTranspose -2
advanced 0 0 ppShortDelay 1
```

Save the example as `grid.txt` and run `virtualcortex_render input.wav output.wav --grid grid.txt`. Use the `advancedDefinitions` table in [AdvancedGridParameters.h](Source/DSP/AdvancedGridParameters.h) for device names, control IDs, ranges and defaults. This is a source candidate feature. See the [verification notes](../validation/EFFECTS-FOLLOWUP-6.55.md).

### Offline routing

Add `routing parallel`, `routing series`, `routing dual-mono` or `routing custom`. Files without a routing command use Parallel. The renderer uses the same routing engine as the app.

Custom routing starts with each enabled row taking the main input and sending to the output mixer. This example sends the first row's Tape Echo into Reverse Delay on the second row, with only the second row audible at the output:

```text
routing custom
lane 0 on
lane 1 on
slot 0 0 "Tape Echo" on
slot 1 1 "Reverse Delay" on
route 0 output off
route 1 input off
route 1 from 0 1
route 1 entry 1
```

Rows use indices 0–3. `from SOURCE TAP` accepts an earlier source row and a tap from 0 (before slot A) through 8 (after slot H). `entry` selects a slot from 0 (A) through 7 (H). Custom row options also include `input`, `output` and `invert` with `on/off` values, `channel stereo|left|right|mono`, `gain` in dB from −60 to +12, and `balance` from −1 (left) to +1 (right). `route-average off` sums inputs and outputs. The default averages multiple signals.

## 6.12.0 display and fullscreen update

The standalone app has a FULL SCREEN button in the header. F11 toggles fullscreen; Esc exits it. The previous window bounds are restored on exit. Fullscreen controls are limited to the standalone application so a VST3 cannot take over a DAW window.

Window resizing now allows up to 7680 × 4320 instead of the previous 1776 × 1296 cap. The editor scales proportionally and centers its existing layout, preserving circular knobs and rounded-square grid blocks. On a widescreen display, black side margins preserve the original proportions. Four parallel rows remain visible, and bottom editors start hidden. Native UI checks cover 2560 × 1440 and 1707 × 960 logical pixels (approximately a 1440p monitor at 150% Windows scaling), plus repeated fullscreen entry/exit and bounds restoration. Actual mixed-DPI monitor transitions and Anubis hardware operation still require user testing.


## 6.13 catalog browser

CATALOG opens the full reference inventory from the official device-list snapshot retrieved November 2, 2026: 689 rows across 23 source sections, comprising 632 released-list rows and 57 announced rows. Each plugin-specific duplicate remains a separate entry, identified by its required plugin. Search covers the device name, based-on gear, previous names, category, section and required plugin. Section and availability filters can be combined.

All 689 official entries are explicitly reference-only: no Neural DSP DSP algorithm, model weight, factory capture or cabinet IR is included. Their insertion action is disabled. These are device-list rows, not a count of individual capture variations or playable Virtual Cortex models.

A separate group contains the 23 actual Virtual Cortex originals (21 Grid types plus two stereo post-chain processors). Only these can add a block or open the corresponding post-chain controls. Original processors are not certified matches for the referenced devices. Opening and searching the inventory does not change audio or presets; adding an original requires an explicit action. The existing directory, presets, four-row GUI, fullscreen controls and DSP are retained.

The factual source snapshot is in data/device-catalog.json. The update/import and deterministic header-generation scripts are in tools. The snapshot date is displayed in the panel; there is no automatic network lookup inside the app.
