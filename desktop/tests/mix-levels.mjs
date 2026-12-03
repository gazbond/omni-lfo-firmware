// SPDX-License-Identifier: GPL-3.0-only
// Repeatable output metering; run after desktop/build.py. No user NOR is read.
import fs from 'node:fs';

const wasm = fs.readFileSync(new URL('../../build/desktop/felucca.wasm', import.meta.url));
const run = (e, n) => { for (let i = 0; i < n; i++) e.web_render(1024); };
const turn = (e, role, delta) => { e.web_enc(role, delta); run(e, 1); };
const press = (e, button, blocks = 1) => {
  e.web_buttons(1 << button); run(e, blocks); e.web_buttons(0); run(e, 2);
};
async function boot() {
  const { instance: { exports: e } } = await WebAssembly.instantiate(wasm, {});
  e._initialize(); e.web_nor_erase(); e.web_master(700); e.web_boot(); run(e, 190);
  return e;
}
function meter() {
  let energy = 0, peak = 0, count = 0;
  return {
    take(e, blocks) {
      for (let i = 0; i < blocks; i++) {
        e.web_render(1024);
        for (const ptr of [e.web_out_l(), e.web_out_r()]) {
          for (const x of new Float32Array(e.memory.buffer, ptr, 1024)) {
            if (!Number.isFinite(x)) throw new Error('Non-finite audio');
            energy += x * x; peak = Math.max(peak, Math.abs(x)); count++;
          }
        }
      }
    },
    result() {
      const rms = Math.sqrt(energy / count);
      return { rms, peak, rmsDbFS: 20 * Math.log10(Math.max(rms, 1e-12)) };
    },
  };
}

const synth = [];
for (let preset = 0; preset < 200; preset++) {
  const e = await boot();
  if (preset) { turn(e, 2, preset); run(e, 50); }
  const m = meter();
  for (const note of [36, 60, 84]) {
    e.web_midi(0x90, note, 100); m.take(e, 22);
    e.web_midi(0x80, note, 0); run(e, 70);
  }
  synth.push({ preset, ...m.result() });
}
const drums = [];
for (const name of ['kick', 'snare', 'tom', 'shaker', 'kit']) {
  const e = await boot();
  press(e, 8); turn(e, 3, -128); turn(e, 1, -1); // One OFF arp step.
  press(e, 6, 26); // Hold HOME: DRUMS, centre balance, factory lane controls.
  for (let lane = 0; lane < 4; lane++) {
    if (name === 'kit' || name === ['kick', 'snare', 'tom', 'shaker'][lane]) {
      for (let slot = 0; slot < 16; slot++) {
        const hit = lane === 0 ? slot % 4 === 0 : lane === 1 ? slot === 4 || slot === 12 : lane === 2 ? slot === 10 : slot % 2 === 0;
        if (hit) turn(e, 3, 1);
        turn(e, 0, 1);
      }
    }
    if (lane < 3) turn(e, 1, 1);
  }
  press(e, 10); const m = meter(); m.take(e, 345);
  drums.push({ name, ...m.result() });
}
const sorted = [...synth].sort((a, b) => a.rms - b.rms);
console.log(JSON.stringify({
  fixture: '44.1 kHz, master 700/1023, centre mix; synth MIDI 36/60/84 velocity 100, 511 ms each; drums 8 seconds at 120 BPM. Stereo output RMS/peak, not perceptual loudness.',
  percentiles: [0, 10, 25, 50, 75, 90, 100].map(p => ({ percentile: p, ...sorted[Math.round(p * 199 / 100)] })),
  drums, synth,
}, null, 2));
