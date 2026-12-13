#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Build the Omni browser preview or --hardware FM-1 package in a staged upstream copy."""
import os
from pathlib import Path
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parent.parent
UPSTREAM = ROOT / "upstream/fmini-1"
STAGE = ROOT / ".tools/desktop-source"
OUT = ROOT / "build/desktop"
REVISION = "c39e186699a6478502267210579bda81480e3823"


def run(*args, **kwargs):
    subprocess.run(args, check=True, **kwargs)


def main():
    revision = subprocess.check_output(["git", "-C", str(UPSTREAM), "rev-parse", "HEAD"], text=True).strip()
    if revision != REVISION:
        raise SystemExit("Desktop integration expects pinned upstream revision " + REVISION)
    if not (UPSTREAM / "build/gen/ui_fonts.h").is_file():
        raise SystemExit("Run the baseline upstream build first; see DEVELOPMENT.md")
    if STAGE.exists():
        shutil.rmtree(STAGE)
    shutil.copytree(UPSTREAM, STAGE, ignore=shutil.ignore_patterns(".git", "build", "docs", "__pycache__"))
    shutil.copytree(UPSTREAM / "build/gen", STAGE / "build/gen")
    for header in ("omni_midi.h", "omni_preview.h", "omni_sequence.h", "omni_audio.h", "omni_notes.h", "omni_store.h", "omni_mono.h", "omni_drums.h", "omni_drum_state.h", "omni_drum_ui.h"):
        shutil.copyfile(ROOT / "desktop" / header, STAGE / "firmware/src" / header)
    shutil.copytree(ROOT / "desktop/vendor", STAGE / "firmware/src/vendor")
    core = STAGE / "firmware/src/core.h"
    core.write_text(core.read_text().replace("#define NVOICE 12", "#define NVOICE 1", 1).replace("} track_t;", "    uint8_t omni_alignment[12]; /* Keep native 16-byte track alignment with one voice. */\n} track_t;", 1))
    voice = STAGE / "firmware/src/voice.c"
    text = voice.read_text()
    text = '#include "omni_mono.h"\n' + text
    text = text.replace("    uint32_t any = 0, i, mode = trk_vmode(t);", "    if(!omni_note_admit(t)) return;\n    uint32_t any = 0, i, mode = trk_vmode(t);", 1)
    text = text.replace("nv >= NVOICE ? vel * 36u / 100u", "nv > 1u && nv >= NVOICE ? vel * 36u / 100u", 1)
    text = text.replace("static void trk_all_off(track_t *t)\n{", "static void trk_all_off(track_t *t)\n{\n    if(t==&trk[0]) {memset(om_live,0,sizeof om_live);om_live_count=0;}", 1)
    voice.write_text(text)
    storage = STAGE / "firmware/src/storage.c"
    text = storage.read_text()
    text = text.replace("OBJ_PRESET_LAST = OBJ_PRESET0 + 12u, OBJ_COUNT", "OBJ_PRESET_LAST = OBJ_PRESET0 + 12u, OBJ_OMNI, OBJ_COUNT")
    text = text.replace("OBJ_COUNT == 10u + 13u", "OBJ_COUNT == 10u + 14u")
    anchor = "    if (obj >= OBJ_PRESET0 && obj <= OBJ_PRESET_LAST)"
    # Dedicated spare A/B sectors; native object ids and existing sectors stay put.
    pos = text.index(anchor)
    text = text[:pos] + "    if (obj == OBJ_OMNI) return 0xB1000u + copy * ST_SECTOR;\n" + text[pos:]
    pos = text.index("    if (obj == OBJ_SETTINGS)", text.index("static void st_owner_check(void) {}"))
    text = text[:pos] + "    if (obj == OBJ_OMNI) return 0xBA000u + copy * ST_SECTOR;\n" + text[pos:]
    storage.write_text(text)
    fx = STAGE / "firmware/src/fx.c"
    source = fx.read_text()
    anchor = "    uint32_t quarter = beat_samples();"
    if source.count(anchor) != 1:
        raise SystemExit("Upstream division integration point changed")
    source = source.replace(anchor, anchor + "\n#ifdef OMNI_DESKTOP_PREVIEW\n    if(div==12) return quarter/12u; /* 1/32T */\n    if(div>=13 && div<=15) return (quarter << (div-10u))/3u; /* whole-note and bar triplets */\n#endif", 1)
    source = source.replace("static void mix_block(int32_t *out, uint32_t n)", '#include "omni_drums.h"\nstatic void mix_block(int32_t *out, uint32_t n)', 1)
    source = source.replace("    if (scope_mix)\n        scope_take_mix(n);", "    od_mix(mix_l,mix_r,wet,n);\n    if (scope_mix)\n        scope_take_mix(n);", 1)
    fx.write_text(source)
    seq = STAGE / "firmware/src/seq.c"
    sequence = seq.read_text()
    sequence = sequence.replace("static void events_block(uint32_t n)", '#ifdef OMNI_DESKTOP_PREVIEW\n#include "omni_audio.h"\n#endif\nstatic void events_block(uint32_t n)', 1)
    sequence = sequence.replace("    if (song.playing)\n        song.tick++;", "    if (song.playing)\n        song.tick++;\n#ifdef OMNI_DESKTOP_PREVIEW\n    omni_audio_block(n, pr, seq_n, clock_mode);\n#endif", 1)
    sequence = sequence.replace("        seq_tick(&trk[i], seq_n);", "#ifdef OMNI_DESKTOP_PREVIEW\n        /* Omni owns playback; do not start hidden native tracks on USB Start. */\n        (void)i;\n#else\n        seq_tick(&trk[i],seq_n);\n#endif", 1)
    anchor = "static __attribute__((noinline)) void seq_enter(track_t *t, uint32_t top, uint32_t len)"
    if sequence.count(anchor)!=1:
        raise SystemExit("Upstream step entry integration point changed")
    sequence = sequence.replace(anchor, "#ifdef OMNI_DESKTOP_PREVIEW\nstatic void omni_note_enter(track_t *t);\n#endif\n" + anchor)
    sequence = sequence.replace("    rec_hold(t, t->seq_idx, len);", "    rec_hold(t, t->seq_idx, len);\n#ifdef OMNI_DESKTOP_PREVIEW\n    omni_note_enter(t);\n#endif", 1)
    sequence = sequence.replace("    sus_clr(trk_index(t), note);", "    omni_live_on(t,note);\n    sus_clr(trk_index(t), note);", 1)
    sequence = sequence.replace("    rec_release(t, note);\n    arp_remove(t, note);", "    omni_live_off(t,note);\n    rec_release(t, note);\n    arp_remove(t, note);", 1)
    sequence = sequence.replace("    mute = song.grid == 2u ? ~0u", "    mute = od_editing ? ~0u : song.grid == 2u ? ~0u", 1)
    sequence = '#include "omni_midi.h"\n' + sequence
    # Only the generated sequence is exported; live keyboard MIDI stays upstream.
    begin = sequence.index("static void seq_release(track_t *t)")
    end = sequence.index("static void seq_tick(", begin)
    section = sequence[begin:end].replace("trk_note_off(t,", "omni_seq_off(t,").replace("trk_note_on(t,", "omni_seq_on(t,")
    sequence = sequence[:begin] + section + sequence[end:]
    anchor = "        if (status >= 0xF8u) {"
    sequence = sequence.replace(anchor, anchor + '\n            if(source==1u && (status==0xFAu || status==0xFBu)) {\n                status=0xFAu; /* Live resume restarts the Omni pattern. */\n                clock_mode=1; song.g[G_CLOCK]=1; midi_clock.mode=1;\n            }\n            if(clock_mode==source) {\n                if(status==0xFAu) os_request=1;\n                else if(status==0xFCu) os_request=2;\n            }', 1)
    clock = STAGE / "firmware/src/midi_clock.c"
    clock_text = clock.read_text()
    anchor = "                for (i = 0; i < NTRK; i++) {"
    if clock_text.count(anchor) != 1:
        raise SystemExit("Upstream MIDI clock rescale integration point changed")
    clock.write_text(clock_text.replace(anchor, anchor + "\n                    if(i==2) continue; /* Omni rescales with full precision. */", 1))
    usb_source = STAGE / "firmware/src/usb.c"
    usb_text = usb_source.read_text()
    realtime = """    if (cin == 0xFu && (st == 0xF8u || st == 0xFAu || st == 0xFBu || st == 0xFCu)) {
        midi_enqueue(0xFu | st << 8, 1u);
        return;
    }
"""
    if usb_text.count(realtime) != 1:
        raise SystemExit("Upstream USB realtime parser integration point changed")
    usb_text = usb_text.replace(realtime, "", 1)
    anchor = "    if (cin >= 4u && cin <= 7u) {"
    if usb_text.count(anchor) != 1:
        raise SystemExit("Upstream USB SysEx parser integration point changed")
    # Accept realtime in either single-byte encoding before the SysEx CIN range.
    realtime = realtime.replace("cin == 0xFu &&", "(cin == 0xFu || cin == 5u) &&")
    usb_source.write_text(usb_text.replace(anchor, realtime + anchor, 1))
    seq.write_text(sequence)
    web = STAGE / "web/emu/felucca_web.c"
    browser = web.read_text().replace("EXPORT uint32_t web_playing(void) { return song.playing; }", "EXPORT uint32_t web_playing(void) { return os_running; }\nEXPORT uint32_t web_chord_step(void) { return os_playhead; }\nEXPORT uint32_t web_chord_voices(void) { uint32_t n=0,i; for(i=0;i<NVOICE;i++) n += trk[1].v[i].gate != 0; return n; }\nEXPORT uint32_t web_live_voices(void) { uint32_t n=0,i; for(i=0;i<NVOICE;i++) n += trk[0].v[i].gate != 0; return n; }")
    browser += '\nEXPORT uint32_t web_note_voices(void) { uint32_t n=0; for(uint32_t i=0;i<NVOICE;i++) n+=trk[2].v[i].gate!=0; return n; }\nEXPORT uint32_t web_note_step(void) { return trk[2].seq_idx; }\nEXPORT uint32_t web_note_pitch(void) { return trk[2].seq_n ? trk[2].seq_notes[0] : 128; }\nEXPORT uint32_t web_preview_page(void) { return omni_page; }\nEXPORT uint32_t web_recording(void) { return fa_sq_rec; }\nEXPORT uint32_t web_sound_matches_main(void) { return !memcmp(fmini_patch[2],fmini_patch[0],FG_SIZE) && trk[2].p[P_E0]==trk[0].p[P_E0]; }\n'
    browser += '\nEXPORT uint32_t web_performance_hash(void) { omni_store_encode(omni_store_buf); return omni_store_hash(omni_store_buf); }\nEXPORT uint32_t web_performance_dirty(void) { return omni_store_dirty; }\nEXPORT uint32_t web_performance_error(void) { return omni_store_error; }\n'
    browser += '\nEXPORT uint32_t web_drum_mask(uint32_t lane) { return lane<4 ? od_lanes[lane].mask : 0; }\nEXPORT uint32_t web_drum_hits(uint32_t lane) { return lane<4 ? od_hits[lane] : 0; }\nEXPORT uint32_t web_drum_step(void) { return od_step; }\nEXPORT uint32_t web_drum_busy(void) { return od_busy(); }\nEXPORT uint32_t web_live_count(void) { return om_live_count; }\nEXPORT uint32_t web_synth_active(void) { uint32_t n=0; for(uint32_t t=0;t<NTRK;t++) for(uint32_t v=0;v<NVOICE;v++) n+=trk[t].v[v].active!=0; return n; }\n'
    web.write_text(browser)
    app = STAGE / "firmware/src/fmini_app.c"
    text = app.read_text()
    edits = {
        '        cv_text_on(232 - text_w(&AF_S, FMINI_VERSION), 220, &AF_S, FMINI_VERSION, FA_CR, 0);': '        /* Replace the baked-in credit with a smaller shared credit. */\n        cv_rect(24, 66, 192, 23, FA_RGB(0, 0, 0));\n        fa_ctext(120, 71, &AF_S, "by Ruppert & P3dals", FA_CR);\n        cv_text_on(232 - text_w(&AF_S, FMINI_VERSION), 220, &AF_S, FMINI_VERSION, FA_CR, 0);',
        "    (void)fm1_input_note_edges();": "#ifdef OMNI_DESKTOP_PREVIEW\n    omni_keyboard(fm1_input_note_edges());\n#else\n    (void)fm1_input_note_edges();\n#endif",
        "static void fa_scene(void)": '#ifdef OMNI_DESKTOP_PREVIEW\n#include "omni_store.h"\n#include "omni_preview.h"\n#endif\n\nstatic void fa_scene(void)',
        "        fa_scene();": "        fa_scene();\n#ifdef OMNI_DESKTOP_PREVIEW\n        if (omni_page) omni_preview_draw();\n#endif",
        "    fa_buttons(pressed);": "#ifdef OMNI_DESKTOP_PREVIEW\n    if (omni_preview_input(pressed)) return;\n#endif\n    fa_buttons(pressed);",
        "    led_put(nl, panel.btn[B_ARP], TSEL->p[P_AMODE] != 0);": "#ifdef OMNI_DESKTOP_PREVIEW\n    led_put(nl, panel.btn[B_ARP], omni_page == OMNI_ARP);\n    led_put(nl, panel.btn[B_SEQ], omni_page == OMNI_SEQ);\n#else\n    led_put(nl, panel.btn[B_ARP], TSEL->p[P_AMODE] != 0);",
        "    led_put(nl, panel.btn[B_SEQ], fa_sq != 0u || fa_sc != 0u);": "    led_put(nl, panel.btn[B_SEQ], fa_sq != 0u || fa_sc != 0u);\n#endif",
        "    led_put(nl, panel.btn[B_PLAY], song.playing != 0u);": "#ifdef OMNI_DESKTOP_PREVIEW\n    led_put(nl, panel.btn[B_PLAY], os_running);\n#else\n    led_put(nl, panel.btn[B_PLAY], song.playing != 0u);\n#endif",
        "    c = fm1_in.notes | fa_sound_keys();": "    c = fm1_in.notes | fa_sound_keys();\n#ifdef OMNI_DESKTOP_PREVIEW\n    c = od_editing ? od_key_lights() : c | omni_sound_keys();\n#endif",
        "    uint32_t pressed = fm1_input_edges(0), k;": "#ifdef OMNI_DESKTOP_PREVIEW\n    omni_store_poll();\n#endif\n    uint32_t pressed = fm1_input_edges(0), k;",
        "    fa_primed = 1;": "#ifdef OMNI_DESKTOP_PREVIEW\n    omni_store_boot();\n#endif\n    fa_primed = 1;",
        "    sig = fa_signature();": "    sig = fa_signature();\n#ifdef OMNI_DESKTOP_PREVIEW\n    sig ^= os_revision * 16777619u;\n    sig ^= on_revision * 31u ^ on_source ^ od_revision;\n    sig ^= (uint32_t)omni_store_dirty << 29 ^ (uint32_t)omni_store_error << 30;\n#endif",
    }
    for before, after in edits.items():
        if text.count(before) != 1:
            raise SystemExit("Upstream integration point changed: " + before)
        text = text.replace(before, after)
    text = text.replace("        if (trk[i].p[P_VOICE] != V_POLY)\n            trk[i].p[P_VOICE] = V_MONO;", "        trk[i].p[P_VOICE] = V_MONO;", 1)
    anchor = "        song.g[G_DRREV] = (int16_t)best;\n        fmg_gdirty = 1;"
    if text.count(anchor) != 1:
        raise SystemExit("Upstream delay TAP integration point changed")
    text = text.replace(anchor, "        song.g[G_DRREV] = (int16_t)best;\n"
        "        if(song.g[G_DTIME]==7) dly_time_convert(1); /* TAP's ms -> synced division. */\n"
        "        fmg_gdirty = 1;", 1)
    anchor = "    fa_clk_apply();                                         /* MIDI CLOCK: the setting is the global CLK */"
    if text.count(anchor) != 1:
        raise SystemExit("Upstream panel clock integration point changed")
    # The ISR selects USB on Start. The panel mirrors it; only explicit edits
    # and boot settings write the mode, never every pass of the main loop.
    text = text.replace(anchor, "    fa_clk=(uint8_t)song.g[G_CLOCK]; /* Mirror USB auto-sync. */", 1)
    anchor = "    fa_cfg_load();"
    if text.count(anchor) != 1:
        raise SystemExit("Upstream saved clock integration point changed")
    text = text.replace(anchor, anchor + "\n    fa_clk_apply();", 1)
    app.write_text(text)
    # Both targets compile the same integration; only the hardware has an audio ISR.
    for path in (fx, seq, app):
        path.write_text(path.read_text().replace(
            "#ifdef OMNI_DESKTOP_PREVIEW",
            "#if defined(OMNI_DESKTOP_PREVIEW) || defined(OMNI_FIRMWARE)"))
    hardware = "--hardware" in sys.argv
    if hardware:
        shutil.copyfile(ROOT / "desktop/omni_hardware.h", STAGE / "firmware/src/omni_hardware.h")
        shutil.copyfile(ROOT / "desktop/omni_irq.h", STAGE / "firmware/hal/omni_irq.h")
        # Keep the GPIO scan out of the USB/timer function's register allocation.
        # input_budget.py accounts for BOTH functions under the original budget.
        inputs = STAGE / "firmware/hal/fm1_input.h"
        input_text = inputs.read_text()
        anchor = "static void fm1_input_tick(void)"
        if input_text.count(anchor) != 1:
            raise SystemExit("Upstream input scan integration point changed")
        inputs.write_text(input_text.replace(anchor, "static __attribute__((noinline)) void fm1_input_tick(void)"))
        ui = STAGE / "firmware/src/ui.c"
        ui_text = ui.read_text()
        anchor = "    busy = song.playing || chain_busy() || transport_req == 1u || seq_counting();"
        if ui_text.count(anchor) != 1:
            raise SystemExit("Upstream transport safety integration point changed")
        ui.write_text(ui_text.replace(anchor, "    busy = os_running || os_request == 1u || song.playing || chain_busy() || transport_req == 1u || seq_counting();"))
        engine = STAGE / "firmware/src/eng_fmini.c"
        engine_text = engine.read_text()
        anchor = "    memcpy(fmini_patch[tr], s, FG_SIZE);\n    RING_PUBLISH();\n    fmini_pgen[tr]++;"
        if engine_text.count(anchor) != 1:
            raise SystemExit("Upstream patch publication integration point changed")
        engine_text = engine_text.replace("static void fmini_set_patch(uint32_t tr, const uint8_t *v)", '#include "../hal/omni_irq.h"\nstatic void fmini_set_patch(uint32_t tr, const uint8_t *v)')
        engine.write_text(engine_text.replace(anchor, "    uint32_t saved = omni_audio_lock();\n" + anchor + "\n    omni_audio_unlock(saved);"))
        text = app.read_text().replace(
            '#include "omni_preview.h"', '#include "omni_preview.h"\n#include "omni_hardware.h"')
        text = text.replace("omni_keyboard(fm1_input_note_edges());", "omni_hw_keyboard(fm1_input_note_edges());")
        text = text.replace("if (omni_preview_input(pressed)) return;", "if (omni_hw_input(pressed)) return;")
        app.write_text(text)
    tests = ROOT / ".tools/preview-tests"
    tests.mkdir(exist_ok=True)
    run("cc", "-std=c11", "-Wall", "-Wextra", "-Idesktop", "desktop/tests/sequence_test.c", "-o", str(tests/"sequence"), cwd=ROOT)
    run(str(tests/"sequence"))
    run("cc", "-std=c11", "-Wall", "-Wextra", "-Idesktop", "desktop/tests/notes_test.c", "-o", str(tests/"notes"), cwd=ROOT)
    run(str(tests/"notes"))
    run("cc", "-O1", "-w", "-DOMNI_FIRMWARE=1" if hardware else "-DOMNI_DESKTOP_PREVIEW=1", "-I"+str(STAGE/"build/gen"), "-I"+str(STAGE/"firmware/hal"),
        "-I"+str(STAGE/"firmware/src"), "-I"+str(STAGE/"tests"),
        str(ROOT/"desktop/tests/preview_test.c"), "-lm", "-o", str(tests/"panel"))
    run(str(tests/"panel"), str(tests))
    run("cc", "-O1", "-w", "-DOMNI_FIRMWARE=1" if hardware else "-DOMNI_DESKTOP_PREVIEW=1", "-I"+str(STAGE/"build/gen"), "-I"+str(STAGE/"firmware/hal"),
        "-I"+str(STAGE/"firmware/src"), "-I"+str(STAGE/"tests"), str(ROOT/"desktop/tests/mono_test.c"), "-lm", "-o", str(tests/"mono"))
    run(str(tests/"mono"))
    run("cc", "-O1", "-w", "-DOMNI_FIRMWARE=1" if hardware else "-DOMNI_DESKTOP_PREVIEW=1", "-I"+str(STAGE/"build/gen"), "-I"+str(STAGE/"firmware/hal"),
        "-I"+str(STAGE/"firmware/src"), "-I"+str(STAGE/"tests"), str(ROOT/"desktop/tests/drums_test.c"), "-lm", "-o", str(tests/"drums"))
    run(str(tests/"drums"))
    run("cc", "-O1", "-w", "-DOMNI_FIRMWARE=1" if hardware else "-DOMNI_DESKTOP_PREVIEW=1",
        "-I"+str(STAGE/"build/gen"), "-I"+str(STAGE/"firmware/hal"),
        "-I"+str(STAGE/"firmware/src"), "-I"+str(STAGE/"tests"), str(ROOT/"desktop/tests/sync_test.c"), "-lm", "-o", str(tests/"sync"))
    run(str(tests/"sync"))
    run("cc", "-O1", "-w", "-DOMNI_FIRMWARE=1" if hardware else "-DOMNI_DESKTOP_PREVIEW=1",
        "-I"+str(STAGE/"build/gen"), "-I"+str(STAGE/"firmware/hal"),
        "-I"+str(STAGE/"firmware/src"), "-I"+str(STAGE/"tests"), str(ROOT/"desktop/tests/midi_sync_test.c"), "-lm", "-o", str(tests/"midi-sync"))
    run(str(tests/"midi-sync"))
    run("cc", "-O1", "-w", "-DOMNI_FIRMWARE=1" if hardware else "-DOMNI_DESKTOP_PREVIEW=1",
        "-I"+str(STAGE/"build/gen"), "-I"+str(STAGE/"firmware/hal"),
        "-I"+str(STAGE/"firmware/src"), "-I"+str(STAGE/"tests"), str(ROOT/"desktop/tests/fx_routing_test.c"), "-lm", "-o", str(tests/"fx-routing"))
    run(str(tests/"fx-routing"))
    run("cc", "-std=c11", "-Wall", "-Wextra", "-Idesktop", "-I"+str(STAGE/"firmware/src"),
        "desktop/tests/store_test.c", "-o", str(tests/"store"), cwd=ROOT)
    run(str(tests/"store"))
    if "--test-only" in sys.argv:
        return
    if hardware:
        unity = STAGE / "firmware/src/felucca.c"
        unity.write_text("#define OMNI_FIRMWARE 1\n" + unity.read_text())
        run("sh", "build.sh", "--board", "fm1", cwd=STAGE)
        run(sys.executable, "tests/target_budget.py", "build/felucca.dis", "tests/target_budget.txt", cwd=STAGE)
        run(sys.executable, str(ROOT/"desktop/tests/drum_budget.py"))
        run(sys.executable, str(ROOT/"desktop/tests/input_budget.py"))
        run(sys.executable, str(ROOT/"desktop/tests/midi_budget.py"))
        destination = ROOT / "build/hardware"
        destination.mkdir(parents=True, exist_ok=True)
        for package in (STAGE / "build").glob("*.fwsc"):
            shutil.copyfile(package, destination / ("omni-" + package.name))
        print("Hardware firmware ready:", destination)
        return
    env = dict(os.environ, EMU_OPT="-O2 -DOMNI_DESKTOP_PREVIEW=1", OUT=str(OUT))
    run("sh", "web/emu/build_wasi.sh", cwd=STAGE, env=env)
    worklet = OUT / "worklet.js"
    script = worklet.read_text()
    before = "          ex.web_nor_erase();"
    after = """          if (m.state) {
            const bytes = new Uint8Array(m.state.memory);
            const missing = bytes.byteLength - ex.memory.buffer.byteLength;
            if (missing > 0) ex.memory.grow(Math.ceil(missing / 65536));
            new Uint8Array(ex.memory.buffer).set(bytes);
            this.queue = m.state.queue;
            this.nextOk = m.state.nextOk;
          } else {
          ex.web_nor_erase();"""
    script = script.replace(before, after, 1).replace("          this.ex = ex;", "          }\n          this.ex = ex;", 1)
    script = script.replace("    async onMessage(m) {", """    snapshot() {
      return { memory: this.ex.memory.buffer.slice(0), queue: this.queue.map(m => ({...m})), nextOk: this.nextOk };
    }

    async onMessage(m) {""", 1)
    worklet.write_text(script)
    page = OUT / "index.html"
    html = page.read_text().replace("const STORE = \"fmini-emu-flash\"", "const STORE = \"omni-desktop-preview-flash\"")
    html = html.replace("</head>", "<style>header.nav nav{display:none}.preview-note{max-width:64em;margin:0 auto 16px;padding:12px;border:1px solid #e0752b;color:#ece4d0}</style></head>")
    html = html.replace("<main>", '<main><p class="preview-note"><strong>FMini-1 chord-directed sequence.</strong> SEQ cycles silent chord grid / slot options / progression. ARP cycles note sequence / note options / playback options. SELECT chooses the edit slot on SEQ, followed by START and LENGTH on the chord grid (ALGORITHM edits either), and the edit step on the main ARP view; ALGORITHM sets ARP steps OFF / ON / HOLD. Other ARP views use SELECT to focus a control. Slot options includes inversion, borrow, mode and ARP RESET / CONTINUE / ADAPT. Chord-grid K1-K4 edit Degree, Size (DYAD through 13TH), OMIT (OFF/3RD/5TH/BOTH), and Beats. K1-K4 edit their displayed options; ALGORITHM edits ROOT on slot options, K1 on other SEQ views, or the focused control on other ARP views. PLAY starts/stops both clocks. In CHORD mode, note count sets pattern length and pitches follow the chord. In ORIGINAL mode, REC and the keyboard record literal pitches; SELECT inserts rests or goes back, and holding REC clears. Hold HOME to toggle DRUMS: ALGORITHM chooses a lane, SELECT a slot, K1 edits its hit, K2 level, K3 tune, K4 decay. PRESET balances synth/drums (left/right), 32 clicks end to end. REC randomises that lane; white keys toggle its slots. Tap HOME for synth sound controls. Held live keys override the mono arp; drums play alongside. Stop playback and release keys; wait for SAVED before switching off. Chords, arp settings and recorded notes restore on power-on.</p>')
    html = html.replace("function loadNode(n, wasm, st)", "function loadNode(n, wasm, st, state)", 1)
    html = html.replace("master: masterValue }, [wasm]", "master: masterValue, state }, state ? [wasm, state.memory] : [wasm]", 1)
    html = html.replace("async function startWorklet(ac, wasm)", "async function startWorklet(ac, wasm, state)", 1)
    html = html.replace("await loadNode(n, wasm, { warned: false });", "await loadNode(n, wasm, { warned: false }, state);", 1)
    html = html.replace("  const timer = setInterval(() => {", "  const pump = () => {", 1)
    html = html.replace("  }, 8);\n  silent = { timer, node: n };", "  };\n  let timer = setInterval(pump, 8);\n  silent = { timer, node: n };\n  let waking = false;", 1)
    html = html.replace("  const wake = async () => {", "  const wake = async () => {\n    if (waking) return;\n    waking = true;", 1)
    html = html.replace('    if (ac.state !== "running") return;', '    if (ac.state !== "running") { waking = false; return; }', 1)
    html = html.replace("    node = null;\n    await startWorklet(ac, wasm);", """    const pending = [];
    const state = core.snapshot();
    node = { port: { postMessage: m => pending.push(m) } };
    try {
      await startWorklet(ac, wasm, state);
      for (const m of pending) node.port.postMessage(m);
    } catch (err) {
      node = n;
      for (const m of pending) core.onMessage(m);
      last = performance.now();
      timer = setInterval(pump, 8);
      silent = { timer, node: n };
      for (const t of ["pointerdown", "keydown", "touchstart"]) addEventListener(t, wake, true);
      console.warn("Audio activation failed; instrument state retained.", err);
      waking = false;
      return;
    }
    waking = false;""", 1)
    page.write_text(html)
    run("node", str(ROOT / "desktop/tests/smoke.mjs"))
    run("node", str(ROOT / "desktop/tests/handoff.mjs"))
    run("node", str(ROOT / "desktop/tests/persistence.mjs"))
    run("node", str(ROOT / "desktop/tests/drums.mjs"))
    print("Desktop preview ready:", OUT)


if __name__ == "__main__":
    main()
