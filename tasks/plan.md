# FM-1 chord-directed note sequencer

Revised 29 November 2026. This plan supersedes the earlier chord + harp design. The original desktop redesign is implemented; performance persistence and hardware packaging are now implemented and installed (30 November 2026). Physical worst-case timing and power-switch verification remain open. The next phase below adds a shared mono synth and four simple drum lanes.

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

---

## Next phase: simple four-lane drum machine alongside FMini-1

Revised 30 November 2026 following the user's simplification. Implemented 2 December 2026; the design below records the agreed scope. Native/WASM tests, browser checks and static hardware checks pass; physical timing/audition remain open. Retain the FMini-1 instrument and current silent chord/ARP sequencer; add just **kick, snare, one tom and shaker**. The earlier six-lane suggestion is superseded: hats and crash are outside this version. Work items D1–D8 are in [todo.md](todo.md).

### Scope and working defaults

- Four lanes, one per sound. Each lane has **16 on/off slots**, shown together on one screen. “Slots” is interpreted as step positions, not saved pattern banks.
- One shared tempo, PLAY/STOP and loop origin with the synth/arp. Drum steps are sixteenth notes: a 16-slot drum loop is one bar. Chord and arp lengths remain independent; drums never reset on chord changes.
- Each lane has its own level, tuning and decay. Select one Hortator-derived voice per sound; no model selector or effect pages in this version.
- Select a lane, select a slot, turn the hit on/off. Randomise the selected lane's hit positions with one action. Keep the other lanes and all sound parameters unchanged.
- Mono FMini-1 is retained from the preceding discussion: live keys and arp share one sounding synth note. All four drums can sound at the same time as it.
- Chords, arp and recorded ORIGINAL notes remain stored. Drum slots and sound settings join the existing autosave; boot restores everything with playback stopped.
- Proposed defaults to review in the first browser prototype: 16 slots, sixteenth-note rate, randomisation gesture/density and mono note priority. No extra feature should be added to fill unused controls.

### A deliberately small control surface

One DRUMS page, with four labeled rows of 16 cells and a clear selected lane/slot. Orange marks playback; the selected slot has a separate edit highlight. Show the selected lane's level/tune/decay and the existing SAVED/UNSAVED status.

| Control in DRUMS | Proposed action |
|---|---|
| Hold HOME ~400 ms | Open DRUMS; repeat hold restores the previous synth/chord/arp view. A hold must not also execute a short HOME action. |
| ALGORITHM | Select KICK / SNARE / TOM / SHAKER. |
| SELECT | Select slot 1–16, wrapping within the selected lane. |
| K1 | Selected slot OFF / ON. |
| K2 | Selected lane LEVEL. |
| K3 | Selected lane TUNE. |
| K4 | Selected lane DECAY. |
| REC tap | Randomise the selected lane's 16 hit slots. |
| PLAY | Start/stop the shared transport, just as elsewhere. |
| HOME / ARP / short SEQ | Return to normal sound controls / arp / chord pages; drums continue running. |

The sixteen white keys may mirror slot toggles in this page if the prototype confirms the mapping is clear. They must not also play synth notes or record an ORIGINAL take while editing drums. Outside DRUMS, keyboard and REC retain their existing meaning. Entering DRUMS disarms ORIGINAL recording. REC on this page never records or clears an ORIGINAL take. No separate drum record mode, mixer view, step banks, velocity editor or solo workflow is required.

The [proposed screenshots and switching outline](../docs/proposals/drums/README.md) illustrate this layout. A mode change only changes the editor/key routing: preserve both clocks, all sound settings and each mode’s selected lane/slot or control. HOME explicitly chooses the synth sound page, ARP its first view, and a short SEQ press from drums the chord grid.

The control proposal is not final hardware behavior until checked in D5. Preserve the existing short-tap behavior by distinguishing tap from hold explicitly; do not add a delayed second action or allow an editor gesture to leak into a performance page.

### Slot editing and randomisation

Store four 16-bit hit masks: only eight bytes for the whole pattern. Add small bounded per-lane sound controls and independent runtime DSP state. The visible slot model and stored mask must be the same data, not parallel copies that can diverge.

Randomisation changes only the selected lane's on/off mask. Use a small seeded PRNG so behavior is reproducible in tests; seed once for normal use, never allocate or call an OS randomness service from audio. Start with approximately 25% fill per slot, with an empty result replaced by one hit so the action is audible. This is a proposed simple default, not a promise of stylistically intelligent beats. Do not force kick/snare musical positions or implement Euclidean patterns, probability playback or fills.

A randomisation action applies once per physical press, immediately updates the visible pattern and marks it UNSAVED. Publish the new mask atomically at the next audio-block boundary. Changes affect future slot triggers; neither editing nor randomising resets transport or retriggers the slot already sounding. A stopped edit is heard on the next PLAY. Provide a documented way to silence a lane with LEVEL 0; no additional mute UI is needed for V1.

### Sound implementation and resource gate

Use a minimal adapter around selected Hortator code, not a second running firmware and not its full eight-track state. Exact kick/snare/tom models and the shaker source must be chosen and pinned in D1. Preserve source notices and compare the selected voices against renders of that pinned version at matching parameters.

Hortator documents synthesized drum models and a PERC sample set containing a shaker. Do not assume the shaker is available as a standalone synthesized model. Prefer a suitable actual Hortator voice; if a sample is needed, establish its provenance/terms and flash placement before adopting it. Avoid importing the whole sample bank/player for one shaker. The output must sound like the selected source, rather than silently substituting a generic FM patch.

Target exactly one voice per drum lane, plus one shared mono synth voice. Each lane can retrigger itself with a bounded anti-click transition. Hits on one lane never steal another lane's voice. All four lanes can coincide with a synth attack. Drums are independent of chord key/transpose; use lane tuning instead. Start with dry drums mixed alongside the existing synth output and a bounded master/output path. Test existing synth effects with drums; do not add drum effects, sidechain compression or per-lane filters in this version.

Current measured build evidence (`DEVELOPMENT.md`): image 428292 B; normal RAM 68888 / 73728 B (4840 B headroom); pool 351800 / 368640 B (16840 B headroom). These are separate memory budgets. Native `core.h` allocates 12 voice slots per native part across four parts; Omni currently separates live and generated playback between `trk[0]` and `trk[2]`. MONO mode alone does not reclaim that allocation or ensure only one synth note across both sources.

First reduce actual voice/state allocations and audit all voice-index, unison, release-tail and preset paths. Keep existing native track indices/formats initially; use a separate compact drum state, not four extra native synth tracks. Report bytes actually reclaimed. Do not assume all pool memory is available to normal data or that compile-time voice reduction automatically makes the project fit.

Keep the hardware build's existing image/RAM/pool/DSP caps unchanged. Measure real audio deadlines on hardware with all four drums, the busiest permitted mono patch/effects, maximum tempo and simultaneous USB/MIDI/UI activity. Target at least 20% deadline margin and no underruns; static instruction-cost checks are complementary regression evidence. If this fails, record the result and review sound/allocation choices before proceeding. Do not silently drop a lane, shorten a selected sound or disable a check.

### Mono synth ownership

Proposed default: held live keys/MIDI override the arp; among held keys the last played wins. Arp timing continues while overridden, and the next scheduled arp note resumes after the last live key releases. STOP removes arp ownership while preserving a held live key. A stale note-off must not cut another source's same-pitch note. No extra sustained synth voice may hide in release tails.

Retain every pitch in existing ORIGINAL recordings on disk. For an older event with multiple pitches, choose one deterministically at playback (proposal: highest pitch). Do not rewrite the recording as a mono take. Review priority and retrigger/legato behavior in D2, with targeted tests, before shrinking allocations.

### Timing and persistence

One sample-clock timeline feeds chord, arp and drum event boundaries. Drum step 1 starts with PLAY; STOP clears drum gates/voices safely while preserving live synth ownership. Page changes and chord transitions never stop/rephase drums. Prevent cumulative drift and double hits at wrap/tempo boundaries. Keep event publication bounded and audio-safe, with USB and panel scanning available.

Extend `omni_store.h` to a bounded performance V2, reusing the dedicated A/B sectors (`0xBA000` / `0xBB000` on FM-1). Preserve the existing CRC/header-last commit semantics. The current V1 record is 872 bytes; add a byte-budget table for four masks and sound controls before choosing V2 layout. Remain below the 3840-byte object payload cap. Do not import Hortator's flash map.

A V1 record loads its original chords/arp/take unchanged, defaults all four drum lanes to empty masks and uses safe default sounds. Boot is stopped, never armed for recording. Save patterns and lane level/tune/decay; selected edit slot, held keys and sounding voices are transient. Drum playback and audible tails join the stopped/quiet save gate. Maintain immediate UNSAVED feedback, retry after write failure, full validation before restore and torn-write fallback. Document downgrade limitations and back up the existing performance before the first physical migration.

### Small implementation slices

| ID | Deliverable | Dependencies |
|---|---|---|
| D1 | Pin sound sources and measure current RAM/CPU; select four voices | None |
| D2 | Shared mono synth with real allocation savings and ownership tests | D1 |
| D3 | Kick plays its 16-slot mask alongside mono synth on shared transport | D2 |
| D4 | Add snare, tom and shaker; prove simultaneous playback fits | D3 |
| D5 | One four-row drum editor with lane/slot selection and fixed controls | D4 |
| D6 | Randomise the selected lane, with deterministic tests and safe publication | D5 |
| D7 | V2 performance save/restore, V1 migration and power-cycle tests | D6 |
| D8 | Hardware stress/audition, current screenshots and release package | D7 |

Checkpoint after D2: demonstrate measured allocation savings and one sounding synth note. After D4: four audible drums plus synth pass dry-mix capacity checks. After D6: prototype the complete simple workflow before changing the saved format. After D8: all behavior, persistence and measured hardware gates pass. This planning request does not start implementation or authorise a device flash.

### Success criteria

- Four rows: KICK, SNARE, TOM, SHAKER; 16 editable slots each.
- Lane and slot selection are unambiguous; editing one slot never changes another lane.
- Randomise changes only the chosen lane's slots, keeps its sound settings, and does not reset timing.
- All four sounds play alongside one mono FMini-1 voice; chords/arp and the original sound controls remain usable.
- Pattern, sound and existing chord/arp data survive power cycles; transport boots stopped.
- Existing tests pass; new mono/drum/randomisation/migration tests run through the normal build entry point.
- Hardware resource checks remain intact and measured worst-case audio is reliable. Current screenshots document the single drum page.

### Commands and likely files

Run from repository root:

```sh
source tools/dev-env.sh
python desktop/build.py --test-only
python desktop/build.py
node desktop/tests/persistence.mjs
python desktop/build.py --hardware
.tools/venv/bin/python tools/capture-screenshots.py
```

Add focused tests to `desktop/tests/` and wire them into `desktop/build.py` as each slice lands. Keep upstream checkouts unmodified; stage integration through the build script. Likely additions: `desktop/omni_mono.h`, `omni_drums.h`, `omni_drum_ui.h` (names provisional), minimal pinned drum model sources, and mono/drum host/WASM tests. Existing touchpoints: `omni_audio.h`, `omni_preview.h`, `omni_store.h`, build integration and docs. Do not increase native `NTRK` to create drum lanes.

### Sources and exclusions

Source evidence: current `core.h`, `voice.c`, `eng_fmini.c`, `desktop/omni_audio.h`, `omni_store.h` and `DEVELOPMENT.md`. The saved code graph predates the current implementation; direct source inspection takes precedence.

Primary external references checked for this plan:

- [Hortator source](https://github.com/DeadActive/hortator): select and pin actual voice implementations during D1.
- [Hortator sample documentation](https://github.com/DeadActive/hortator#samples-slot-start-end): documents its PERC shaker; sample use remains a source-selection decision.
- [Hortator licensing inventory](https://github.com/DeadActive/hortator/blob/main/LICENSING.md): distinguishes code/model ports from assets. Verify each selected item at the pinned revision and retain its notices/provenance.

Defer hats, crash, extra toms, sample upload, model banks, step velocity/accent, variable pattern length/rate, swing, mute/solo pages, drum live recording, undo history, probability/ratchets, Grids, motion/locks, drum effects, sidechain compression, MIDI clock, Bluetooth and named project slots. These are not requirements for this simple four-lane version.
