#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Count the outlined GPIO scan AND timer against the unchanged native budget.

Inlining the scan into USB/timer polling makes the target compiler's register
allocation and conservative loop-span estimate unstable as unrelated globals
move. Outlining must not hide work from the native timer's cost guard.
"""
import importlib.util
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[2]
STAGE = ROOT / '.tools/desktop-source'


def main():
    spec = importlib.util.spec_from_file_location('native_budget', STAGE / 'tests/target_budget.py')
    native = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(native)
    native.FUNCS = ['fm1_timer5_irq', 'fm1_input_tick']
    functions = native.functions(STAGE / 'build/felucca.dis')
    for name in native.FUNCS:
        if not functions.get(name):
            raise SystemExit(f'Input scan guard: required symbol {name} missing')
    calls = [text for _, text in functions['fm1_timer5_irq']
             if text.startswith('call') and re.search(r'<fm1_input_tick\s*:', text)]
    if len(calls) != 1:
        raise SystemExit('Input scan guard: timer must call the scan exactly once')
    allowed = {'fm1__sr_bits', 'fm1__anim_frame'}
    for _, text in functions['fm1_input_tick']:
        if text.startswith('call'):
            match = re.search(r'<([A-Za-z_][A-Za-z_0-9.]*)\s*:', text)
            if not match or match[1] not in allowed:
                raise SystemExit(f'Input scan guard: unbudgeted callee: {text}')
    budgets = dict(line.split() for line in (STAGE / 'tests/target_budget.txt').read_text().splitlines()
                   if line.strip() and not line.startswith('#'))
    budget = int(budgets['fm1_timer5_irq'])
    stats = {name: native.cost(functions[name]) for name in native.FUNCS}
    combined = sum(value['cost'] for value in stats.values())
    if combined > budget * (1 + native.TOL):
        raise SystemExit(f'Input scan guard: combined cost {combined} exceeds native {budget} +10%')
    print(f'Input scan guard: timer {stats["fm1_timer5_irq"]["cost"]} + '
          f'scan {stats["fm1_input_tick"]["cost"]} = {combined}; native budget {budget} +10% OK')


if __name__ == '__main__':
    main()
