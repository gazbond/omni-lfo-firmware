# Firmware screen captures

Captured 30 November 2026 from the current firmware C renderer by `desktop/tests/preview_test.c`. These are actual 240 × 240 framebuffer captures, converted losslessly from PPM to PNG, rather than design mockups or photographs of the physical device. The overview places the same images at native resolution with captions.

![All screen captures](overview.png)

| Screen | Capture |
|---|---|
| SEQ chord grid | [Chord grid](seq-chord-grid.png) |
| Combined slot options: ADAPT | [ADAPT](seq-slot-options-adapt.png) |
| Combined slot options: RESET | [RESET](seq-slot-options-reset.png) |
| Combined slot options: CONTINUE | [CONTINUE](seq-slot-options-continue.png) |
| Root capture armed via ALGORITHM | [Root capture](seq-root-capture.png) |
| SEQ progression | [Progression](seq-progression.png) |
| ARP note sequence, ORIGINAL source | [Note sequence](arp-note-sequence.png) |
| ARP note options, CHORD source | [Note options](arp-note-options.png) |
| ARP playback, ORIGINAL source | [Original playback](arp-playback-original.png) |
| ARP playback, LOOP RESET | [Loop reset](arp-playback-loop-reset.png) |
| ARP playback, LOOP CONTINUE | [Loop continue](arp-playback-loop-continue.png) |

Run `source tools/dev-env.sh` followed by `python desktop/build.py --test-only` from the repository root to regenerate the underlying framebuffer captures in `.tools/preview-tests/`. Capture IDs 100–110 correspond to the images above; see the `dump` calls in the panel test. Screen captures show test session settings, not saved startup presets. Keyboard LEDs are outside the framebuffer and are verified separately by the panel and WASM tests.
