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
