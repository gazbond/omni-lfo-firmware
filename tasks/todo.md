# Build checklist

Desktop UI milestone implemented; musical engine work remains pending. Follow plan.md for the full instrument.

- [x] **Desktop preview:** run FMini-1 locally with altered ARP/SEQ screens, preview-only knob values and builder/harmony placeholders. Host panel and compiled-audio tests pass. Browser interaction verification is pending due to the browser tool's approval-review usage limit.

- [ ] **1. Baseline:** pin/build upstream; record actual commands, controls, storage and resource measurements.
- [ ] **2. Two sounds:** prove six-note chord synth plus mono harp with independent patches. Verify CPU/RAM and voice ownership.
- [ ] **3. Chord builder:** implement key/scale, degree chords, root latch, add/remove, six-note cap, note names and keyboard highlighting. Verify store/cancel and transposition.
- [ ] **4. Sequencer:** implement 1–16 steps, beats, rest/tie and length changes. Verify loop boundaries and hidden-step preservation.
- [ ] **5. Harp:** implement pool, offset/depth/rate/shape, CROSS/CLOCK and gate. Verify chord transitions, skipped-boundary handling and mono retriggers.
- [ ] **6. Finish:** save/recall complete performances, MIDI clock, panic and clock-loss cleanup. Verify on hardware under worst-case load.

Checkpoints: two sounds work after 2; playable chord progression after 4; complete instrument after 6. Detailed earlier task breakdown is retained in reference/detailed-todo.md for reference.
