#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Render static drum UI proposals with the existing firmware graphics code."""
from pathlib import Path
import subprocess
import tempfile
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
STAGE = ROOT / '.tools/desktop-source'
OUTPUT = ROOT / 'docs/proposals/drums'
SCREENS = [
    ('synth-home', 'SYNTH - HOME', 'Hold HOME to open drums'),
    ('drums-kick-edit', 'DRUMS - KICK, SLOT 1', 'ALGORITHM selects lane; SELECT selects slot'),
    ('drums-snare-edit', 'DRUMS - SNARE, SLOT 9', 'K1 toggles the selected slot'),
    ('drums-kick-randomised', 'DRUMS - KICK RANDOMISED', 'REC changes kick slots only; other lanes stay'),
]


def main():
    if not (STAGE / 'build/gen/ui_fonts.h').is_file():
        raise SystemExit('Run python desktop/build.py --test-only first (source tools/dev-env.sh).')
    OUTPUT.mkdir(parents=True, exist_ok=True)
    font_file = ROOT / 'upstream/fmini-1/assets/fonts/InterTight[wght].ttf'
    font = ImageFont.truetype(str(font_file), 20)
    small = ImageFont.truetype(str(font_file), 16)
    sheet = Image.new('RGB', (1024, 1180), '#11120f')
    caption = ImageDraw.Draw(sheet)
    caption.text((24, 18), 'PROPOSED SCREENS - NOT YET IMPLEMENTED', font=font, fill='#e99544')
    with tempfile.TemporaryDirectory(prefix='omni-drums-ui-') as scratch:
        binary = Path(scratch) / 'drums-preview'
        subprocess.run([
            'cc', '-O1', '-w', '-DOMNI_DESKTOP_PREVIEW=1',
            '-I' + str(STAGE / 'build/gen'), '-I' + str(STAGE / 'firmware/hal'),
            '-I' + str(STAGE / 'firmware/src'), '-I' + str(STAGE / 'tests'),
            str(ROOT / 'desktop/prototypes/drums_preview.c'), '-lm', '-o', str(binary),
        ], check=True)
        subprocess.run([str(binary), scratch], check=True)
        for i, (name, title, hint) in enumerate(SCREENS):
            with Image.open(Path(scratch) / (name + '.ppm')) as screen:
                if screen.size != (240, 240):
                    raise SystemExit('Unexpected framebuffer size')
                screen.save(OUTPUT / (name + '.png'))
                x, y = 24 + (i % 2) * 512, 60 + (i // 2) * 550
                caption.text((x, y), title, font=font, fill='#eee6d6')
                sheet.paste(screen.resize((480, 480), Image.Resampling.NEAREST), (x, y + 32))
                caption.text((x, y + 518), hint, font=small, fill='#b7b6ac')
    caption.text((24, 1160), 'View switching keeps both parts running. PLAY stops/starts both.',
                 font=small, fill='#e99544')
    sheet.save(OUTPUT / 'overview.png')
    print('Saved proposed screens to', OUTPUT)


if __name__ == '__main__':
    main()
