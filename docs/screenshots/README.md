# Current firmware screenshots

The current interface, refreshed 13 December 2026 from the firmware C renderer. These are lossless 240 × 240 framebuffer captures, not mockups or photographs of the device. SEQ and ARP each have three views; hold HOME opens the four-lane drum editor. The additional captures show their current options.

![Current screens and options](overview.png)

## SEQ

| Screen or state | Screenshot |
|---|---|
| Chord grid | [Chord grid](seq/chord-grid.png) |
| Start / Length, 13th size and OMIT BOTH | [Loop settings](seq/loop-settings.png) |
| Slot options: ADAPT | [Follow chord, keep step](seq/slot-options-adapt.png) |
| Slot options: RESET | [New chord, first note](seq/slot-options-reset.png) |
| Slot options: CONTINUE | [Keep pitches and step](seq/slot-options-continue.png) |
| Root capture | [ALGORITHM: play key](seq/root-capture.png) |
| Progression | [Key, scale, tempo and transpose](seq/progression.png) |

## ARP

| Screen or state | Screenshot |
|---|---|
| Note sequence, ORIGINAL source | [Note sequence](arp/note-sequence.png) |
| Note options, CHORD source | [Order and note limits](arp/note-options.png) |
| Playback, ORIGINAL source | [Original playback](arp/playback-original.png) |
| Playback, LOOP RESET | [Loop reset](arp/playback-loop-reset.png) |
| Playback, LOOP CONTINUE | [Loop continue](arp/playback-loop-continue.png) |

## DRUMS

[Four-lane editor: kick, snare, tom and shaker](drums/editor.png). PRESET adjusts the saved global synth/drums balance shown below the lane controls. Hold HOME toggles back to the previous synth/chord/arp view.

## Refresh

From the repository root:

```sh
source tools/dev-env.sh
python desktop/build.py --test-only
.tools/venv/bin/python tools/capture-screenshots.py
```

The panel tests produce the PPM framebuffers in `.tools/preview-tests/`; the capture script writes this gallery and overview. The script maps each test capture to its named destination and checks the native display size. Commit the PNGs with the interface change so the gallery stays current.

The overview preserves each image at native resolution and adds captions. Captures show test session values, including UNSAVED after edits; flash saving and power-cycle restoration are tested separately. Keyboard LEDs are outside the framebuffer and have panel/WASM tests. Obsolete concept art and upstream reference images have been removed from the current tree; Git history retains earlier revisions.

The [original UI proposal](../proposals/drums/README.md) is retained separately for design history; the current capture above comes from the implemented editor.
