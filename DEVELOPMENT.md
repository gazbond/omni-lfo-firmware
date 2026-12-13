# Local development setup

Installed and verified on Apple Silicon macOS, 26 November 2026.

The desktop redesign is available: run `zsh tools/run-desktop.sh` and open http://127.0.0.1:8790/ . SEQ supplies silent chords; ARP runs the native note sequencer, with chord-derived pitches or ORIGINAL REC + keyboard pitches. See [desktop/README.md](desktop/README.md) for the six views and tests. Staging is `.tools/desktop-source/`; browser output is `build/desktop/`, hardware output is `build/hardware/`. The upstream checkout remains unchanged. Hardware build checks and installation are described below.

## Locations

All project-local paths below are relative to `/Users/gaz/Projects/omni-lfo-firmware`.

| Location | Contents |
|---|---|
| `.tools/venv/` | Isolated Python 3.9.6 environment, Pillow 11.3.0 and fontTools 4.60.2 |
| `.tools/jieli/toolchain/` | Symlink to JieLi Linux toolchain 20260730.1 (pi32v2 clang 4.0.1) |
| `.tools/ac79-sdk/` | Official AC79 SDK tag AC79NN_SDK_V1.2.1_2023-12-13 |
| `.tools/wasi-sdk-25.0-arm64-macos/` | Active browser-build compiler, matching upstream scripts |
| `.tools/wasi-sdk-34.0-arm64-macos/` | Initial SDK download, retained but inactive; incompatible with upstream's older target/header layout |
| `.tools/*.log` | Setup build and focused-test logs |
| `upstream/fmini-1/` | Unmodified upstream checkout and engine submodule |
| `upstream/fmini-1/build/` | Firmware, generated headers and test output |
| `upstream/fmini-1/build/browser/` | Locally built browser simulator |
| `tools/dev-env.sh` | Environment activation; source it from zsh or bash |

`.tools/` and `upstream/` are excluded by the workspace `.gitignore`. Downloads are retained in `.tools/`. Nothing was added to global shell startup files.

## Build and preview

From the workspace root:

```sh
source tools/dev-env.sh
cd upstream/fmini-1
./build.sh
OUT=build/browser sh web/emu/build_wasi.sh
python -m http.server --bind 127.0.0.1 -d build/browser 8790
```

Open http://localhost:8790/ after starting the server. The server is not started automatically by this setup.

## System tools and changes

Git, Apple Clang, Python, Node.js, Homebrew and Docker Desktop already existed. Docker Desktop was started. The build pulled `debian:bookworm-slim` into Docker-managed storage (image digest `sha256:e67eeead736ff7bbe258ef088bff683635c561b1fcfefad0806c1df4ab49ce0e`).

Homebrew installed libraqm and its font/layout dependencies, plus jpeg-turbo. pkgconf was upgraded; Homebrew also upgraded its dependent ruby-build and dependencies including OpenSSL, readline, autoconf, m4 and CA certificates. These live under `/opt/homebrew` and are shared system tools, outside this workspace. Homebrew reported unlinking the previous OpenSSL 3 prefix while linking OpenSSL 4.

Pillow was rebuilt from source for arm64 with `raqm=enable`, using Homebrew headers/libraries. The default Python 3.9 wheel could not find its text-layout dependencies in build subprocesses. The source build fixes that without library-path shell workarounds.

Emscripten, Rust and a native fm1-emu app were not installed: they are not required for the selected FMini-1 firmware + WASI simulator build. The separate binary emulator remains available at https://joakimeriksson.github.io/fm1-emu/ . MIDI flashing packages are optional and were not installed. No device firmware was flashed.

## Revisions and integrity

- FMini-1: `c39e186699a6478502267210579bda81480e3823` (v2.6.7).
- Felucca-Engines submodule: `c46e0086f69bdc26df1cd144dca9e683cc4531dd`.
- AC79 SDK: `d179b4484759423312073f5fbb232501aa491047`.
- All three required SDK packaging files matched upstream's SHA-256 values.
- JieLi archive SHA-256: `a1545cddbc451a06bac43eb5cd96d831470c42a97c5c0b1f98879a20fc7647bd` (recorded locally; upstream's tool-fetch script uses a moving official download).
- WASI 25 archive SHA-256: `e1e529ea226b1db0b430327809deae9246b580fa3cae32d31c82dfe770233587` (recorded locally).
- WASI 34 archive matched its published release checksum; active SDK is 25.

## Verification

- JieLi compiler ran successfully inside Docker.
- Pillow RAQM feature check passed in parent and child Python processes.
- Unchanged FMini-1 firmware build passed, including image/RAM/pool checks. Package: `upstream/fmini-1/build/fmini-1-fm1-2.6.7.fwsc`.
- Browser WASM build passed with WASI SDK 25.
- Built WASM instantiated in Node, booted, accepted note-on/off and rendered 100 audio blocks at 44.1 kHz successfully.
- Existing `tests/fmini_app_test.c` compiled and passed: `fmini_app_test: ok`.
- Full regression suite and hardware verification were not run for the initial tooling setup. The 29 November desktop redesign implements silent harmony and native note sequencing in CHORD/ORIGINAL modes; external sync and hardware verification remain pending. See desktop/README.md for current focused tests and browser verification.

Sources: https://github.com/ruppert/fmini-1/blob/main/BUILDING.md and https://github.com/ruppert/fmini-1/blob/main/DEVELOPING.md .

## Hardware build and installation

```sh
source tools/dev-env.sh
python desktop/build.py --hardware
python -m pip install mido python-rtmidi
python upstream/fmini-1/tools/fm1_install.py --info
python upstream/fmini-1/tools/fm1_install.py build/hardware/omni-fmini-1-fm1-2.6.7.fwsc --port FM-1
```

Docker Desktop must be running for the JieLi compiler on macOS. The hardware build enables the same integration as the browser, runs resolver/note/panel tests, checks the native image/loader/RAM/HAL boundaries, and enforces the upstream target DSP cost budgets before copying the package. Hardware panel edits mask the audio interrupt while leaving USB and scanning available; patch publication uses the same mask. Omni transport participates in the native flash-write safety gate. Generated chord patterns rebuild only when harmony or note settings change.

On 30 November 2026, the hardware image was 425648 B; RAM data/BSS was 67928 of 73728 B, and the pool was 351800 of 368640 B. The audio ISR static weighted loop cost was 7389 against the unchanged upstream budget of 9670. This is a compiler regression check, not a hardware CPU timing measurement. Hardware-enabled WASM checks also passed boot, live/generated audio, chord boundaries, ORIGINAL recording and STOP voice ownership. Physical controls, analog sound and worst-case device CPU load still need hands-on verification.

The package includes the smaller “by Ruppert & P3dals” splash credit. It uses the upstream development identity `FM-1_900` and display version v2.6.7. Its SHA-256 is `7e2cf9e5f02406c47120cef879f16ef8ca8ee9dcaf075f2f06a25ebfcb3b3cd8`; it differs from the unmodified upstream package. Keep the USB connection and device power stable throughout installation.

USB installation completed on 30 November 2026: the installer verified the original `FM-1_016`, wrote the Omni package, and confirmed reboot into `FM-1_900`. The source changes for hardware integration are local until committed.

The 30 November persistence update adds a versioned chord/ARP performance record in its own CRC-protected A/B sectors. Stop playback and release keys, then wait for SAVED before powering off; boot restores the performance with playback stopped. Host tests cover bounded decoding, failed-save retries and interrupted writes. WASM tests verify fresh-instance power cycles, recorded-note restoration and deferral during transport. The updated hardware image is 428292 B; RAM data/BSS is 68888 of 73728 B, and the pool is 351800 of 368640 B. All hardware build and unchanged DSP budget gates pass. Package SHA-256: `0c6383b060967ba4b0f2ab1256abd0e6e49db4b65320530a4f60e0e7000e8329`. Physical power-switch testing remains to be done on the device.
The persistence package was installed over USB and the installer confirmed reboot into `FM-1_900`.

## Mono synth and four drums — 2 December 2026

The integrated build has one shared synth voice and independent kick, snare, tom and shaker voices. Hold HOME to switch between the drum editor and the previous synth view; tap HOME for the native sound page. The V2 performance record adds 20 bytes of drum settings (892 bytes total), migrates V1 with empty lanes, and boots stopped.

Native and WASM checks cover mono ownership, all four drum sources together, exact slot timing, panel routing, randomisation isolation and V1/V2 persistence. Current firmware screenshots are in `docs/screenshots/`, including `drums/editor.png`. The hardware image is 446044 B; data/BSS is 62000 of 73728 B and pool usage is 351800 of 368640 B. The audio ISR static cost is 7646 against the unchanged upstream budget of 9670; separate required guards cover the outlined drum DSP. These checks do not establish physical deadline margin. The user confirmed physical sound/control operation and power-switch restoration on 2 December 2026. Worst-case device timing remains unmeasured.

Installable package SHA-256: `bd3b23e32cfe52d5c937543305f6bf1e09e6ae002d219999726a84c27ac244f6`. Hortator source and shaker provenance are recorded in `desktop/vendor/hortator/SOURCES.md`.

USB installation completed on 2 December 2026. The installer wrote the combined mono synth/drums package and confirmed reboot into `FM-1_900`. The user subsequently confirmed that the four drums alongside the synth, HOME switching, lane/slot editing, selected-lane randomisation and save restoration after powering off/on work. This is a hands-on functional check; no worst-case deadline margin was measured.

## Global synth/drums balance — 2 December 2026

PRESET on DRUMS now adjusts a saved global synth/drums balance. The centre setting removes the former extra quarter-gain attenuation on each drum (+12 dB compared with the previous centre mix); the synth bus, including effects/tails, is half gain at centre. The endpoints isolate synth or drums. A maximum 128-sample gain slew smooths adjustments, and the existing MASTER remains after both buses. V3 adds one byte (893 bytes total); V1/V2 decode with centre balance and retain their existing musical data. Downgrading cannot read V3.

Native tests cover audio endpoints, wet-bus muting, gain slew, panel clamps/lane isolation, V1/V2 migration, V3 round trips and invalid-value rejection. WASM tests verify the actual PRESET input and fresh-instance persistence; dense four-lane maximum-level/decay renders remain finite and unclipped at centre/full drums (peak 0.284 in the tested default configuration). ASan/UBSan drum tests pass. Browser checks confirm the live control and readable screen layout with no console errors/warnings. Current screenshots were refreshed. Physical audition of this revised mix and worst-case device timing remain open.

Final hardware checks pass unchanged: image 446280 B, RAM data/BSS 62000 of 73728 B, pool 351800 of 368640 B; audio ISR static cost 7646/9670 and outlined drum mixer cost 1906 within its existing baseline +10% guard. Package SHA-256: `9871fbac2dd2cf15885cffe319537475622c54528cfff00e025265e92fb8f4ab`. These static checks do not measure physical deadline margin.

The global mix package was installed over USB on 2 December 2026; the installer confirmed reboot into `FM-1_900`.

## Mix travel and ARP step editing — 3 December 2026

Drums gain a further 3× (+9.5 dB) at each nonzero balance setting; PRESET now moves four balance units per click, for 32 clicks end to end. Main ARP SELECT chooses active steps and ALGORITHM sets OFF / ON / HOLD; HOLD uses the native tie scheduler. Other views keep their existing controls. ORIGINAL step edits preserve recorded pitches. V4 adds 64 generated step states (957 bytes); V1–V3 migrate with every generated step ON. Older firmware cannot read V4 saves.

Browser build, native panel/playback/storage tests and WASM smoke, handoff, persistence and drum stress tests pass. Rendered ARP layout was inspected. The hardware image compiled at 448028 B with 62128 B data/BSS and passed image/RAM checks. Audio ISR cost was 7750/9670; outlined drum mixer cost was 1878. However, the unchanged key-scan timer budget failed: 41752 versus 25610 (+10% tolerance). A same-toolchain baseline with the previous headers passed at 26381. The key-scan source itself is unchanged, but generated register allocation and loop layout differ. No budget was relaxed and no updated hardware package was released or flashed. This compiler/static-budget regression needs resolution before device installation; physical mix audition remains pending.

## Shared fractional sequence timing — 3 December 2026

The arp previously rounded each step period down while the drum clock retained fractional samples, accumulating drift. The native scheduler now receives fractionally corrected elapsed samples; gates, ties and pitch generation still use the native scheduler. Tempo/rate changes retain arp step phase. Harmony now adopts live tempo edits immediately instead of waiting for slot entry. Native regression tests compare every drum/arp sixteenth boundary for 90 seconds at 30, 80, 97, 120, 137, 173 and 299 BPM, including the PLUCK ARP preset; all 16 straight/triplet rates are also checked against exact beat fractions. This verifies event scheduling, not perceived attack time for every envelope/effect. The user's immediate perceived mismatch remains unconfirmed.

Browser build and native/WASM regression checks pass. The hardware image compiles (447472 B; data/BSS 62160 B); audio ISR static cost is 7826/9670. The key-scan static budget still blocks release (41816 versus 25610 with +10% tolerance). No new firmware was installed.

## Verified hardware release and sync delay fixes — 3 December 2026

The key-scan budget regression is resolved by retaining `fm1_input_tick` as a separate function. The native budget file is unchanged, and the required new input guard counts timer and scan together: 25181 + 220 = 25401 against the original 25610 budget (+10% tolerance). No scan work is hidden by outlining. Final hardware checks pass: image 447804 B; RAM data/BSS 62160 of 73728 B; pool 351800 of 368640 B; audio ISR static cost 7818/9670. All four outlined drum DSP guards also pass. These estimates do not measure physical deadline margin.

A review found and fixed ARP cursor selection after recording a shorter ORIGINAL replacement take. A rendered-label regression verifies OFF/ON/HOLD text changes. Native and WASM tests cover the final mix, clock correction, persistence and save migration; the mixed-audio fixture now retains both buses after the encoder travel change. A storage validation mutation was rejected by the regression tests. Graphify was refreshed for review.

A-SYNC TAP now converts the tapped milliseconds to a fitting musical division. If a slower tempo makes the selected division exceed the delay buffer, the panel selects the next shorter fitting division instead of leaving the echo silent. Tests cover a 500 ms tap at 120 BPM and a real one-second impulse echo after a 120-to-80 BPM decrease. Live and generated dry audio both remain audible in tests with REVERB, DELAY, CHORUS and DRIVE at zero. The user's reported missing dry signal has not been reproduced; no dry-mixer change is claimed.

Final package: `build/hardware/omni-fmini-1-fm1-2.6.7.fwsc`, identity `FM-1_900`. SHA-256: `c39a222031c4fcbe5c3ff26fc2cd6bb08410f1898d5e2d1b2f00c0c139451465`. The previous installed package is retained locally at `.tools/firmware-backups/omni-before-2026-12-03.fwsc` (SHA-256 `9871fbac2dd2cf15885cffe319537475622c54528cfff00e025265e92fb8f4ab`). V4 performance saves migrate older records, but older firmware cannot read V4.

USB installation of the final sync-delay package completed on 3 December 2026. The installer verified the package, wrote it through the loader, and confirmed reboot into `FM-1_900`. The device install includes the louder/shorter mix control, ARP OFF/ON/HOLD editing and status text, fractional clock correction, shorter-take cursor clamp and sync-delay fixes. Hands-on audition of dry sound and the latest sync delay remains pending.


## Ableton USB clock and MIDI output — 11 December 2026

Incoming USB Start/Continue automatically selects USB clock and restarts Omni from the pattern beginning. Live owns tempo and Start/Stop; clock loss over 500 ms stops playback. Harmony and drums advance in fractional beat units from the native MIDI clock, and the native arp consumes fractionally corrected external elapsed time. Omni rescales its arp phase with an exact period ratio instead of the native Q12 ratio, preventing accumulated drift from repeated tempo estimates. Native hidden sequencer tracks remain stopped. The arp exports notes on channel 1; kick/snare/tom/shaker export notes 36/38/45/82 on channel 10, with 10 ms gates. Pending note-offs retry after USB queue congestion. GLO's MIDI CLOCK display reflects automatic USB selection; OFF restores standalone operation. Arrangement position/SPP is not implemented.

The new integration test feeds packets through the real native MIDI queue and checks outgoing packets, paired note-offs, 90 seconds of 120→90→173 BPM changes, shared arp/drum phase, Start/Stop/Continue, clock loss, source filtering, full-queue recovery and ORIGINAL playback. ASan/UBSan also pass. The scheduler and chord timing are kept out of line to avoid misleading nested-loop counts caused by compiler cold-branch layout. `desktop/tests/midi_budget.py` adds their costs, MIDI cleanup and any separately emitted MIDI helpers back to the native audio ISR, against its unchanged 9670 budget (+10% tolerance). Combined cost is 8805; the original upstream, drum DSP and input scan guards also pass. Image: 448944 B; RAM data/BSS: 62176/73728 B; pool: 351800/368640 B. Static checks do not measure physical timing margin.

Package: `build/hardware/omni-fmini-1-fm1-2.6.7.fwsc`; SHA-256: `1a41ed6fb3a34032a76efb7f116796abc2df3b8c05045175fe853164c6419bff`. USB installation completed on 11 December 2026 through the FoMni FM-1 MIDI port. The installer checked the package, completed the loader write and confirmed reboot into FM-1_900 (exit 0). Physical MIDI/Ableton timing verification remains pending. Live setup is documented in desktop/README.md.


### USB sync panel-loop correction — 11 December 2026

Physical testing exposed a gap in the first regression: the test exercised the audio event loop without interleaving the panel loop. `fa_input()` reapplied the panel's stale clock preference on every pass, undoing the USB mode chosen by Start. The device therefore reverted to its internal tempo and ignored subsequent USB Stop. The panel now mirrors the active clock mode; saved preferences apply once at boot, and explicit menu edits still apply immediately. The regression reproduces the failure before the fix and now runs 90 seconds of USB endpoint packets with panel polling between audio blocks. Both CIN 0xF and alternate CIN 5 realtime packets are accepted before SysEx parsing; SysEx endings retain their existing path.

Native, ASan/UBSan and browser/WASM regressions pass. Hardware guards remain unchanged and pass: combined scheduler cost 8805/9670 (+10% tolerance), input timer+scan cost 26553/25610 (+10% tolerance), image 448964 B, RAM data/BSS 62176/73728 B. Package SHA-256: `04f86fa4919c686628469f2f9144050901e5865920a893a309ee73d4a3acda0e`.


The corrected package was flashed successfully and the installer confirmed reboot into FM-1_900. A physical USB test from this Mac confirmed Start at 60 BPM, Continue at 180 BPM, and Stop after each segment. The same saved pattern emitted 9 arp note-ons in three seconds at 60 BPM and 27 at 180 BPM; both 800 ms post-Stop windows contained only final note-offs and zero new note-ons. Live itself runs on the user's other computer and remains their final integration check. Physical probe output is retained locally at `.tools/ableton-midi-physical-fixed.log`.

## Chord loop and omission controls — 13 December 2026

Chord-grid knobs now edit Degree, Size (DYAD through 13TH), OMIT (OFF / 3RD / 5TH / BOTH), and Beats. SELECT walks the active chords, then START and LENGTH; ALGORITHM edits the focused loop setting. Start plus Length is bounded by slot 16. Omission removes chord degrees before inversion, retaining the root. Progression Transpose is preserved. V5 performance records are 974 bytes; V1–V4 migrate with Start 1 and Omit Off. Older firmware cannot load V5 records.

Native panel, sequence, storage, audio, sync and MIDI checks pass, as do browser WASM playback, audio handoff, power-cycle persistence and drum tests. The resolver also passes ASan/UBSan. Actual renderer captures are in docs/screenshots/seq/loop-settings.png. Hardware build and existing resource guards pass: image 450152 B, data/BSS 62192 of 73728 B, pool 351800 of 368640 B. Package SHA-256: ca40c830a097b96ab9a1b9898f50ac95798e4246abd588a0a416e440348f5416. No device installation was performed; physical controls/audio remain to be checked on hardware.

USB installation completed on 13 December 2026 for the chord loop/OMIT package (SHA-256 ca40c830a097b96ab9a1b9898f50ac95798e4246abd588a0a416e440348f5416). The installer wrote the update and verified reboot into FM-1_900 on FoMni FM-1. Physical audition and control checks remain for the user.

The Start correction preserves the final chord when changing Start, so moving Start forward shortens Length and moving it back restores those slots. Skipped chords remain visible in grey. Sequence, panel, persistence and browser checks pass; the hardware build and resource guards pass. Corrected package SHA-256: 11e98aee560921ff5b4a8590dcc48d88938def7f1616ae8d77071afaa596f105.

The Start-trimming correction was installed over USB on 13 December 2026; the installer confirmed reboot into FM-1_900.

## USB block chords — 13 December 2026

Resolved block chords now emit directly on USB MIDI channel 2 at velocity 100, without triggering the synth. Each PLAY slot releases the preceding chord and starts its resolved notes; HOLD sustains, REST/Stop/clock loss release. Queue congestion retains ownership until note-offs are queued and admits a replacement only when all its note-ons fit. Channel 1 arp and channel 10 drums remain independent. Tests cover USB packets, silent hidden synth voices, omission/13ths, HOLD/REST, congestion and Stop, alongside the existing browser and native suites. Hardware build/resource checks pass: image 450496 B, RAM data/BSS 62208 of 73728 B, pool 351800 of 368640 B; combined scheduler guard 9383 within the existing budget. Package SHA-256: 6dc71138aaed82a12f588c17467ff20322bf267ff6e78bdd097d3dd7bfc97885. Physical MIDI reception/audition remains to be checked.

The channel 2 block-chord package was installed over USB on 13 December 2026; the installer confirmed reboot into FM-1_900.

The user confirmed the complete setup is working on 13 December 2026, including Ableton sync with the installed channel 2 chord firmware.
