# FM-1 chord-directed note sequencer

Revised 29 November 2026. This plan supersedes the earlier chord + harp design. The desktop implementation now follows this design; hardware packaging/measurements and performance persistence remain pending.

## Core behavior

SEQ is a silent chord progression. It never sends note-on events to the synth. Its current chord determines which pitches ARP may play.

ARP contains the original-style FMini-1 note sequencer, adapted to generate pitches from the current chord. Its note count controls pattern length, rather than requiring individual pitches to be entered. The main instrument supplies the sound. Keep live keyboard and generated-note ownership separate so STOP cannot cut a held keyboard note.

Remove chord level, the sounding poly chord part, and the entire custom LFO/GLISS/BISB harp engine. No offset, depth, waveform, fill-period, boundary velocity or separate harp patch controls. FMini-1's normal synth LFO remains part of the instrument.

Confirmed: “number of notes” means ARP pattern length with automatic chord-tone cycling. Individual steps do not require pitch entry or chord-tone-number selection in CHORD mode. A five-event pattern can cycle through a three-note chord, for example C–E–G–C–E; the next loop begins at the first pattern event.

## Buttons and navigation

- SEQ cycles: chord grid → selected-slot options → progression options → chord grid.
- ARP cycles: note sequence → note options → playback options → note sequence.
- Opening either from another page starts at its main view.
- SELECT moves only within the visible view. On the chord grid it selects active slots only, skipping slots beyond length. ALGORITHM edits the highlighted value.
- The selected chord slot stays fixed while browsing its options. The sounding playhead remains independent of edit selection.
- HOME returns to the normal instrument pages; sound and preset controls remain available.
- PLAY starts/stops the shared transport. Chord and ARP clocks share tempo but can have different loop lengths.
- REC has no chord-builder or slot-options function. It only performs native note recording when ARP's ORIGINAL sequence mode is selected and an ARP view is open. It is inactive elsewhere, including normal instrument pages; its LED stays off outside this context. Preserve native record/rest/back/clear behavior in ORIGINAL mode.

## Three SEQ views

| View | Contents | K1 | K2 | K3 | K4 |
|---|---|---|---|---|---|
| 1. Chord grid | Chord names, edit selection, playhead | Degree | Chord size | Beats | Length |
| 2. Slot options | Only the selected slot's values | Inversion | Borrow | CHORD / HOLD / REST | Root latch |
| 3. Progression options | Shared harmony and clock | Key | Major / minor | Tempo | Transpose |

Grid ALGORITHM edits the selected slot's degree. No numbers inside chord slots. Slot options show the edited slot's chord and resolved note names. Root latch arms keyboard capture for that slot; returning it to diatonic resets the captured root. No separate builder page, add/remove workflow, store/cancel mode, or REC shortcut in this version.

Per-slot data: degree, chord size (3–6), beats, inversion, borrow, optional captured-root shift, and CHORD/HOLD/REST. Global data: key, major/natural-minor scale, transpose, tempo and progression length (1–16).

Borrow flips the third, preserving root/fifth/extensions. Inversion changes chord-tone order/register before ARP resolves pitches. Keep this audible in ARP rather than reducing the chord to an unordered pitch-class mask.

Length changes display and apply immediately. If the playhead is outside the new length, start chord slot 1 with a fresh duration on the next audio block; otherwise preserve position and timing. Hidden slots remain stored. Chord edits become active on the next slot entry.

CHORD replaces the active harmony. HOLD retains it. REST releases generated notes and suppresses ARP triggers until the next CHORD. Leading HOLD is silent. These states never sound the chord itself.

## Three ARP views

| View | Contents | K1 | K2 | K3 | K4 |
|---|---|---|---|---|---|
| 1. Note sequence | Native-style sequence grid and playhead | Number of notes | Rate | Gate | Order |
| 2. Note options | Pitch generation, current chord and resolved notes | Number of notes | UP / DOWN / UP-DOWN | LOW note | HIGH note |
| 3. Playback options | Timing and source mode | Rate | Gate | CHORD / ORIGINAL | — |

Duplicate shortcut controls are intentional; avoid adding options just to fill knobs. Use the pinned native sequencer's supported maximum length (currently 64), timing divisions and gate conventions. Show chord-tone positions or resolved pitches on ARP, without presenting them as a second chord progression.

Default CHORD mode automatically fills a pattern of N note events by walking the ordered chord tones. Preserve the inverted chord's bass and register; LOW/HIGH inclusive note limits (default C3–C5) bound a deduplicated pool of chord tones across octaves. Inversion sets its starting position when available; pitches wrap inside the range. UP-DOWN does not repeat its turning endpoints. No random, LFO or glissando modes initially.

Changing harmony re-resolves the next generated note; do not restart the ARP clock or emit the whole chord. Retain ARP position and wrap it into the new pool. If chord and note boundaries coincide, update harmony first. Empty/invalid pools are silent. Clamp output to MIDI bounds without creating duplicate pitches.

ORIGINAL mode ignores chords entirely: pitches are entered with REC and the keyboard, stored as actual notes, and played back unchanged using FMini-1's native sequence behavior under ARP. Chord degree, key/scale, inversion, borrow, root latch and CHORD/HOLD/REST must not alter these recorded pitches or suppress their triggers. The silent chord timeline may continue for display, but must not remap or mute recorded pitches in this mode. STOP and panic release generated notes in both modes. Source-mode changes release the old generated voice before continuing on the next scheduled note; switching out of ORIGINAL disarms recording.

## Implementation order

1. Convert the chord timeline to data-only operation. Remove chord level and generated poly chord voices; keep chord resolving, per-slot options, loop behavior and tests.
2. Replace the custom harp with native sequencer scheduling under ARP. Separate scheduling, chord-tone resolution and note ownership. Use the confirmed pattern-length behavior above.
3. Implement the three SEQ and three ARP views, visible selections, fixed knob labels per view, and restricted REC behavior. Remove obsolete builder and harp controls.
4. Verify pattern lengths, inverted/borrowed chords, chord changes at note boundaries, HOLD/REST, immediate shortening, mode changes, native recording, STOP and held-key ownership.
5. Add versioned performance save/recall and verify device CPU/RAM, timing and flashing separately. Do not assume desktop success proves hardware capacity.

Use fixed-size storage and the audio sample clock, retaining fractional phase. Reuse native behavior where it matches this plan. No allocation or flash writes in audio processing. Do not preserve obsolete controls just because they already exist.

## Acceptance checks

- SEQ produces no synth note events by itself; only ARP or the live keyboard produces sound.
- Number of ARP events and available chord tones are separate quantities.
- Chord edits, inversion and borrow direct ARP pitches without resetting its rhythm.
- The six views clearly separate slot, progression, note and playback options.
- REC is inactive outside ORIGINAL mode in an ARP view.
- Immediate length changes and SELECT's inactive-slot skipping still work.
- STOP leaves no generated gates and preserves held live keys.

Reference implementation: pinned upstream/fmini-1, revision c39e186699a6478502267210579bda81480e3823. Its native sequence grid supports up to 64 recorded notes; SELECT inserts rests/goes back while recording, and REC toggles recording. Earlier design archived in reference/chord-harp-plan-2026-11-27.md.
