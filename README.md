# Omni chord + harp for M-VAVE FM-1

FMini-1-derived firmware project. Current milestone: a desktop browser build with a working chord sequencer and harp/builder UI previews.

```sh
./tools/run-desktop.sh
```

Open http://127.0.0.1:8790/ and click the page to enable audio. Press **SEQ**, then **PLAY** to hear the chord progression. K1 selects a step, K2 edits its degree, K3 its beat duration, and K4 the loop length. SELECT/ALGORITHM reach voicing, REST/TIE, tempo and key/scale. ARP and the manual chord builder remain previews; the mono harp and save/recall are not implemented.

- [Preview controls and tests](desktop/README.md)
- [Development tools and prerequisites](DEVELOPMENT.md)
- [Instrument plan](tasks/plan.md)
- [Build checklist](tasks/todo.md)

Based on [FMini-1 by Guilherme Ruppert](https://github.com/ruppert/fmini-1), derived from Felucca by Leo Kuroshita / Hügelton Instruments. New preview code is GPL-3.0-only; upstream components retain their own licenses and notices. No hardware firmware has been flashed or tested for this milestone.
