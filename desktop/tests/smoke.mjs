// SPDX-License-Identifier: GPL-3.0-only
// Verify the compiled instrument boots and UI previews preserve live synthesis.
import assert from 'node:assert/strict';
import fs from 'node:fs';

const wasm = fs.readFileSync(new URL('../../build/desktop/felucca.wasm', import.meta.url));
async function instrument(pageButton) {
  const { instance } = await WebAssembly.instantiate(wasm, {});
  const e = instance.exports;
  e._initialize(); e.web_nor_erase(); e.web_master(700); e.web_boot();
  for (let i = 0; i < 180; i++) e.web_render(1024);
  e.web_buttons(pageButton === null ? 0 : 1 << pageButton);
  for (let i = 0; i < 10; i++) e.web_render(128);
  e.web_buttons(0);
  for (let i = 0; i < 10; i++) e.web_render(128);
  assert.equal(e.web_playing(), 0, 'preview must not start transport');
  e.web_midi(0x90, 60, 100);
  const audio = [];
  for (let i = 0; i < 60; i++) {
    e.web_render(128);
    audio.push(...new Float32Array(e.memory.buffer, e.web_out_l(), 128));
  }
  e.web_midi(0x80, 60, 0);
  for (let i = 0; i < 180; i++) e.web_render(1024);
  const tail = new Float32Array(e.memory.buffer, e.web_out_l(), 128);
  assert(tail.every(Number.isFinite), 'release must remain finite');
  assert(audio.every(Number.isFinite), 'audio must remain finite');
  assert(Math.max(...audio.map(Math.abs)) > 0.001, 'live synth must produce audio');
  return audio;
}
const baseline = await instrument(null);
for (const [page, button] of [['ARP', 8], ['SEQ', 9]]) {
  assert.deepEqual(await instrument(button), baseline, `${page} preview must preserve live synthesis`);
}
console.log('WASM desktop smoke: boot, live audio, note release, ARP/SEQ audio parity OK');
