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
press(9); // SEQ: silent chord timeline
turn(5,-3); // K3: one beat for first chord
turn(6,-6); // K4: two chord slots
press(8); // ARP
turn(3,-11); // K1: five-event pattern
turn(4,-4); // K2: quarter-note rate (straight/T pairs)
turn(5,63); // K3: long gate, for observing each scheduled note
press(10);
assert.equal(e.web_playing(),1);
assert.equal(e.web_chord_voices(),0,'chord progression must be silent');
assert.equal(e.web_note_voices(),1,'only the native note sequence sounds');
assert.equal(e.web_note_pitch(),48);
assert.equal(e.web_sound_matches_main(),1);
let peak=0;
for(let i=0;i<24;i++) {
  e.web_render(1024);
  for(const sample of new Float32Array(e.memory.buffer,e.web_out_l(),1024)) {
    assert(Number.isFinite(sample)); peak=Math.max(peak,Math.abs(sample));
  }
}
assert(peak>0.001,'native ARP must make sound without live keys');
assert.equal(e.web_chord_step(),1);
assert.equal(e.web_note_step(),1);
assert.equal(e.web_note_pitch(),60,'second event resolves against new Am: A-C-E');
press(6); turn(2,1); // main preset change during transport
assert.equal(e.web_playing(),1);
assert.equal(e.web_sound_matches_main(),1);
e.web_midi(0x90,60,100); e.web_render(1024); press(10);
assert.equal(e.web_playing(),0);
assert.equal(e.web_note_voices(),0);
assert.equal(e.web_live_voices(),1,'STOP must preserve a live same-pitch key');
e.web_midi(0x80,60,0); e.web_render(1024);
press(11); assert.equal(e.web_recording(),0,'REC is inactive outside ORIGINAL ARP');
press(8); press(8); press(8); // playback options
turn(5,1); // K3: ORIGINAL
press(11); assert.equal(e.web_recording(),1);
for(const note of [61,66]) {
  e.web_midi(0x90,note,100); e.web_render(1024);
  e.web_midi(0x80,note,0); e.web_render(1024);
}
turn(0,1); turn(0,-1); // insert rest, then native back/delete
press(11); assert.equal(e.web_recording(),0);
press(9); press(9); // chord slot options
turn(5,1); // K3 CHORD -> REST
press(9); turn(3,11); // progression key: B
press(10);
assert.equal(e.web_note_pitch(),61,'ORIGINAL ignores chord key and REST');
assert.equal(e.web_chord_voices(),0);
press(10);
press(8); press(11); assert.equal(e.web_recording(),1);
press(9); assert.equal(e.web_recording(),0,'leaving ARP disarms recording');
for(let i=0;i<220;i++) e.web_render(1024);
const tail=new Float32Array(e.memory.buffer,e.web_out_l(),1024);
assert(tail.every(Number.isFinite));
assert(Math.max(...tail.map(Math.abs))<0.001,'STOP must decay to silence');
console.log('WASM: silent chords, native ARP audio, chord-boundary pitches, ORIGINAL REC independence and STOP OK');
