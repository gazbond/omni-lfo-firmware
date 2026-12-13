#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Publish the panel tests' current framebuffers as the repository screenshot gallery."""
from pathlib import Path
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parent.parent
CAPTURES = [
    (100, 'seq/chord-grid', 'SEQ: chord grid'),
    (112, 'seq/loop-settings', 'SEQ: Start / Length / OMIT'),
    (101, 'seq/slot-options-adapt', 'SEQ: slot options / ADAPT'),
    (102, 'seq/progression', 'SEQ: progression'),
    (103, 'arp/note-sequence', 'ARP: note sequence / ORIGINAL'),
    (104, 'arp/note-options', 'ARP: note options / CHORD'),
    (105, 'arp/playback-original', 'ARP: playback / ORIGINAL'),
    (108, 'seq/slot-options-reset', 'SEQ: slot options / RESET'),
    (106, 'seq/slot-options-continue', 'SEQ: slot options / CONTINUE'),
    (109, 'seq/root-capture', 'SEQ: root capture'),
    (110, 'arp/playback-loop-reset', 'ARP: loop / RESET'),
    (107, 'arp/playback-loop-continue', 'ARP: loop / CONTINUE'),
    (111, 'drums/editor', 'DRUMS: four lanes / REC randomise'),
]


def main():
    source = ROOT / '.tools/preview-tests'
    output = ROOT / 'docs/screenshots'
    missing = [source / f'fa_{number}.ppm' for number, _, _ in CAPTURES
               if not (source / f'fa_{number}.ppm').is_file()]
    if missing:
        raise SystemExit('Run python desktop/build.py --test-only first; missing: ' + str(missing[0]))
    sheet = Image.new('RGB', (720, ((len(CAPTURES)+2)//3)*265), (20, 20, 20))
    labels = ImageDraw.Draw(sheet)
    for index, (number, name, label) in enumerate(CAPTURES):
        with Image.open(source / f'fa_{number}.ppm') as frame:
            if frame.size != (240, 240):
                raise SystemExit(f'Unexpected framebuffer size: {frame.size}')
            target = output / (name + '.png')
            target.parent.mkdir(parents=True, exist_ok=True)
            frame.save(target)
            x, y = index % 3 * 240, index // 3 * 265
            labels.text((x + 5, y + 5), label, fill=(240, 230, 210))
            sheet.paste(frame, (x, y + 25))
    sheet.save(output / 'overview.png')
    print(f'Saved {len(CAPTURES)} current captures and overview to {output}')


if __name__ == '__main__':
    main()
