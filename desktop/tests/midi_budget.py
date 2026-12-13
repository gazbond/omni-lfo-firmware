#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Count the outlined Omni scheduler and MIDI cleanup with the native audio ISR.

Outlining must not hide work from the existing interrupt budget. This complements
both the unchanged upstream check and the separate drum/input guards. These are
static regression estimates, not physical deadline measurements.
"""
import importlib.util
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
STAGE = ROOT / '.tools/desktop-source'
NAMES = ['fm1_alnk0_irq', 'omni_audio_block', 'omni_midi_poll',
         'omni_midi_chord', 'omni_midi_drum', 'omni_midi_put', 'omni_midi_off',
         'omni_seq_on', 'omni_seq_off', 'os_tick_units']


def main():
    spec = importlib.util.spec_from_file_location('native_budget', STAGE / 'tests/target_budget.py')
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    module.FUNCS = NAMES
    functions = module.functions(STAGE / 'build/felucca.dis')
    for name in NAMES[:3] + ['os_tick_units', 'omni_midi_chord']:
        if not functions.get(name):
            raise SystemExit(f'MIDI scheduler guard: required symbol {name} missing')
    total = 0
    for name in NAMES:
        if functions.get(name):
            value = module.cost(functions[name])['cost']
            total += value
            print(f'MIDI scheduler guard: {name}: {value}')
    budgets = {}
    for line in (STAGE / 'tests/target_budget.txt').read_text().splitlines():
        fields = line.split()
        if len(fields) == 2 and not line.startswith('#'):
            budgets[fields[0]] = int(fields[1])
    limit = budgets['fm1_alnk0_irq']
    if total > limit * (1 + module.TOL):
        raise SystemExit(f'MIDI scheduler guard: combined cost {total} exceeds original {limit} +10%')
    print(f'MIDI scheduler guard: combined cost {total}, original budget {limit} +10% OK')


if __name__ == '__main__':
    main()
