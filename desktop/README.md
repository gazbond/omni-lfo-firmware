# FMini-1 chord-directed desktop sequencer

Runs the actual FMini-1 synth, native sequencer scheduler and native step-recording helpers in WebAssembly. SEQ supplies silent harmony; ARP generates synth notes, alongside four independent drum lanes. There is no chord level, sounding chord part, custom LFO arp, glissando engine or separate chord-builder page.

```sh
zsh tools/run-desktop.sh
```

Open http://127.0.0.1:8790/ and click to enable audio. Allow the initial splash to finish, then open SEQ or ARP. Tap HOME for the normal sound pages; hold HOME for 400 ms to toggle the drum editor. PLAY starts/stops the chord timeline, arp and drums together; changing pages does not stop playback.

[Current firmware screenshots](../docs/screenshots/README.md) cover the six chord/arp views, drum editor, slot transition choices and loop settings.

## Controls

Each button cycles its own three views. Opening from another page starts at view 1. SELECT chooses the edit slot in all three SEQ views. On the chord grid it moves through active slots, then START and LENGTH, then wraps. ALGORITHM edits the focused loop setting. K1–K4 edit their displayed SEQ options; ALGORITHM edits ROOT on Slot Options, Degree or the focused loop setting on the chord grid, and Key on Progression. On ARP’s Note Sequence view, SELECT chooses a step within the active length and ALGORITHM sets OFF / ON / HOLD. On the other ARP views, SELECT focuses a control and ALGORITHM edits it. Knobs do not move selection.

| SEQ view | K1 | K2 | K3 | K4 |
|---|---|---|---|---|
| Chord grid | Degree | Size: DYAD / TRIAD / 7TH / 9TH / 11TH / 13TH | OMIT: OFF / 3RD / 5TH / BOTH | Beats |
| Slot options | Inversion | Borrow | CHORD / REST / HOLD | ARP: ADAPT / RESET / CONTINUE |
| Progression | Key | Major / natural minor | Tempo | Transpose |

Across all SEQ views, SELECT chooses the chord slot to edit. The selected slot has a solid cream fill with dark text. The grid footer shows the navigation order; START and LENGTH use outlined boxes, with orange indicating focus. Slot Options and Progression retain a compact EDIT SLOT current / length footer. Orange indicates playback; when playback and selection coincide, the cream slot has an orange border. The grid selects active slots only. Each slot stores its own degree, size, omission, beats, inversion, borrow, mode and root shift and ARP chord-change behavior. Chord names have no slot numbers. Inversion moves the lowest pitch above the highest in whole octaves. Borrow flips the third while retaining fifth/extensions. OMIT removes the third, fifth, or both before inversion, including their altered forms; the root remains. Dyad is root plus third. Chord symbols identify the base harmony; the OMIT value and resolved note list show its voicing. The note sequence uses these resolved pitches, preserving inversion register.

On slot options, turn ALGORITHM right to arm root capture; play a key. Turning left restores the diatonic root. Notes still audition the main instrument. Key/transpose changes also move latched roots.

START and LENGTH share a row below the knobs; SELECT focuses either and ALGORITHM edits it. Start is the first playing slot, and Length counts the remaining playing slots. Raising Start trims the front while preserving the final slot; lowering it restores earlier slots. Start stops at the final slot, retaining at least one chord. Earlier chords remain visible in grey and never play. Length edits set the final slot, bounded by slot 16. Changes display and apply immediately. If the playhead is outside the new region, the next audio block restarts at Start with a fresh duration; otherwise timing is retained. Hidden slots remain stored. Slot edits become active on the next entry. HOLD retains harmony; REST silences CHORD-mode notes; leading HOLD is silent. Chords themselves never produce synth note events.

| ARP view | K1 | K2 | K3 | K4 |
|---|---|---|---|---|
| Note sequence | Note count, 1–64 | Rate | Gate | Order |
| Note options | Note count | Order | LOW note | HIGH note |
| Playback options | Rate | Gate | CHORD / ORIGINAL | LOOP: RESET / CONTINUE |

In **CHORD** mode, a five-event pattern over C major with LOW/HIGH set to C3–G3 is C–E–G–C–E, then repeats from its first event with LOOP set to RESET (the default). LOOP CONTINUE carries the pitch walk across pattern wraps: C–E–G–C–E, then G–C–E–G–C. UP, DOWN and UP-DOWN walk the ordered chord tones; UP-DOWN avoids duplicate turning endpoints. LOW/HIGH are inclusive MIDI note limits (default C3–C5). The active chord pitch classes fill that range without duplicates. Inversion sets the starting position at its resolved bass when available, otherwise at a matching bass pitch class or the lowest available tone. Notes wrap within the range. An empty pool is silent. Each chord slot has an ARP setting in SEQ’s Slot Options view: **ADAPT** (default) keeps the note-clock position and maps subsequent notes to the new chord/key; **RESET** immediately restarts at the first event on slot entry, using the new harmony; **CONTINUE** keeps the clock position and previously captured chord pitches. This also applies when a one-slot chord timeline loops. HOLD keeps the captured harmony and never resets; REST silences CHORD playback while retaining captured pitches for a subsequent CONTINUE slot. Starting transport always captures the starting harmony and resets the note sequence. Slot edits take effect on entry. A chord boundary is processed before a coincident note boundary.

ADAPT is the default and applies when entering that slot, using the next scheduled note; selecting it does not immediately retrigger a note. With the default 16 sixteenth-notes and four-beat chords, chord changes coincide with pattern wraps, so ADAPT and RESET can sound the same. To hear the difference, use five quarter-note events and one-beat chord slots: on C → G, ADAPT plays B3 as event 2, RESET starts G3 as event 1, and CONTINUE plays the old C chord’s E3 as event 2 (LOW/HIGH C3–C5). ORIGINAL mode plays recorded pitches literally and ignores the slot setting.

In **ORIGINAL** mode, recorded pitches play literally, independent of chord key, borrow, inversion, HOLD, REST or the slot’s ARP setting. CHORD-mode order/range/loop controls are inactive and labelled accordingly. The recorded sequence and generated pattern keep separate lengths; switching sources preserves their data. Mode changes release the old generated voice and retain note-clock position; the next note uses the new source.

## Mono synth and drums

One synth note sounds at a time across live keyboard/MIDI and arp. Held live keys override arp, with last-played priority. The arp clock continues while overridden; its next scheduled event resumes after the final live key is released. STOP preserves a held live key. Older multi-note ORIGINAL events play their highest pitch; all recorded pitches remain stored. Poly/unison allocation is disabled. A 32-sample scalar ramp smooths ownership changes without an extra synth voice. A global balance controls the complete synth bus (including effects/tails) against the dry drums. At centre, synth gain is 0.5 and drum gain is 3.0 before individual lane levels, a further +9.5 dB over the previous balance implementation. Balance changes slew over at most 128 samples.

Hold **HOME** for 400 ms to open DRUMS; hold it again to restore the previous synth/chord/arp view. A tap returns to the synth sound page. SEQ or ARP opens its normal first view. Navigation never resets playback.

The drum page has KICK, SNARE, TOM and SHAKER rows, each with 16 sixteenth-note slots. All lanes share tempo and transport, independent of chord/key/arp length. Patterns start empty on a new performance or a migrated V1 save.

| Control in DRUMS | Action |
|---|---|
| ALGORITHM | Select lane |
| SELECT | Select slot 1–16 |
| PRESET MIX | Global synth/drums balance: left synth, right drums; centre S50 / D50; 32 clicks end to end. Saved with the performance |
| K1 SLOT | Turn selected slot OFF / ON |
| K2 LEVEL | Selected lane level; 0 silences it |
| K3 TUNE | Selected lane tuning, −24 to +24 semitones |
| K4 DECAY | Selected lane decay |
| Sixteen white keys | Toggle that slot in the selected lane |
| REC tap | Randomise the selected lane's slots, leaving other lanes and sound settings intact |
| PLAY | Start/stop both synth/arp and drums |

Randomisation uses approximately 25% fill and ensures a nonempty changed pattern, once per press. It affects future triggers without resetting the clock. Entering DRUMS disarms ORIGINAL recording; its keys and REC cannot alter the take. Slot LEDs show the selected lane's hit pattern. A cream cell is the edit cursor; red means hit, dark means rest, and orange marks the playback column.

Sounds use the pinned Hortator K909 kick, S808 snare and TOM trigger/render code, plus the CC0 shaker source used by its PERC kit. Four compact drum voices can overlap the mono synth; retriggers have a short declick ramp. Drums mix dry through the shared master, with independent level/tune/decay. See [source and sample provenance](vendor/hortator/SOURCES.md).

## REC in ORIGINAL mode

Synth recording is active only while an ARP view is open and SOURCE is ORIGINAL:

- Tap REC to arm recording. The first played note starts a fresh take, using the native FMini-1 recorder; keyboard and MIDI pitches are supported.
- SELECT right inserts rests; SELECT left goes back and deletes that slot.
- Tap REC again to finish; recording also ends automatically at 64 slots.
- Hold REC for 700 ms to clear, using the native clear behavior.
- Leaving ARP or changing source disarms recording. REC in DRUMS randomises the selected lane; elsewhere it has no action.

The generated arp lights the keyboard LEDs while its notes are gated, in CHORD and ORIGINAL modes. In-range pitches light their exact key; pitches outside the current keyboard range light one octave-equivalent key. Gate-off and STOP clear the generated highlights, preserving held/live-note lights.

Native gate fractions and rhythmic divisions are retained. Every straight rate now has an adjacent T (triplet) option: 1/32, 1/16, 1/8, 1/4, 1/2, 1/1, 2BAR and 4BAR. Triplets last two-thirds of the corresponding straight interval; the native scheduler supports the four additional divisions through the staging integration. Main patch, envelopes, filters, effects and modulation feed the generated part. Live and generated notes retain independent ownership while sharing one sounding voice; STOP cannot cut a same-pitch live key.

## Build and verification

```sh
source tools/dev-env.sh
python desktop/build.py
python desktop/build.py --test-only
node desktop/tests/smoke.mjs
```

The pinned upstream checkout is unchanged. `build.py` copies it into `.tools/desktop-source/`, installs our headers and integrates them into the staged source. `omni_sequence.h` holds silent harmony and sample-clock progression; `omni_notes.h` resolves note pools; `omni_audio.h` feeds those pitches or native recorded steps to FMini-1's `seq_tick`; `omni_store.h` stores a versioned performance in its own A/B flash record; `omni_preview.h` and `omni_drum_ui.h` own the pages and input routing; `omni_mono.h` arbitrates synth ownership; `omni_drums.h` owns drum timing/rendering. A separate internal track renders generated notes while the main track handles live keys and recorded-step storage. The old generated chord track remains unused.

Tests cover resolver/inversion/borrow, immediate length changes, HOLD/REST, long-run chord phase, five-event pitch cycling, note-limit/order rules, chord/arp/drum navigation, hold-HOME tap isolation, mono priority, four simultaneous drum voices, randomisation and ARP loop/reset/continue/adapt behavior, native recording/rest/back/clear, source-mode independence, main patch following and STOP/live-key ownership. Storage tests cover full performance round trips, bounded decoding, unchanged-state write avoidance, deferred saves, failed-write retry and interrupted-write recovery. Fresh WASM instances simulate power cycles with only NOR contents retained. WASM tests measure real audio, not a UI-only model. Host tests also generate C-rendered screenshots under `.tools/preview-tests/`. On 29 November 2026, browser checks verified six-view cycling, PLAY and two-note ORIGINAL keyboard recording; no console errors/warnings were observed.

Chord progressions (including hidden slots), key/scale/tempo/transpose, ARP source/length/rate/gate/order/range/loop settings, per-slot transition behavior, all four drum patterns and lane controls, CHORD step ON/OFF/HOLD states, and the ORIGINAL recorded take now autosave as one performance. Stop playback and release keys; after about two seconds quiet, the status changes from UNSAVED to SAVED. Long release tails delay saving until voices finish. Wait for SAVED before switching off. Recording and playback defer flash writes. Power-on restores the last saved performance with transport stopped. A SAVE ERROR leaves edits pending and retries after five seconds. Empty, corrupt or unsupported records leave the current defaults intact; interrupted writes retain the previous valid copy. The browser uses its own preview storage key. Chord boundaries quantize to 32-sample blocks while retaining fractional beat phase; ARP uses the native sequencer with fractional elapsed-time correction, so integer sample rounding cannot make it drift against the drums. Tempo edits apply immediately to harmony, arp and drums; rate changes preserve arp step phase. An FM-1 hardware package is available through `python desktop/build.py --hardware`; build checks and installation instructions are in [DEVELOPMENT.md](../DEVELOPMENT.md#hardware-build-and-installation). Physical performance measurements and multiple named performance slots remain pending. USB MIDI clock and note output are described below.

GPL-3.0-only. FMini-1 v2.6.7 and upstream attribution remain visible.

LOW cannot be raised above HIGH; HIGH cannot be lowered below LOW. Both limits support MIDI 0–127 and display note names/octaves. ORIGINAL recording and playback ignore these limits.

On ARP’s main view, SELECT wraps through steps within the selected length. ALGORITHM sets the selected step to OFF, ON or HOLD (sustain the previous note without retriggering). A cream border marks the edit step; a dash marks HOLD. K1–K4 retain length/rate/gate/order. CHORD and ORIGINAL retain independent step states; turning an ORIGINAL step off preserves its recorded pitch for re-enabling. During ORIGINAL recording, SELECT retains native rest/back behavior. Other ARP views retain SELECT control focus.

The first audio-enabling click transfers the running silent core into the AudioWorklet, including its memory, queued inputs and input debounce time. It does not boot the instrument again, so the first SEQ/ARP press survives and the splash is not repeated. `desktop/tests/handoff.mjs` checks state/clock/transport preservation and the first SEQ press using the generated worklet.

Performance storage format V4 is 957 bytes (V3: 893; V2: 892; V1: 872), with explicit little-endian fields, a version/length header and full validation before restore. It uses the native CRC-protected A/B object store under appended object ID 23, at FM-1 sectors `0xBA000` / `0xBB000` (SMK-37: `0xB1000` / `0xB2000`); native settings, presets and project locations are unchanged. The record contains configuration, recorded steps, CHORD step states and four compact drum lanes, not transport state. V1 migrates with empty drum lanes; V1/V2 use centre balance, and V3 retains its balance. All older records initialise CHORD steps ON. Older firmware cannot read V4; repeated V4 saves eventually replace both older copies.

The hardware build runs the unchanged upstream DSP budget and a supplemental `desktop/tests/drum_budget.py` guard for the new outlined drum work (required symbols, loop cost, instruction and call counts, and callee targets). These static estimates do not prove real device deadline margin. Physical worst-case timing, analog audition and power-switch checks remain pending.

Performance format V4 adds 64 CHORD step states (957 bytes total). V1–V3 migrate with all CHORD steps ON; original recorded pitches, drums and existing balance are preserved. Older firmware cannot read V4 saves.

`node desktop/tests/mix-levels.mjs` reports a repeatable stereo RMS/peak sweep of all 200 presets and the individual drum lanes at centre mix. These are test-fixture output measurements, not perceived-loudness ratings.

Hardware builds retain the GPIO input scan as a separate function to avoid unstable register allocation inside USB/timer polling. The original native DSP budgets remain unchanged; `tests/input_budget.py` additionally counts the scan and timer together against the original timer budget, so outlining cannot hide scan work.

The synth dry signal remains present when REVERB, DELAY, CHORUS and DRIVE are all zero. These controls do not form a dry/wet crossfade. Tests render both live and generated dry notes with the four FX controls down. In A-SYNC delay mode, TAP converts the tapped interval into a fitting note division. If a tempo decrease makes the selected division exceed the delay buffer, the panel selects the next shorter fitting division and shows that new value; it no longer leaves the delay silent.


## Ableton over USB MIDI

Connect the FM-1 with a USB data cable. In Live's Settings → Link, Tempo & MIDI, enable **Sync** for the FM-1 **output** and **Track** for its **input**. Leave input Sync off: Live controls tempo and transport. Create MIDI tracks receiving the FM-1 on channel 1 for the arp, channel 2 for block chords, and channel 10 for drums; arm them to record or monitor them through Live instruments. Do not route their MIDI back to the FM-1.

USB Start automatically selects USB clock. Start and Continue restart the Omni pattern from its beginning; Song Position Pointer/arrangement seeking is not implemented. Stop silences generated notes. A clock gap over 500 ms also stops playback, without falling back to internal tempo. Chords, arp and drums use the incoming clock's shared musical phase, including tempo changes. The inherited external tempo estimator supports 40–240 BPM; standalone tempo retains its existing range. To return to standalone playback, select GLO → MIDI SETTINGS → MIDI CLOCK → OFF.

Arp note-ons, velocities, gates, rests and ties follow the actual CHORD or ORIGINAL sequence on **channel 1**. Block chords emit on **channel 2** at velocity 100 for each chord slot, using its size, Omit, Borrow, root and inversion. They sustain for the slot duration; HOLD sustains the preceding chord, REST releases it, and Stop/clock loss releases every chord note. These notes go directly to USB MIDI and never trigger the internal synth. Add a Live track receiving channel 2 for an external chord instrument. Drums use **channel 10**, velocity 110, with a 10 ms MIDI gate:

| Lane | MIDI note | General MIDI name |
| --- | --- | --- |
| Kick | 36 | Bass Drum 1 |
| Snare | 38 | Acoustic Snare |
| Tom | 45 | Low Tom |
| Shaker | 82 | Shaker (GM2; map this pad manually if needed) |

USB note output also works during standalone sequencing. A congested USB output drops new note-ons and retries pending note-offs when space returns. Live keyboard MIDI keeps the upstream behavior. USB audio recording is independent of this feature.

`desktop/tests/midi_sync_test.c` exercises incoming packets through the USB endpoint parser, native event loop and interleaved panel loop and inspects outgoing USB packets, including channels, drum mapping, paired note-offs, 90 seconds of shared timing across tempo changes, Stop/restart, clock loss, hidden-track isolation and a full output queue. Physical Ableton/device timing still requires a hands-on check.

## Chord loop and omission update

Performance V5 stores START and each slot’s OMIT choice (974 bytes). V1–V4 migrate with Start 1 and omission OFF. Older firmware cannot read V5 saves. Transpose remains on Progression.
