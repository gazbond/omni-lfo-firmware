# FM-1 chord + harp firmware plan

Proposed design · 26 November 2026 · based on FMini-1.

## Instrument

- **A: chord synth** — FMini-1 poly sound, up to six simultaneous notes.
- **B: harp synth** — mono voice following the current chord and main instrument sound.
- Both parts follow the main patch and sound controls, with separate voice ownership and headroom levels. Measure whether one or two oscillators per voice fits the hardware.

## Pages and knobs

ARP and SEQ open separate pages. Use FMini-1’s orange frames, dark panels, compact controls and preset footer. SELECT moves the cursor; ALGORITHM edits additional controls. Use subpanels for extra settings rather than assigning SELECT a conflicting new navigation role.

| Page | K1 | K2 | K3 | K4 |
|---|---|---|---|---|
| SEQ | Chord level (0 = OFF) | Degree | Beats per step | Sequence length |
| Chord builder (current) | Degree | Chord size | Edit step | PLAY / REST / TIE |
| ARP / Harp | Sweep offset | Sweep depth | LFO rate | LFO shape |
| Harmony | Key | Scale | Transpose | Diatonic/chromatic |

Proposed navigation: SEQ opens steps; REC opens the selected step’s builder. In the builder, REC applies the selected action; STORE commits and returns, CANCEL discards. ARP opens harp. Harmony is available through an on-screen entry on SEQ and ARP, selected with SELECT and opened with ALGORITHM. Extra harp settings use the same cursor/edit controls. Verify these assignments against the pinned upstream before implementation.

## Chord builder

1. Select a step and latch a root from the keyboard. It stays after key release; global key stays unchanged.
2. Choose degree I–VII in the shared key/scale, then triad or an extended chord up to six notes.
3. Choose ADD or REMOVE and press keyboard notes to edit exact pitches. Reject a seventh note visibly.
4. Show chord name, note names/octaves and highlighted keys on an on-screen keyboard. Show CUSTOM where needed. Physical key lights are optional pending hardware verification.
5. Audition on A, then STORE. CANCEL restores the previous step. The harp follows the committed edited chord.

Start with major and natural minor. Choosing a degree generates its scale chord; captured roots outside the scale remain CUSTOM. Added/removed notes are stored as offsets from the chord root so changing key transposes the progression and its edits. Key/scale are visible on both main pages.

## Sequence

- One pattern, length **1–16 steps**, clearly shown as STEP 03/08.
- Each step stores its chord, duration in beats and PLAY / REST / TIE state.
- PLAY sounds the chord; REST silences both parts; TIE keeps the preceding harmony without retriggering. A leading tie is silent.
- Loop after the last active step. Eight four-beat steps = eight bars in 4/4.
- Shortening preserves hidden steps. Length changes apply immediately. If the playhead is beyond the new length, restart step 1; otherwise preserve its position and timing.
- Builder edits affect stored steps, not the sounding chord; playback picks them up at the next step entry.

## Harp

Expand the active chord’s pitch classes across LOW/HIGH note bounds. Deduplicate octave copies. The LFO moves through this sorted pool:

    position = clamp(offset + depth * LFO / 2, 0, 1)
    noteIndex = round(position * (noteCount - 1))

Offset sets center; depth sets sweep width; rate sets sweep speed. Defaults: 50% offset, 100% depth, triangle waveform. LFO rate is independent of chord duration.

- **CROSS:** pluck on each note boundary crossed, ascending or descending. At zero depth, no repeated plucks.
- **CLOCK:** pluck the current selection on a regular note clock, allowing repetition.
- Extra controls: low/high notes, gate, trigger mode, free/synced rate and phase reset.
- Saw resets jump directly to the destination without a reverse glissando. Empty pools are silent.
- B stays mono; each pluck replaces its previous voice with a click-safe retrigger.

## Playback engine

Keep its algorithms in this plan rather than a separate project:

1. Transport advances sample/beat time from internal tempo or MIDI clock.
2. Chord resolver converts degree + edits into up to six pitches.
3. At a step boundary, release/retrigger A as required and replace the harp pool.
4. Advance LFO and schedule crossings or clocked plucks on B using the new chord.
5. Place note events at their intended sample positions and render audio.

Use fixed-size note/event storage. Handle multiple crossed boundaries, bound event density, and avoid allocation or flash writes in audio processing. Keep A/B note ownership separate. Stop, panic and clock loss release generated notes and clear queued events. Save the shared patch, key/scale, pattern length, chord edits and harp settings in a versioned performance.

## Build order

1. Pin upstream and build unchanged; record controls, storage and CPU/RAM baseline.
2. Prove six-note A plus mono B, choosing oscillator/effects limits from measurements.
3. Build shared harmony and keyboard chord builder with note/key feedback.
4. Add chord-step playback and sequence-length control.
5. Add the chord-following harp and timing rules.
6. Add save/recall, MIDI synchronization and hardware verification.

## Done means

Six chord notes plus mono harp play reliably; notes match the edited harmony; timing and loop length are deterministic; stop leaves no stuck notes; save/reload restores the performance. Verify degree chords, note edits, sequence boundaries, LFO crossings, mono retriggers and resource limits.

Source: https://github.com/ruppert/fmini-1
UI reference: https://ruppert.github.io/fmini-1/manual/fm1/

Pinned FMini-1 source and baseline builds are available locally; see ../DEVELOPMENT.md. As of 27 November, the desktop chord sequencer plays per-step 3–6-note diatonic chords on a reserved poly part with independent live-key ownership. PLAY/STOP, timing, REST/TIE, key/scale, tempo and immediate length edits are implemented and tested; see ../desktop/README.md. Internal-clock events quantize to 32-sample blocks while retaining fractional beat phase. The desktop mono harp now runs automatically with PLAY; both generated parts follow the main instrument during playback. Chord slots display resolved names without numbers, and builder degree/size edits are wired. Manual keyboard editing, persistence, MIDI sync, clocked harp repetition and hardware capacity remain pending. Earlier technical detail is preserved in reference/detailed-plan.md; this simplified plan takes precedence where they differ.

## Confirmed Kontakt harp reference

Confirmed reference: Native Instruments Kontakt Library Scripts, section 3.3 Harp Glissando:
https://www.native-instruments.com/fileadmin/ni_media/downloads/manuals/kontakt/Kontakt_Factory_Library_Scripts_Manual_English_21062021.pdf

The documented script uses two keyboard notes as sweep bounds, interpolated velocity, fill-period timing or adjustable rate, hold, note duration, and glissando/bisbigliando modes. Desktop implements GLISS (default), BISB and retained LFO modes, fill-period or fixed inter-note timing, numeric bounds and interpolated boundary velocities. Keyboard boundary capture and polyphonic glissandi remain pending. Preserve chord-following note pools, main-instrument sound, and automatic transport as project requirements. This is a behavior reference, not imported Kontakt code.

Builder next: root latch, keyboard add/remove (six notes maximum), clear note feedback and audition. Current K1 degree / K2 size / K3 step / K4 mode controls are all wired; manual capture remains pending.

SEQ navigation: SELECT traverses the 16 slots and options; ALGORITHM edits the focused value (degree on a slot). Two focus-dependent knob banks: level/degree/beats/length and level/voicing/harp-mode/tempo. The meaning of the requested “algo” is provisionally harp mode, pending clarification.
