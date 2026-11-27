# Build checklist

Desktop chord playback is implemented; remaining instrument work is listed below. Follow plan.md for the full instrument.

- [x] **Desktop preview:** run FMini-1 locally with altered ARP/SEQ screens and builder/harmony placeholders. Originally UI-only; extended by the chord playback milestone below. Browser verification completed on 27 November.
- [x] **Desktop chord playback (27 November):** PLAY/STOP, per-step degree/beats, 1–16 steps, 3–6-note diatonic voicings, major/minor key selection, tempo, REST/TIE and loop-boundary length updates. Dedicated poly part preserves live-key ownership. Timeline, panel, WASM audio and browser transport checks passed. Extended by the automatic harp milestone below.

- [x] **Desktop automatic harp and shared sound (27 November):** mono chord-following sweep, offset/depth/rate/shape, range/gate, automatic PLAY/STOP, number-free resolved chord labels and builder degree/size edits. Both generated parts follow the main instrument during playback. Host, WASM and browser checks passed. Manual keyboard edits, clocked repetition, persistence, external sync and hardware verification remain pending.

- [ ] **1. Baseline:** pin/build upstream; record actual commands, controls, storage and resource measurements.
- [ ] **2. Two sounds:** prove six-note chord synth plus mono harp following the main patch and sound controls. Verify CPU/RAM and voice ownership.
- [ ] **3. Chord builder:** implement key/scale, degree chords, root latch, add/remove, six-note cap, note names and keyboard highlighting. Verify store/cancel and transposition.
- [ ] **4. Sequencer:** implement 1–16 steps, beats, rest/tie and length changes. Verify loop boundaries and hidden-step preservation.
- [ ] **5. Harp:** implement pool, offset/depth/rate/shape, CROSS/CLOCK and gate. Verify chord transitions, skipped-boundary handling and mono retriggers.
- [ ] **6. Finish:** save/recall complete performances, MIDI clock, panic and clock-loss cleanup. Verify on hardware under worst-case load.

Checkpoints: two sounds work after 2; playable chord progression after 4; complete instrument after 6. Detailed earlier task breakdown is retained in reference/detailed-todo.md for reference.
