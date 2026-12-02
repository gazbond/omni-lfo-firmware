#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Guard newly outlined drum DSP, using the pinned native target-cost algorithm.

This complements (never replaces) the unchanged upstream DSP budget. Static
instruction estimates are not measurements of the physical audio deadline.
"""
import importlib.util
import json
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[2]
STAGE = ROOT / '.tools/desktop-source'
NAMES = ['od_mix', 'od_clock', 'inc_tune', 'od_busy']


def main():
    spec = importlib.util.spec_from_file_location('native_budget', STAGE / 'tests/target_budget.py')
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    module.FUNCS = NAMES
    functions = module.functions(STAGE / 'build/felucca.dis')
    report = {}
    for name in NAMES:
        if not functions.get(name):
            raise SystemExit(f'Drum DSP guard: required symbol {name} missing')
        stats = module.cost(functions[name])
        calls = []
        for _, instruction in functions[name]:
            if instruction.startswith('call'):
                match = re.search(r'<([A-Za-z_][A-Za-z_0-9.]*)\s*:', instruction)
                if not match:
                    raise SystemExit(f'Drum DSP guard: unrecognised/indirect call: {instruction}')
                calls.append(match[1])
        report[name] = {key: stats[key] for key in ('cost', 'insns', 'call')}
        report[name]['targets'] = sorted(set(calls))
        report[name]['calls_total'] = len(calls)
    if '--report' in sys.argv:
        print(json.dumps(report, indent=2))
        return
    baseline = json.loads((ROOT / 'desktop/tests/drum_budget.json').read_text())
    for name, result in report.items():
        allowed = baseline[name]
        for key in ('cost', 'insns'):
            if result[key] > allowed[key] * 1.10:
                raise SystemExit(f'Drum DSP guard: {name} {key} {result[key]} exceeds baseline {allowed[key]} +10%')
        for key in ('call', 'calls_total'):
            if result[key] > allowed[key]:
                raise SystemExit(f'Drum DSP guard: {name} gained {key}: {result[key]} > {allowed[key]}')
        if set(result['targets']) - set(allowed['targets']):
            raise SystemExit(f'Drum DSP guard: {name} gained an unbudgeted callee: {result["targets"]}')
        print(f'Drum DSP guard: {name}: cost {result["cost"]}, instructions {result["insns"]}, calls {result["calls_total"]} OK')


if __name__ == '__main__':
    main()
