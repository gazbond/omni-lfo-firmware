# Revised implementation checklist

29 November 2026. Follow plan.md. Desktop redesign implemented and verified on 29 November. Persistence and hardware packaging were completed on 30 November; physical worst-case timing remains open. The user confirmed power-switch restoration on 2 December 2026.

- [x] Confirmed: ARP “number of notes” means pattern length; pitches cycle automatically through the current chord.
- [x] Make the chord timeline silent; remove chord level and generated poly voices.
- [x] Preserve per-slot degree, size, duration, inversion, borrow, root latch and CHORD/HOLD/REST.
- [x] Preserve immediate length updates, hidden steps and active-slot-only selection.
- [x] Replace the custom harp with native-style note sequencing under ARP.
- [x] Resolve generated pitches from ordered/inverted chords; support simple order and octave span.
- [x] Implement three SEQ views and three ARP views with only the controls in plan.md.
- [x] Remove REC builder navigation; enable native REC + keyboard pitch entry only in ORIGINAL mode under ARP. ORIGINAL playback must ignore all chord progression data.
- [x] Verify chord/note boundary ordering, source-mode changes, note ownership and STOP cleanup.
- [x] Update current-behavior documentation and browser preview after implementation.
- [x] Add versioned performance persistence, simulate power cycles, pass hardware build checks and install on the FM-1.
- [x] Confirm physical power-switch save/restore (user report, 2 December 2026).
- [ ] Complete physical worst-case CPU/audio measurements.

Historical progress remains in Git. Previous plan is archived in reference/chord-harp-plan-2026-11-27.md.

## Next phase: simple mono synth + four-lane drums

30 November 2026. Scope follows the latest section of [plan.md](plan.md): **kick, snare, tom, shaker; 16 slots per lane; select lane/slot; randomise the selected lane**. The six-lane proposal is superseded. Implemented 2 December 2026; native/WASM and static hardware checks pass. The user confirmed sound/control operation and power-switch restoration on 2 December 2026; worst-case deadline measurement remains open. Each task is intended as a small or medium slice; split it further if it grows beyond one focused session.

### D1 — Confirm the four sounds and resource baseline

**Dependencies:** None. **Likely files:** `DEVELOPMENT.md`, build/source provenance manifest, targeted benchmark harness. **Scope:** Medium.

- [x] Pin a Hortator revision and select exact kick/snare/tom/shaker implementations with minimal dependencies; document sample provenance/placement if needed.
- [x] Record current image, normal RAM, pool and voice allocation; measure actual mono allocation savings.
- [ ] Collect physical real-time audio measurements under the defined stress set.
- [ ] Record source sound renders/parameters and the voice/memory costs needed for the four-lane target.

**Verification:** Existing desktop and hardware build commands pass unchanged; inspect allocation/linker evidence; review source/license inventory and sound choices before porting.

### D2 — Make the shared synth truly mono

**Dependencies:** D1. **Likely files:** `omni_mono.h` (new), `omni_audio.h`, build integration, mono tests. **Scope:** Medium; separate allocation and arbitration changes if needed.

- [x] Enforce one sounding synth voice across live keyboard/MIDI and CHORD/ORIGINAL arp, including unison presets and release tails.
- [x] Test held-key priority, same-pitch ownership, STOP, output handover ramp, and highest-note playback of older multi-note ORIGINAL events without changing stored data.
- [ ] Audition retrigger/legato and handover behavior on hardware.
- [x] Reduce actual compile-time voice/state allocations; audit fixed indices and report bytes reclaimed under unchanged resource caps.

**Verification:** Failing ownership/allocation tests precede implementation; native/WASM sound and existing STOP/recording tests pass; hardware build passes and demonstrates reclaimed RAM.

### Checkpoint — Mono foundation

- [ ] Audition shared mono behavior and accept the measured resource headroom before adding drums. Existing physical hardware checks remain open until completed, not implicitly checked off by this plan.

### D3 — One complete kick lane alongside the synth

**Dependencies:** D2. **Likely files:** minimal drum model adapter, `omni_drums.h` (new), `omni_audio.h`, drum tests. **Scope:** Medium.

- [x] A 16-bit kick pattern triggers from the shared sixteenth-note clock alongside the mono synth.
- [x] PLAY aligns the origin; STOP releases safely; chord/page changes and edits do not restart or double-trigger the lane.
- [x] Fixed state, bounded work and an anti-click retrigger preserve the source sound and respect the audio deadline.

**Verification:** Native schedule tests cover wrap, tempo edits and coincident chord/arp events; WASM renders audible kick+synth with finite output; hardware build and measured kick+synth timing pass.

### D4 — Complete the four-sound audio set

**Dependencies:** D3. **Likely files:** selected snare/tom/shaker sources, drum adapter/state, audio tests. **Scope:** Medium; add one sound per verified increment.

- [x] Snare, tom and shaker each have one voice and their own 16-slot mask plus bounded level/tune/decay controls.
- [x] All four drums and the mono synth can coincide; one lane cannot steal another's sound or follow chord transpose unexpectedly.
- [ ] Compare selected sounds to pinned-source renders and record total state, flash and CPU costs.

**Verification:** Source-render comparisons, isolated-lane and simultaneous audio tests pass; dry mixed output is finite and bounded; hardware build/timing pass with the complete sound set.

### Checkpoint — Capacity before UI expansion

- [x] Confirm four drum lanes plus mono synth fit the unchanged static build gates; add independent drum DSP guards.
- [x] Confirm physical sound/control operation (user report, 2 December 2026).
- [ ] Confirm worst-case device timing.

### D5 — One simple four-row editor

**Dependencies:** D4. **Likely files:** `omni_drum_ui.h` (new), `omni_preview.h`, keyboard/LED routing, panel tests. **Scope:** Medium; split tap/hold routing from rendering if necessary.

- [x] Prototype four labeled 16-slot rows, selected lane/slot, playhead and LEVEL/TUNE/DECAY; review the proposed HOME-hold entry and fixed controls.
- [x] ALGORITHM selects lane, SELECT selects slot, K1 edits OFF/ON; changes affect exactly the selected data and publish safely for future triggers.
- [x] Drum-page input never leaks to synth keys, chord editing or ORIGINAL recording; leaving the page preserves playback and restores existing controls.

**Verification:** Real panel-event tests cover tap/hold, all lane/slot edges, simultaneous playback and page exits; inspect native screenshots and browser behavior; confirm physical controls in the prototype.

### D6 — Randomise the selected lane's slots

**Dependencies:** D5. **Likely files:** drum pattern helper, drum input routing, randomisation tests. **Scope:** Small.

- [x] One REC press generates one new selected-lane hit mask using a small seeded PRNG; proposed fill is 25% with a nonempty fallback.
- [x] Other lane masks, all sound settings, chord/arp data and playhead phase are unchanged; visible slots update immediately and become UNSAVED.
- [x] Randomisation applies at a safe block boundary and cannot double-trigger the current step or invoke ORIGINAL REC.

**Verification:** Fixed-seed tests verify exact masks, lane isolation and nonempty fallback; held/bounced button tests verify one action per press; WASM timing tests cover randomisation while stopped and playing.

### Checkpoint — Complete simple workflow

- [x] Review editing four lanes, selecting slots and randomising one lane in the browser/device prototype. Keep additional drum-machine features deferred.

### D7 — Persist drums with the existing performance

**Dependencies:** D6. **Likely files:** `omni_store.h`, storage/persistence tests and docs. **Scope:** Medium.

- [x] Define a bounded V2 byte layout for the four masks and lane sounds, reusing the current A/B sectors within the 3840-byte payload limit.
- [x] Migrate V1 with unchanged chords, arp settings and ORIGINAL data, empty drum patterns and stopped/unarmed boot state.
- [x] Include drum playback/tails in the quiet-save gate; keep immediate UNSAVED/SAVED/error behavior and failed/torn-write recovery.

**Verification:** Round-trip every field; reject invalid lengths/values without partial restore; test real V1 fixtures, fresh-instance power cycles, no writes while sounding, retries and interrupted saves. Export/back up the existing device performance before migration and document downgrade behavior.

### D8 — Integrated validation and delivery

**Dependencies:** D7. **Likely files:** stress/measurement tests, `DEVELOPMENT.md`, controls docs, screenshot capture script/gallery. **Scope:** Medium; physical verification may require user participation.

- [ ] Stress all drums and mono synth with the most expensive permitted patch/effects, maximum tempo, retriggers, live/arp arbitration, USB/MIDI and redraws; target 20% measured deadline margin, bounded stack and zero underruns.
- [x] Check existing automated regressions and unchanged image/RAM/pool/DSP gates; user confirmed physical sound/control behavior and power-switch restoration on 2 December 2026.
- [x] Capture the current drum page, document controls and limitations, and prepare a reviewed installable package; device flashing is a subsequent delivery action.

**Verification:** Run `python desktop/build.py --test-only`, `python desktop/build.py` and `python desktop/build.py --hardware` after sourcing `tools/dev-env.sh`; capture via `.tools/venv/bin/python tools/capture-screenshots.py`. Review the measured hardware report and checklist before release sign-off.

## Global synth/drums mix — 2 December 2026

- [x] Remove the extra 12 dB drum attenuation at the centre setting.
- [x] Use PRESET on DRUMS for a global balance, including synth effects/tails; preserve individual lane levels.
- [x] Save balance in V3; migrate V1/V2 without changing existing musical data.
- [x] Verify balance endpoints, lane isolation and save validation with native tests.
- [ ] Audition the revised balance on the physical device.
