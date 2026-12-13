// SPDX-License-Identifier: GPL-3.0-only
// A power cycle creates a fresh WASM instance, transferring only simulated NOR.
import assert from 'node:assert/strict';
import fs from 'node:fs';
const wasm=fs.readFileSync(new URL('../../build/desktop/felucca.wasm',import.meta.url));
async function boot(nor) {
  const {instance:{exports:e}}=await WebAssembly.instantiate(wasm,{});
  e._initialize(); e.web_nor_erase();
  if(nor) new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size()).set(nor);
  e.web_boot();
  for(let i=0;i<190;i++) e.web_render(1024);
  return e;
}
const run=(e,blocks)=>{for(let i=0;i<blocks;i++) e.web_render(1024);};
const press=(e,b)=>{e.web_buttons(1<<b);run(e,1);e.web_buttons(0);run(e,1);};
const turn=(e,r,n)=>{e.web_enc(r,n);run(e,1);};
const flash=e=>new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size()).slice();
const e=await boot();
press(e,9); turn(e,0,8); turn(e,1,4); // focus START and choose slot 5
turn(e,0,1); turn(e,1,-1); // LENGTH 3
turn(e,0,1); turn(e,3,2); turn(e,4,4); turn(e,5,3); // degree III, 13TH, OMIT BOTH
press(e,9); turn(e,6,2); // CONTINUE
press(e,9); turn(e,3,5); turn(e,4,1); turn(e,5,7); turn(e,6,-3); // key, minor, BPM, transpose
press(e,8); turn(e,3,-11); turn(e,4,3); turn(e,5,20); turn(e,6,2); // notes, rate, gate, order
press(e,8); turn(e,5,-5); turn(e,6,7); // low/high
press(e,8); turn(e,6,1); turn(e,5,1); turn(e,3,-128); // loop CONTINUE, ORIGINAL, slow playback
press(e,11);
for(const note of [61,66]) {e.web_midi(0x90,note,100);run(e,1);e.web_midi(0x80,note,0);run(e,1);}
press(e,11); assert.equal(e.web_recording(),0);
const expected=e.web_performance_hash();
// Idle save must also work while a normal instrument page is open.
press(e,6); run(e,400);
assert.equal(e.web_performance_dirty(),0); assert.equal(e.web_performance_error(),0);
const saved=flash(e);
const restored=await boot(saved);
assert.equal(restored.web_performance_hash(),expected,'all chords, arp settings and original notes survive power cycle');
assert.equal(restored.web_playing(),0,'power-on never resumes transport');
press(restored,10); assert.equal(restored.web_note_pitch(),61,'restored ORIGINAL take plays its first recorded pitch');
press(restored,10);
// Changes made while running remain pending; persistence must never erase flash then.
press(restored,8); turn(restored,3,1); press(restored,10);
const before=flash(restored); run(restored,300);
assert.deepEqual(flash(restored).slice(0xBA000,0xBC000),before.slice(0xBA000,0xBC000));
assert.equal(restored.web_performance_dirty(),1);
press(restored,10); run(restored,400);
const secondHash=restored.web_performance_hash();
assert.equal(restored.web_performance_dirty(),0);
const second=flash(restored);
const again=await boot(second); assert.equal(again.web_performance_hash(),secondHash);
// Losing the newer commit header simulates power loss: the old record still loads.
const dv=new DataView(second.buffer);
const newer=dv.getUint32(0xBA000+8,true)>dv.getUint32(0xBB000+8,true) ? 0xBA000 : 0xBB000;
second.fill(255,newer,newer+32);
const fallback=await boot(second); assert.equal(fallback.web_performance_hash(),expected);
console.log('WASM persistence: fresh-instance power cycles, recorded take, stopped boot, deferred saves and A/B fallback OK');
