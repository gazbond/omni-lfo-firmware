### Project requires fmini-1 repos
`upstream/fmini-1`
hooks fmini-1 build process 
`desktop/` for running in browser 


# Omni chord-directed sequencer for M-VAVE FM-1

FMini-1-derived firmware project. The current desktop build runs a **silent chord progression under SEQ** and a **native FMini-1 note sequencer under ARP**, plus **kick, snare, tom and shaker** beside one mono synth voice.

```sh
./tools/run-desktop.sh
```

Open http://127.0.0.1:8790/ and click the page to enable audio. PLAY starts/stops chords, arp and drums together. In CHORD mode, ARP's note count sets pattern length and pitches automatically follow the active chord. In ORIGINAL mode, REC + keyboard records literal pitches and playback ignores chords.

SEQ cycles chord grid / slot options / progression. ARP cycles note sequence / note options / playback options. SELECT changes the edit slot on all SEQ views; on ARP it selects a control. K1–K4 edit their displayed options. Tap HOME for the main instrument's sound controls; hold HOME to toggle the four-lane drum editor. The generated sequence follows that sound; the live keyboard takes priority while held, with separate note ownership.

- [Current firmware screenshots](docs/screenshots/README.md)
- [Controls, tests and limits](desktop/README.md)
- [Development tools](DEVELOPMENT.md)
- [Instrument plan](tasks/plan.md)
- [Implementation checklist](tasks/todo.md)

Chords, arp settings, drum patterns and recorded notes autosave between power cycles. Stop playback and release keys, then wait for SAVED before switching off. The redesign has browser and FM-1 hardware builds; see [hardware build and installation](DEVELOPMENT.md#hardware-build-and-installation). Physical control/audio verification remains a separate hardware check. Based on [FMini-1 by Guilherme Ruppert](https://github.com/ruppert/fmini-1), derived from Felucca by Leo Kuroshita / Hügelton Instruments. New code is GPL-3.0-only; upstream components retain their licenses and attribution.
