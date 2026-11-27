# FMini-1 desktop chord sequencer

Runs the actual FMini-1 synthesizer as a local WebAssembly instrument, with a polyphonic chord sequencer and automatic mono harp. Both follow the main instrument sound.

From the workspace root:

```sh
zsh tools/run-desktop.sh
```

Then open http://127.0.0.1:8790/ and click the page to enable audio. Use the displayed piano keys or the computer keyboard. HOME returns to the normal FMini-1 sound pages, where patch selection and synth controls work normally.

| Control | Desktop behavior |
|---|---|
| ARP | Open/close Harp; K1 offset, K2 depth, K3 rate, K4 shape |
| SEQ | Open/close Chord Sequencer; K1 chord level (zero is OFF), K2 degree, K3 beats, K4 sequence length |
| REC | Edit selected step degree/size; keyboard capture and store actions remain pending |
| SELECT + ALGORITHM | Select/edit fields or navigate to Harmony/Builder/Back; SEQ selects slots and options; ALGORITHM edits the selection |
| PLAY | Start both chord pattern and automatic harp, or stop and release their notes |
| HOME / sound-page buttons | Leave the preview and return to normal synthesis controls |

SEQ starts with C–Am–F–G repeated across eight active steps, four beats each at 120 BPM. K1 sets chord level (zero is OFF) independently of the playhead; K2 edits its diatonic degree, K3 its beats, and K4 the pattern length (1–16). A cream border marks the edit selection; orange fill marks the playing step. SELECT reaches extra fields and ALGORITHM edits them: VOICING (triad/7th/9th/11th = 3–6 notes), STEP MODE (PLAY/REST/TIE), and TEMPO (30–300 BPM). Harmony's key, major/natural-minor scale and transpose affect generated chords. Chromatic entry remains unavailable.

Each step's chord and duration are captured when it begins. Length changes display and apply immediately, preserving hidden steps. If the current playhead is beyond a shortened length, the next audio block releases the old chord and restarts step 1 with a fresh duration. A playhead still inside the new length keeps its position and timing. A leading TIE is silent; other ties sustain the previous chord. REST releases it. Chord/tempo edits take effect on the next step entry. Settings remain session-only.

Chord slots show chord names without slot numbers. Degree, voicing, key, scale and transpose changes update their names, including altered extensions. Long symbols wrap inside the slot. REC opens the chord builder: K1 degree, K2 chord size, K3 edit step, K4 PLAY/REST/TIE. It displays resolved note names.

The live keyboard, poly chords and mono harp have separate internal voice ownership. Both generated parts follow the main instrument's patch, envelopes, filter and modulation controls during playback, with reduced levels for headroom. Main preset/tuning changes refresh voices while preserving sequence time. STOP releases generated notes without cutting a same-pitch live key.

The harp starts automatically with PLAY; ARP opens its controls. The default GLISS mode visits each chord tone across the offset/depth window inside LOW/HIGH bounds. K3 sets a tempo-relative end-to-end traversal period when FILL PERIOD is ON. With FILL OFF, RATE MS sets inter-note time. TRI/SINE shape settings both use a linear back-and-forth traversal in GLISS; UP/DOWN repeat in one direction. BISB alternates the two window boundaries at RATE MS, including repeated plucks for a single pitch. LFO mode retains the original waveform-crossing behavior.

SELECT + ALGORITHM reach Harmony, LOW, HIGH, GATE MS, MODE (LFO/GLISS/BISB), FILL PERIOD, RATE MS, LOW VELOCITY and HIGH VELOCITY. Glissando interpolates velocity between the two boundary values. Each pluck replaces the previous mono note. REST silences it; TIE retains harmony. Fill timing retains fractional phase; generated events quantize to the existing audio block.

This is an independent adaptation of the documented [Kontakt Harp Glissando behavior](https://docs.native-instruments.com/pdf-guides/kontakt/Kontakt_Factory_Library_Scripts_Manual_English_21062021.pdf), section 3.3. Automatic transport supplies hold and repeating sweeps; numeric bounds replace played boundary keys. Keyboard capture, overlapping/polyphonic glissandi and exact Kontakt rate-law matching are pending.

No root latch, keyboard add/remove editing or performance persistence is implemented. Builder degree/size edits apply directly to the selected stored step. Settings remain session-only. The existing legacy sequencer/ARP activation is intercepted.

## Build and tests

```sh
source tools/dev-env.sh
python desktop/build.py                # timeline/panel tests, WASM build, audio tests
python desktop/build.py --test-only    # timeline and panel tests only
node desktop/tests/smoke.mjs           # test an already-built WASM
```

Prerequisites are the project-local setup in `../DEVELOPMENT.md`, including the baseline generated headers. The build checks the pinned upstream revision, copies source into `.tools/desktop-source/`, and applies small integration hooks there. It never edits `upstream/fmini-1/`. `omni_preview.h` owns the pages, `omni_sequence.h` owns the chord/timing state machine, `omni_harp.h` owns chord-following sweeps, `omni_audio.h` routes both parts into FMini-1, and `build.py` owns integration. Output is ignored under `build/desktop/`.

The browser preview uses a separate local-storage key from the standard FMini-1 simulator. This is a local development build, not a hardware firmware package. FMini-1 v2.6.7 remains identified and credited by its existing UI and browser footer.

## Verification and limits

- Timeline tests cover major/minor chords, six-note voicings, boundaries, pending length changes, REST/TIE, long-run phase accuracy and balanced note releases. Playback uses the audio sample clock; boundaries quantize to 32-sample blocks (about 0.73 ms at 44.1 kHz), retaining fractional phase to avoid tempo drift.
- Host panel tests exercise actual button edges, page switching, bounded values, generated chord gates, main-sound following, automatic harp, hold/release behavior and all 672 key/scale/degree/size chord labels.
- WASM tests verify live audio parity while stopped, actual PLAY audio without keyboard input, six-note simultaneous voicing, step advance, STOP gate cleanup and decay to silence. Same-pitch live-note ownership, automatic mono plucks and main preset following during playback are also checked.
- Harp tests cover all four shapes, pool membership, ranges, chord transitions, rests, mono ownership and balanced releases.
- C-rendered screen captures are generated by the host tests for visual inspection.
- The original FMini-1 app test also passes with preview hooks disabled; an inverted ARP-toggle mutation is caught by the new panel test.
- A strict-versus-inclusive timing-boundary mutation is caught by the sequence tests.
- On 27 November browser verification confirmed that PLAY lights the transport and the chord playhead advances, the harp shows AUTO RUN, and changing the main preset preserves transport; STOP halts it. No browser console errors/warnings were observed. Automated tests measure synthesized audio; speaker listening is a separate manual check.
- No device was flashed and no hardware timing claims are made.

License: GPL-3.0-only. Derived UI primitives and synth source: Guilherme Ruppert's [FMini-1](https://github.com/ruppert/fmini-1), based on Leo Kuroshita / Hügelton Instruments' Felucca. Upstream license and attribution files remain in the checkout and staging source.

SEQ chord level mutes only the chord part at zero; the timeline and chord-following harp continue. SELECT moves through active slots only, then LEVEL, DEGREE, BEATS, LENGTH, VOICING, HARP ALGO, TEMPO, STEP MODE, HARMONY, BUILDER, INVERSION and BORROW. ALGORITHM edits the selected slot’s degree or option. Builder K3 also selects a slot. SELECT skips inactive slots in both directions; increasing length makes those preserved slots selectable again.

SEQ knob banks follow focus: slots and basic options use K1 level / K2 degree / K3 beats / K4 length. VOICING, HARP ALGO and TEMPO use K1 level / K2 voicing / K3 harp mode / K4 tempo. Knobs preserve SELECT focus. ALGORITHM opens selected Harmony/Builder entries.

When SELECT reaches options, SEQ shows all twelve options in a two-column menu with their current values. An orange row marks focus; ALGORITHM edits it or opens KEY/BUILD. Turning SELECT back into slots restores the chord grid. The selected chord remains the editing target while browsing options.

Each step stores inversion 0 (ROOT) through note-count minus one. SEQ → INVERT or builder SELECT → INVERSION, then ALGORITHM, changes it. Each inversion moves the lowest note above the highest by whole octaves; extended chords may require more than one octave. Builder note names reflect the result; chord symbols retain their harmonic root. Changes sound on the next step entry. Reducing chord size clamps inversion. The harp retains the same chord pitch classes across its own range.

BORROW is stored per step (OFF by default). Select BORROW on SEQ or in the builder and edit with ALGORITHM. ON flips the third: major becomes minor, minor becomes major. Root, fifth and extensions stay unchanged; for example Cmaj7 becomes Cm(maj7). A diminished fifth is retained. Inversion is applied after borrowing. Chord symbols and builder pitches update immediately; sounding chord/harp harmony changes on the next step entry.

### SEQ page cycle

Press SEQ once for the grid, again for SLOT OPTIONS, again for GLOBAL OPTIONS, then again to return to the grid. SELECT stays within the current view; on the grid it only visits active slots. ALGORITHM edits the selected slot degree or highlighted option. REC continues to open the selected slot's chord builder.

Slot options: degree, beats, voicing, PLAY/REST/TIE, inversion, borrow and builder. Global options: level, length, harp mode, tempo and harmony. The grid knobs remain level/degree/beats/length. Slot-options knobs are degree/voicing/inversion/borrow; global-options knobs are level/length/harp mode/tempo. This supersedes the earlier focus-dependent banks and combined options menu.

REC toggles between the selected slot’s chord builder and SLOT OPTIONS. The selected slot is preserved on each press.

Builder root capture: SELECT → ROOT LATCH, turn ALGORITHM right, then play a keyboard key. The captured root stays after release and is stored as a per-step shift, so later key/transpose changes move it too. SELECT → ROOT RESET and turn ALGORITHM restores the diatonic root. Keyboard notes still audition the main instrument. Add/remove capture and save/recall remain pending.
