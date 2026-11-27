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

const {instance} = await WebAssembly.instantiate(wasm,{});
const e=instance.exports;
e._initialize(); e.web_nor_erase(); e.web_master(700); e.web_boot();
for(let i=0;i<180;i++) e.web_render(1024);
function press(button) { e.web_buttons(1<<button); e.web_render(1024); e.web_buttons(0); e.web_render(1024); }
function turn(role,n) { e.web_enc(role,n); e.web_render(1024); }
press(9); // SEQ
turn(0,-2); // SELECT first chord slot
press(9); turn(0,2); turn(1,3); // slot options: six-note voicing
press(9); press(9); // global options, then main grid
turn(5,-3); // first step = one beat
turn(6,-6); // two-step loop
press(10); // PLAY without any keyboard note
assert.equal(e.web_playing(),1);
assert.equal(e.web_chord_step(),0);
assert.equal(e.web_chord_voices(),6,'six chord notes must sound together');
assert.equal(e.web_harp_voices(),1,'mono harp must run automatically with PLAY');
assert.equal(e.web_sound_matches_main(),3,'SEQ and ARP must use the main sound');
let peak=0;
for(let i=0;i<24;i++) {
  e.web_render(1024);
  for(const sample of new Float32Array(e.memory.buffer,e.web_out_l(),1024)) {
    assert(Number.isFinite(sample)); peak=Math.max(peak,Math.abs(sample));
  }
}
assert(peak>0.001,'PLAY must make sound without keyboard input');
assert.equal(e.web_chord_step(),1,'audio clock must advance the step');
assert.equal(e.web_chord_voices(),3,'second step uses its own triad');
assert(e.web_harp_plucks()>2,'LFO must keep plucking while the chord sequence advances');
press(6); turn(2,1); // HOME, then select another main-instrument preset
assert.equal(e.web_playing(),1,'main preset changes must preserve the sequence clock');
assert.equal(e.web_sound_matches_main(),3,'both parts must follow the new main preset');
// Live-key ownership is independent from sequence stop (same pitch C4 in Am).
e.web_midi(0x90,60,100); e.web_render(1024);
press(10);
assert.equal(e.web_playing(),0);
assert.equal(e.web_chord_voices(),0,'STOP must release all chord gates');
assert.equal(e.web_harp_voices(),0,'STOP must release the automatic harp');
assert.equal(e.web_live_voices(),1,'STOP must not cut the same-pitch live key');
e.web_midi(0x80,60,0); e.web_render(1024);
assert.equal(e.web_live_voices(),0);
for(let i=0;i<220;i++) e.web_render(1024);
const tail=new Float32Array(e.memory.buffer,e.web_out_l(),1024);
assert(Math.max(...tail.map(Math.abs))<0.001,'stopped instrument must decay to silence');
console.log('WASM sequence: PLAY audio, six-note voicing, per-step duration, advance and STOP cleanup OK');
