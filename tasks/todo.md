# Revised implementation checklist

29 November 2026. Follow plan.md. The existing desktop build implements the superseded chord + harp design; none of the redesign below is claimed complete.

- [x] Confirmed: ARP “number of notes” means pattern length; pitches cycle automatically through the current chord.
- [ ] Make the chord timeline silent; remove chord level and generated poly voices.
- [ ] Preserve per-slot degree, size, duration, inversion, borrow, root latch and CHORD/HOLD/REST.
- [ ] Preserve immediate length updates, hidden steps and active-slot-only selection.
- [ ] Replace the custom harp with native-style note sequencing under ARP.
- [ ] Resolve generated pitches from ordered/inverted chords; support simple order and octave span.
- [ ] Implement three SEQ views and three ARP views with only the controls in plan.md.
- [ ] Remove REC builder navigation; enable native REC + keyboard pitch entry only in ORIGINAL mode under ARP. ORIGINAL playback must ignore all chord progression data.
- [ ] Verify chord/note boundary ordering, source-mode changes, note ownership and STOP cleanup.
- [ ] Update current-behavior documentation and browser preview after implementation.
- [ ] Add performance persistence; measure and verify on hardware.

Historical progress remains in Git. Previous plan is archived in reference/chord-harp-plan-2026-11-27.md.
