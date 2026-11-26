#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Build the pinned FMini-1 desktop UI preview without changing upstream files."""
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
    shutil.copyfile(ROOT / "desktop/omni_preview.h", STAGE / "firmware/src/omni_preview.h")
    app = STAGE / "firmware/src/fmini_app.c"
    text = app.read_text()
    edits = {
        "static void fa_scene(void)": '#ifdef OMNI_DESKTOP_PREVIEW\n#include "omni_preview.h"\n#endif\n\nstatic void fa_scene(void)',
        "        fa_scene();": "        fa_scene();\n#ifdef OMNI_DESKTOP_PREVIEW\n        if (omni_page) omni_preview_draw();\n#endif",
        "    fa_buttons(pressed);": "#ifdef OMNI_DESKTOP_PREVIEW\n    if (omni_preview_input(pressed)) return;\n#endif\n    fa_buttons(pressed);",
        "    led_put(nl, panel.btn[B_ARP], TSEL->p[P_AMODE] != 0);": "#ifdef OMNI_DESKTOP_PREVIEW\n    led_put(nl, panel.btn[B_ARP], omni_page == OMNI_HARP);\n    led_put(nl, panel.btn[B_SEQ], omni_page == OMNI_SEQ || omni_page == OMNI_BUILD);\n#else\n    led_put(nl, panel.btn[B_ARP], TSEL->p[P_AMODE] != 0);",
        "    led_put(nl, panel.btn[B_SEQ], fa_sq != 0u || fa_sc != 0u);": "    led_put(nl, panel.btn[B_SEQ], fa_sq != 0u || fa_sc != 0u);\n#endif",
    }
    for before, after in edits.items():
        if text.count(before) != 1:
            raise SystemExit("Upstream integration point changed: " + before)
        text = text.replace(before, after)
    app.write_text(text)
    tests = ROOT / ".tools/preview-tests"
    tests.mkdir(exist_ok=True)
    run("cc", "-O1", "-w", "-DOMNI_DESKTOP_PREVIEW=1", "-I"+str(STAGE/"build/gen"),
        "-I"+str(STAGE/"firmware/src"), "-I"+str(STAGE/"tests"),
        str(ROOT/"desktop/tests/preview_test.c"), "-lm", "-o", str(tests/"panel"))
    run(str(tests/"panel"), str(tests))
    if "--test-only" in sys.argv:
        return
    env = dict(os.environ, EMU_OPT="-O2 -DOMNI_DESKTOP_PREVIEW=1", OUT=str(OUT))
    run("sh", "web/emu/build_wasi.sh", cwd=STAGE, env=env)
    page = OUT / "index.html"
    html = page.read_text().replace("const STORE = \"fmini-emu-flash\"", "const STORE = \"omni-desktop-preview-flash\"")
    html = html.replace("</head>", "<style>header.nav nav{display:none}.preview-note{max-width:64em;margin:0 auto 16px;padding:12px;border:1px solid #e0752b;color:#ece4d0}</style></head>")
    html = html.replace("<main>", '<main><p class="preview-note"><strong>FMini-1 desktop UI preview.</strong> Play the synth normally. ARP opens Harp; SEQ opens Chord Steps; REC opens the builder. These new screens edit preview values only: chord playback, harp generation and the second synth are not implemented.</p>')
    page.write_text(html)
    run("node", str(ROOT / "desktop/tests/smoke.mjs"))
    print("Desktop preview ready:", OUT)


if __name__ == "__main__":
    main()
