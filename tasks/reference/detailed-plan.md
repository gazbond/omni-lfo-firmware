# FM-1 chord sequencer and LFO harp — proposed firmware plan

Status: proposed; planning only. Updated 26 November 2026.

## Goal

Build an M-VAVE FM-1 firmware derived from FMini-1. Replace the existing ARP/SEQ page workflows with chord selection, a chord step sequencer, and a harp arpeggiator whose LFO sweeps through notes belonging to the current chord. Support two independently editable synth parts, with oscillator and voice budgets chosen from hardware measurements.

## Starting point and assumptions

The workspace currently contains no firmware source. Upstream is https://github.com/ruppert/fmini-1; its project description confirms ARP, SEQ and a polyphonic mode. No source revision, timing budget, memory budget or exact page/control mapping has been audited yet. Pin an upstream revision before implementation. Preserve upstream licensing and attribution requirements.

Proposed defaults, subject to review:

- Two parts: A is the FMini-1 poly synth playing up to six simultaneous chord notes; B is a separate mono synth playing the harp line. Each has its own sound, level, pan and envelope. Both consume one shared chord timeline. Six plus one voices is the required target; measure oscillator/effects budgets to meet it.
- Start with two oscillators per voice per part. Benchmark one-oscillator and two-oscillator variants before fixing polyphony; oscillator reduction alone may not cover filter, effects and voice costs.
- One 16-step chord pattern, configurable length 1–16. Manual chord selection works without starting the sequence.
- The LFO is dedicated to harp note selection, separate from existing sound modulation.
- Internal synthesis is the first target. MIDI output is optional after the internal instrument works; MIDI clock synchronization is part of the core transport.

## Musical workflow

1. Choose a chord root, quality and inversion; audition it immediately.
2. Store chords into steps and set each step's duration, transpose and play/rest/tie state.
3. Start the pattern. Part A provides the harmonic bed and Part B plucks notes from the active chord as the LFO moves through its register.
4. Perform with sweep offset, depth, LFO rate and waveform. Harmony changes leave the sweep running unless chord-reset is enabled.
5. Edit and balance the two sounds independently; save the complete performance.

Example: Cmaj7 → Am7 → Fmaj7 → G7, one bar each. A sustains each chord; B uses a triangle sweep over three octaves. Raising offset moves B into a higher register, increasing depth widens the excursion, and increasing LFO rate makes the glissando faster without changing chord durations.

## Page proposal

Exact knob/button assignments depend on the upstream UI audit. Use existing page navigation with compact subpages rather than adding hardware assumptions.

Updated control proposal: dedicated SEQ button opens chord steps; dedicated ARP button opens harp. These are separate square display pages. SEQ main bank: K1 step, K2 root, K3 chord type, K4 duration. ARP main bank: K1 sweep offset, K2 depth, K3 LFO rate, K4 waveform. SELECT navigates additional parameter banks: SEQ inversion/velocity/step mode/pattern length; ARP low note/high note/gate/trigger mode. This navigation assignment is proposed firmware behavior. The old concept image was removed; see [current firmware screenshots](../../docs/screenshots/README.md) for the implemented interface.

| Page | Main controls | Display feedback |
|---|---|---|
| CHORD BUILDER, a SEQ bank | Keyboard root latch, degree, extensions and note edits | Key/scale, chord name, individual notes and keyboard diagram |
| CHORD SEQ, replacing SEQ slot | Step, chord, duration, rest/tie, pattern length | Playhead, selected step, chord and duration |
| HARP | Enable, range low/high, sweep offset/depth, LFO rate | Active chord, current note and sweep position |
| HARP detail | Shape, free/sync, phase reset, trigger mode, gate/decay, velocity | Rate units and trigger mode |
| PART A / PART B | Part select, oscillators, filter, envelopes, level/pan | Persistent A/B indicator and voice usage |

Initial chord vocabulary: major, minor, diminished, augmented, sus2, sus4, dominant 7, major 7 and minor 7. Store a diatonic base recipe plus explicit note additions/removals, resolving to at most six MIDI notes per step.

## Shared harmony and chord builder

SEQ opens chord steps; SELECT cycles to BUILDER and HARMONY banks. ARP remains the separate harp page and can also reach HARMONY. Key and scale are shared performance settings, displayed in both page headers. HARMONY knobs: K1 key, K2 scale, K3 transpose, K4 diatonic/chromatic entry. Initial scales: major and natural minor; degree chord quality derives from the selected scale.

### Builder interaction

1. Select the destination step. Enter BUILDER and arm ROOT LATCH. The next keyboard note sets and latches the chord root and octave; releasing the key does not clear it. Root capture is one-shot so subsequent note edits cannot accidentally change the root. It does not change the global key.
2. Choose a diatonic degree I–VII. This selects the corresponding scale root and generates a triad (or selected diatonic extension). For example, C major / ii generates D–F–A. An in-scale captured root selects its matching degree. An out-of-scale captured root is shown as CUSTOM until a diatonic degree is selected; never silently snap it.
3. In ADD mode, a keyboard note adds that exact pitch/octave to the draft. In REMOVE mode, it removes that exact note. Duplicate additions and missing-note removals are harmless. At six notes, reject another addition with a visible LIMIT 6 message rather than silently stealing a chord tone.
4. Show the inferred chord name where unambiguous, all note names with octaves, and a keyboard diagram with chord notes filled and the root outlined. Show the last touched note separately. For unusual combinations, display CUSTOM plus the explicit notes rather than inventing a chord name. Use key-aware enharmonic names where possible.
5. Audition the draft through poly Part A. STORE commits it to the selected step; CANCEL restores the stored chord. During playback, the running step and harp continue using committed notes until the next step boundary. Step editing must not silently replace the sounding harmony.

The on-screen keyboard is required; physical key LEDs may mirror membership if the hardware audit confirms individually controllable illumination. Show octave labels and scroll the diagram to the selected note so notes outside the displayed span remain discoverable. In ROOT/ADD/REMOVE modes, keyboard input is consumed by the builder and audition routed explicitly, avoiding doubled direct notes.

Proposed BUILDER knob bank: K1 degree, K2 base size (triad/7th/9th/11th, up to six notes), K3 selected note (name and octave), K4 action (ROOT LATCH / ADD / REMOVE / AUDITION / STORE / CANCEL). A deliberate REC press executes the selected action; keyboard presses perform armed capture/add/remove operations. This REC assignment is proposed firmware behavior and must be validated against upstream controls. SELECT navigates banks without committing the draft.

Store the degree, extension and octave/inversion recipe, plus additions/removals as semitone offsets from the resolved root. A global key change regenerates the diatonic base and transposes custom offsets with its degree root; a scale change regenerates base chord quality while retaining explicit edits. Show CUSTOM when edits introduce non-scale tones. In chromatic entry, store the root relative to the global tonic and transpose it with key changes. Reject out-of-MIDI-range voicings visibly instead of clamping notes into duplicates. Chord-builder REMOVE may produce an empty draft; STORE requires at least one note, with REST available as the explicit silent step type.

The harp pool comes from the final edited chord's pitch classes, including added tones and excluding removed ones. Octave duplicates can thicken A's voicing but are deduplicated before expanding B's pool across its range.

## Harp behavior

### Pitch selection

Build an ascending, duplicate-free pool of the active chord's pitch classes across inclusive MIDI note bounds. No scale tones are added implicitly. Inversions determine Part A's voicing; the harp remains pitch-sorted across its selected range.

Let N be the pool size, L the bipolar LFO value in [-1, 1], offset O the normalized center [0, 1], and depth D the normalized full sweep width [0, 1]:

    position = clamp(O + 0.5 * D * L, 0, 1)
    index = round(position * (N - 1))

Default O=0.5, D=1 traverses the whole pool. D=0 holds one pool position. Offset and depth operate in chord-note index space; note bounds define the absolute register. This keeps every selected note in the chord. Show the resulting register on screen so offset/depth remain understandable as chord density changes.

Empty pool: silence. Single-note pool: stable pitch. Clamp note bounds to MIDI 0–127, normalize reversed bounds, and rebuild the pool atomically on chord/range changes.

### Triggers and timing

- Default CROSS mode: pluck whenever the sweep crosses a note boundary, in either direction. Moving through several boundaries within one processing tick must account for all crossings, rather than skipping straight to the endpoint.
- CLOCK mode: on each note-clock tick, sample the sweep position and pluck that chord note. This permits repeated notes and regular rhythms independently of sweep rate.
- Triangle and sine provide rising/falling motion; rising/falling saw provide one-way sweeps. A saw reset jumps to the new position without playing a rapid reverse glissando. Square/sample-and-hold, if added, trigger the destination only.
- Start with triangle, sine and rising/falling saw. Free rate proposal: 0.02–8 Hz; sync proposal: cycle lengths from 8 bars to 1/16 note. Validate upper limits against scheduling and audible event density.
- CROSS mode at depth zero produces no repeated triggers after its initial pluck; use CLOCK mode for repetition.
- Add boundary hysteresis to prevent jitter retriggering. Define a bounded event queue and benchmark a sustainable event rate; if overloaded, coalesce intermediate crossings to the latest destination and count overruns for development diagnostics.
- Gate length is independent of sweep speed. Part B is monophonic: each new pluck replaces its previous note using a click-safe retrigger; effects may provide overlapping tails without extra synth voices.
- Reset options: free-running, transport start, each chord, each bar. Default: transport start only. Apply rate/depth edits without unintended phase reset.

## Two synth parts and resource strategy

Reuse the FMini-1 sound engine where possible, but separate per-part patches, voice ownership and note routing. Audit globals before attempting two engine instances. Use a shared fixed voice pool with part reservations and a defined stealing policy so chord voices cannot consume all harp capacity.

Initial benchmark configurations:

| Configuration | Part A | Part B | Purpose |
|---|---|---|---|
| Lean | 6 voices × 1 oscillator | 1 voice × 1 oscillator | Establish six-note chords plus mono harp |
| Preferred | 6 voices × 2 oscillators | 1 voice × 2 oscillators | Test richer independent sounds |
| Asymmetric | 6 voices × 2 oscillators | 1 voice × 1 oscillator | Favor chord richness with inexpensive plucks |

These are test configurations, not promised hardware capacities. Benchmark filters, envelopes and release tails as well as oscillators. Start with one shared post-mix effects chain and per-part send levels if the engine permits; separate effects chains are deferred. Keep the existing sound-editing model where practical, with an explicit part selector.

On a chord change, A releases its previous voicing and starts the next; B releases notes outside the new chord and immediately uses the new pool. Allocate note ownership explicitly so releasing A cannot cut B's same-pitch note. Voice stealing prefers released voices, then the oldest voice within that part's allocation. Validate whether release overlap needs a short fade or reserved headroom to avoid clicks.

## Sequencer and transport contract

- Sequence length is an explicit performance setting: 1–16 active chord steps in V1, separate from each step's duration. SEQ → MORE assigns K4 to LENGTH; show `STEP 03/08` and `LOOP 8 STEPS` for an eight-step pattern. Main-bank K4 is labeled BEATS to avoid confusing step duration with sequence length.
- Playback advances through steps 1 to LENGTH and then loops to step 1. Total loop duration is the sum of active step durations, including rests and ties; show the total in beats (and bars where the meter permits). Eight four-beat steps therefore make a 32-beat/eight-bar loop in 4/4.
- Reducing length preserves all inactive step data; increasing it restores those steps. A blank newly enabled step defaults to REST. While playing, length edits become pending and apply at the next current-loop boundary so shortening a pattern cannot cause an abrupt mid-step jump. While stopped they apply immediately; if the selected step falls outside the new length, select the final active step. Display pending length separately until it takes effect.
- Chord step duration is measured in beats; harp LFO period and CLOCK trigger division are independent.
- Manual/sequence is an explicit chord-source selector. Manual edits audition without silently overwriting a running pattern.
- Step states: PLAY selects a chord, TIE retains the preceding harmony without retriggering A, REST silences both parts for that step. Define a deterministic silent state for a leading tie.
- At a shared timestamp: transport/reset → chord transition/pool rebuild → harp event → render. This prevents stale-chord plucks.
- Internal BPM and external MIDI clock feed one transport abstraction. Handle start, stop, continue and clock loss explicitly. Proposed clock-loss behavior: stop after a measured timeout and release generated notes.
- Stop/panic flush queued triggers and release all owned notes. Patch loads and source switches also perform a controlled release.

## Data and implementation boundaries

Proposed modules, with actual source paths to be assigned after the audit:

| Module | Responsibility | Depends on |
|---|---|---|
| transport | Beat/sample timeline and clock events | Existing hardware timing |
| chord-model | Chord definitions, voicings and harp pools | None |
| chord-sequence | Active harmony from manual selection or steps | transport, chord-model |
| harp | Sweep phase, crossings and note events | transport, chord-sequence |
| part-router | Voice ownership and two-part patch routing | Existing synth engine |
| performance-ui | Pages, edits and feedback | All above |
| performance-store | Versioned patches and patterns | Stable state schemas |

Use bounded arrays, precomputed chord pools and a fixed event queue; no heap allocation, flash writes or UI drawing in the audio callback. Transfer parameter edits through the upstream safe update mechanism, or introduce a bounded snapshot/event handoff if needed.

Store two sound patches, mix settings, chord pattern and harp settings in a versioned performance schema. Audit existing preset layout before choosing a separate bank or migration. Never reinterpret old preset bytes as new settings. Validate lengths, enums and note bounds on load; retain safe defaults on invalid data.

## Delivery order and checkpoints

1. **Baseline audit:** obtain and pin FMini-1; document build/test commands, UI mappings, storage layout and timing paths. Build unchanged firmware and record CPU/memory/audio baseline. No device flashing is required to complete the plan.
2. **Two-part sound spike:** route a fixed chord to A and fixed plucks to B with independent patches. Compare oscillator/voice configurations under effects and long release tails. Choose budgets using measured worst-case audio deadlines and memory headroom. This is the early feasibility checkpoint.
3. **Manual chord instrument:** implement chord definitions and CHORD page, driving A through the part router. Test every quality/inversion and note-bound edge.
4. **Minimal harp:** add a triangle CROSS sweep on B following manual chords, with range, offset, depth and rate. Verify heard notes and event traces agree, including fast sweeps and changing chords.
5. **Chord pattern:** add 1–16 steps, durations, play/rest/tie and playhead. Verify deterministic boundary ordering and independent sweep/chord timing.
6. **Performance timing:** add waveform choices, CLOCK mode, phase resets and MIDI synchronization. Exercise stop/start/continue, clock loss and panic.
7. **Persistence and polish:** save/restore complete performances, validate older/invalid data behavior, tune controls and add example patches. Verify power-cycle recall on hardware.
8. **Hardware soak and release preparation:** stress both parts, maximum supported event density, effects, UI edits and preset changes. Confirm no stuck notes, audio underruns, storage corruption or control starvation; document supported budgets and compatible target hardware.

Detailed tasks are in `todo.md`. Build and test commands must come from the pinned source; none are invented for this empty workspace.

## Acceptance criteria

- Six simultaneous FMini-1 chord notes and one separate mono harp voice run with independently editable sounds within a measured hardware budget.
- Root latch survives key release; degree chords follow shared key/scale; keyboard add/remove edits round-trip through step storage within the six-note limit.
- Builder shows exact note names/octaves and matching highlighted screen keys; the harp uses the final edited chord tones.
- Sequence lengths 1–16 loop only their active steps, preserve hidden step data, and apply live length changes at a loop boundary independently of step beats and harp rate.
- Manual and sequenced chords drive both the chord voice and the harp consistently.
- Every harp note belongs to the active chord and configured bounds.
- Offset, depth and sweep rate are independently audible and predictable; chord duration remains independent.
- Triangle CROSS mode produces ascending/descending plucks and saw reset never produces a reverse burst.
- Chord transitions, ties, rests, stop, panic, source switches and patch loads leave no orphaned notes.
- Complete performances survive save/reload and power cycling; baseline synthesis and target I/O receive regression checks.

## Risks and decisions still open

- CPU and RAM: two patches may need fewer voices, fewer oscillators or shared effects. Resolve with the sound spike before extensive UI work.
- Control density: validate the page proposal on the actual FM-1 controls, especially offset/depth access during performance.
- Routing is A=up to six poly chord voices and B=one mono harp voice, as requested. Oscillator/effects cost is the resource tradeoff to resolve first.
- Chord vocabulary and pattern capacity are proposed V1 limits, expandable only after memory/UI measurements.
- Deferred: independent chord timelines per part, two independent harp LFOs, arbitrary MIDI chord capture, microtuning, independent effects chains and a web editor.

## Sources

- FMini-1 upstream: https://github.com/ruppert/fmini-1
- Official project site: https://ruppert.github.io/fmini-1/
- Source build instructions to audit: https://github.com/ruppert/fmini-1/blob/main/BUILDING.md

Upstream feature descriptions informed the starting point only; all new behavior and resource budgets above are proposals.
