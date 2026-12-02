# Selected Hortator drum sources

Pinned source: [DeadActive/hortator](https://github.com/DeadActive/hortator/tree/44c9ad4aa57bebf63f412bd552e57143c30b4065), commit `44c9ad4aa57bebf63f412bd552e57143c30b4065` (retrieved 30 November 2026).

- `kick.h`: `body_render`, `k909_trigger` from `firmware/src/dm_kick.c`.
- `snare.h`: `snare_render`, `s808_trigger` from `firmware/src/dm_snare.c`.
- `tom.h`: `tom_trigger` from `firmware/src/dm_perc.c`.
- `dsp.h`: small envelope/noise/filter/output helpers from the beginning of `firmware/src/dm_dsp.c`; `dm_tune` takes the small Omni adapter type instead of Hortator's full track. `pow2_q16` comes from `eng_sample.c`, with its table expression precomputed into the equivalent 192-entry octave table to use FMini-1's compact pitch-table layout. The existing FMini-1 sine, decay and filter helpers supply shared fixed-point DSP.

The selected trigger/render function bodies are unchanged. `omni_drums.h` supplies compact voice/parameter types, fixes unused model parameters at Hortator defaults, selects per-lane tuning/decay, applies velocity, retrigger declick and output gain, and mixes dry drums with the synth. These files do not import Hortator's scheduler, project map, sample banks or native track type.

Code copyright: 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments; drum-machine fork: 2026 DEADACTIVE. Code is **GPL-3.0-only**, as noted in the source headers; the complete licence is the repository's root `LICENSE`. Preserve these notices with redistribution. No Plaits model code is selected here.

## Shaker sample

`shaker-source.wav` is the exact file from the pinned Hortator tree:
`assets/samples-cc0/KIT/01_Mid_ShakerDouble_Down_rr1.wav`.

- Creator: Versilian Studios / Sam Gossner.
- Source: [VCSL](https://github.com/sgossner/VCSL), `Idiophones/Struck Idiophones/Shaker, Small/Mid_ShakerDouble_Down_rr1.wav`.
- Licence: [CC0 1.0 Universal](https://creativecommons.org/publicdomain/zero/1.0/), per Hortator's `assets/samples-cc0/ATTRIBUTION.txt` and `LICENSING.md`.
- Source SHA-256: `0df7c271e1dba4de7304f7df81886390dd9ae698bfdd6df570026af4f2223574`.
- `shaker.h`: 5785 signed 16-bit PCM samples (11570 bytes), 22050 Hz. Produced using the pinned `tools/gen_samples.py` `gm_kit_entry('shaker', source)` preprocessing (onset trim, resample, quiet-tail trim, 30 ms fade, normalise to 30000). It uses that same source/preprocessing without Hortator's subsequent lossy IMA ADPCM encoding. Omni's compact player adds tune/decay; it is not the full Hortator SAMPLE model.

Recreate the PCM with the pinned generator and write its returned integers as `OD_SHAKER[]`. The source WAV is retained here so the asset remains reproducible without a network download. No other Hortator sample assets are bundled.
