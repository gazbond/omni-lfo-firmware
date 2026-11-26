# FM-1 implementation tasks

All tasks are pending. Source filenames and executable checks will be filled in after Task 1; named areas below are proposed modules, not existing files. Keep each implementation slice to approximately 1–5 files and split it further if the source requires more.

| Done | Task | Depends on | Acceptance | Verification | Likely areas |
|---|---|---|---|---|---|
| [ ] | 1. Pin and build upstream | — | Revision, build commands, UI/storage map and resource baseline recorded | Unchanged build plus baseline audio on target | Build configuration, audit document |
| [ ] | 2. Prove two independent synth parts | 1 | A supports six chord notes and B one mono note with separate patches and ownership; oscillator budget selected | Stress matrix from plan, measure worst-case render time and RAM | Engine state, voice allocator, benchmark harness |
| [ ] | 3. Manual chord selection | 2 | Shared key/scale and degree recipes drive correct six-note-bounded A voicings | Major/minor degree fixtures, transposition and range limits | chord-model, part-router, harmony UI |
| [ ] | 3a. Keyboard chord edits | 3 | One-shot root latch, exact-note add/remove and six-note limit work in a cancellable draft | Release-latch, duplicate, seventh-note rejection, empty draft and degree-change checks | chord-model, builder input, focused tests |
| [ ] | 3b. Builder visual feedback and commit | 3a | Names/octaves and screen keyboard match draft; deliberate store updates only selected step | UI note-name checks, octave scrolling, store/cancel and playback edit checks | builder UI, sequence integration, focused tests |
| [ ] | 4. Basic LFO harp | 3b | Mono B follows final edited chord with triangle crossings, offset/depth/rate and bounds | Added/removed tone traces, octave deduplication, fast crossings, empty/single pools, listening | harp, HARP UI, focused tests |
| [ ] | 5. Chord step playback | 4 | 1–16 steps, durations, play/rest/tie and visible playhead work | Boundary, loop, leading-tie, rest and transport traces | chord-sequence, SEQ UI, focused tests |
| [ ] | 5a. Sequence length control | 5 | SEQ MORE K4 selects 1–16 active steps; header shows step/length and loop duration; live changes apply at loop end without losing hidden steps | Test lengths 1/8/16, mixed step durations, shrinking while beyond new end, stopped edits, pending edits and re-expansion | chord-sequence, SEQ UI, focused tests |
| [ ] | 6. Harp trigger and waveform options | 5a | CLOCK mode, sine/saws and phase resets behave as specified | Repeated-note, saw-jump and reset traces | harp, detail UI, focused tests |
| [ ] | 7. Clock synchronization and cleanup | 6 | Internal/MIDI timing, stop/continue/loss and panic release owned notes | Clock injection and hardware MIDI session; simultaneous A/B same-pitch releases | transport, router, integration tests |
| [ ] | 8. Performance storage | 7 | Both patches, pattern and harp settings round-trip with version validation | Round-trip/corrupt-data checks and power-cycle recall | performance-store, schema, focused tests |
| [ ] | 9. Performance controls and presets | 8 | Direct useful sweep controls, clear A/B state and example performances | Hands-on FM-1 session covering complete workflow | UI, preset data, usage guide |
| [ ] | 10. Hardware release verification | 9 | Supported budget documented; stress run has no underruns/stuck notes | Sustained worst-case dual-part playback with UI, MIDI and effects | Validation report, release documentation |

## Checkpoints

- [ ] After 2: two-part feasibility proven before feature expansion.
- [ ] After 4: manual chord plus LFO harp is playable end to end.
- [ ] After 7: sequenced harmony and timing are deterministic with reliable note cleanup.
- [ ] After 10: saved performances, control workflow and measured hardware limits meet the plan's acceptance criteria.
