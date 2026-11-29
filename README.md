# Omni chord-directed sequencer for M-VAVE FM-1

FMini-1-derived firmware project. **Redesign planned 29 November:** silent chord progression under SEQ, native-style chord-directed note sequencing under ARP, and three views per button. See [the revised plan](tasks/plan.md). The implementation described below still reflects the previous design.

 Current milestone: a desktop browser build with a working chord sequencer and automatic mono harp, both following the main instrument sound.

```sh
./tools/run-desktop.sh
```

Open http://127.0.0.1:8790/ and click the page to enable audio. Press **SEQ**, then **PLAY** to hear the chord progression. K1 sets chord level (zero is OFF), K2 edits its degree, K3 its beat duration, and K4 the loop length. SELECT/ALGORITHM reach voicing, REST/TIE, tempo and key/scale. ARP opens live harp sweep controls. REC edits selected chord degree/size; keyboard latch/add/remove and save/recall remain pending. Changing the main preset or sound controls updates both generated parts.

- [Preview controls and tests](desktop/README.md)
- [Development tools and prerequisites](DEVELOPMENT.md)
- [Instrument plan](tasks/plan.md)
- [Build checklist](tasks/todo.md)

Based on [FMini-1 by Guilherme Ruppert](https://github.com/ruppert/fmini-1), derived from Felucca by Leo Kuroshita / Hügelton Instruments. New preview code is GPL-3.0-only; upstream components retain their own licenses and notices. No hardware firmware has been flashed or tested for this milestone.

SEQ chord level mutes only the chord part at zero; the timeline and chord-following harp continue. SELECT + ALGORITHM → EDIT STEP selects a slot; builder K3 also selects it.
