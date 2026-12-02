> Design history: the four-lane editor is now implemented. See [current screenshots](../../screenshots/README.md) and [controls](../../../desktop/README.md).

# Proposed drum editor and mode switching

**UI proposal — not implemented or flashed.** The synth HOME image is the existing sound page. The three DRUMS images are static proposed states, rendered with the real firmware fonts/graphics at 240 × 240. They do not demonstrate working drum audio or input handlers. Keep these separate from the [current firmware screenshots](../../screenshots/README.md).

![Proposed synth and drum screens](overview.png)

## Switch between synth and drums

**Hold HOME for about 400 ms to toggle between DRUMS and the previous synth/chord/arp view.** Remember each view's edit selection. Opening another view never stops or restarts either musical part.

```mermaid
flowchart LR
    S["Synth / chord / arp view"] -->|"Hold HOME ~400 ms"| D["DRUMS: four lanes × 16 slots"]
    D -->|"Hold HOME: restore previous view"| S
    D -->|"HOME"| H["Synth sound controls"]
    D -->|"ARP"| A["Arp, first view"]
    D -->|"Short SEQ"| C["Chord grid"]
```

| From DRUMS | Result |
|---|---|
| Hold HOME | Restore the view used before entering drums. |
| HOME | Open the normal synth sound controls. |
| ARP | Open arp view 1. |
| Short SEQ | Open the chord grid. |
| PLAY | Start/stop drums and synth/arp transport together. Held live synth keys retain their defined ownership. |

A long HOME press consumes the short-press action. While in DRUMS, slot-editing keys and REC never enter synth notes or alter an ORIGINAL take. Entering DRUMS disarms ORIGINAL recording while preserving its data. Leaving restores the destination page's normal keyboard/REC controls. Both sound engines keep running throughout navigation. Power-on remains the normal synth HOME view, with transport stopped.

## Edit the four lanes

The rows are KICK, SNARE, TOM and SHAKER. There are 16 slots per row. The selected lane name is orange; the selected slot is cream, with a dark dot if it contains a hit. Red cells are hits; dark cells are rests. The orange marks below a column show the playback position, independent of the edit cursor.

| Control | Action |
|---|---|
| ALGORITHM | Select one of the four lanes. |
| SELECT | Select a slot, 1–16. |
| K1 SLOT | Set the selected slot OFF / ON. |
| K2 LEVEL | Change the selected lane's level. LEVEL 0 silences it. |
| K3 TUNE | Tune that drum. |
| K4 DECAY | Change that drum's decay. |
| REC tap | Randomise only the selected lane's hit positions. |

The randomised screenshot changes only KICK. Snare, tom and shaker patterns and every sound control remain unchanged. Randomisation does not reset either clock. The temporary “KICK SLOTS RANDOMISED” message confirms the action, then returns to the lane/slot readout. Edits are UNSAVED until the performance autosave completes after playback and sounding tails stop.

## Individual captures

- [Existing synth HOME](synth-home.png)
- [Kick selected, slot 1 ON](drums-kick-edit.png)
- [Snare selected, slot 9 OFF](drums-snare-edit.png)
- [Kick slots randomised](drums-kick-randomised.png)

## Reproduce the proposals

From the repository root, with the local development tools available:

```sh
source tools/dev-env.sh
python desktop/build.py --test-only
.tools/venv/bin/python tools/render-drum-proposals.py
```

`desktop/prototypes/drums_preview.c` is compiled as a standalone host renderer against the staged firmware. It is not included in `desktop/build.py` or the device package. `tools/render-drum-proposals.py` exports the native frames and a captioned 2× overview, using nearest-neighbour scaling. The proposal updates [the plan](../../../tasks/plan.md); implementation remains the D1–D8 checklist.
