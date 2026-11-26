# Omni chord + harp for M-VAVE FM-1

FMini-1-derived firmware project. Current milestone: a desktop browser build of the real FMini-1 synth, with replacement ARP and SEQ UI previews.

```sh
./tools/run-desktop.sh
```

Open http://127.0.0.1:8790/ and click **Switch on**. ARP opens Harp, SEQ opens Chord Steps, REC opens the builder, and HOME returns to the synth. New controls edit preview values only; chord playback, harp generation and the second synth are not implemented.

- [Preview controls and tests](desktop/README.md)
- [Development tools and prerequisites](DEVELOPMENT.md)
- [Instrument plan](tasks/plan.md)
- [Build checklist](tasks/todo.md)

Based on [FMini-1 by Guilherme Ruppert](https://github.com/ruppert/fmini-1), derived from Felucca by Leo Kuroshita / Hügelton Instruments. New preview code is GPL-3.0-only; upstream components retain their own licenses and notices. No hardware firmware has been flashed or tested for this milestone.
