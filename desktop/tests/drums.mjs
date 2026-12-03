// SPDX-License-Identifier: GPL-3.0-only
import assert from 'node:assert/strict';
import fs from 'node:fs';
const wasm=fs.readFileSync(new URL('../../build/desktop/felucca.wasm',import.meta.url));
const run=(e,n)=>{for(let i=0;i<n;i++)e.web_render(1024);};
async function boot(nor) {
 const {instance:{exports:e}}=await WebAssembly.instantiate(wasm,{});e._initialize();e.web_nor_erase();
 if(nor)new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size()).set(nor);
 e.web_boot();run(e,190);return e;
}
const press=(e,b)=>{e.web_buttons(1<<b);run(e,1);e.web_buttons(0);run(e,1);};
const hold=(e,b)=>{e.web_buttons(1<<b);run(e,26);e.web_buttons(0);run(e,2);};
const turn=(e,r,d)=>{e.web_enc(r,d);run(e,1);};
const flash=e=>new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size()).slice();
const e=await boot();hold(e,6);assert.equal(e.web_preview_page(),3);
for(let lane=0;lane<4;lane++) {
 turn(e,3,1); // first slot on; all four hit together
 if(lane<3)turn(e,1,1); // ALGORITHM selects next lane
}
assert.deepEqual([0,1,2,3].map(i=>e.web_drum_mask(i)),[1,1,1,1]);
const beforeMix=e.web_performance_hash();turn(e,2,8); // Balance 96: both buses remain audible.
assert.notEqual(e.web_performance_hash(),beforeMix);
assert.deepEqual([0,1,2,3].map(i=>e.web_drum_mask(i)),[1,1,1,1]);
const hash=e.web_performance_hash();press(e,10);assert.equal(e.web_playing(),1);
for(let i=0;i<4;i++)assert.equal(e.web_drum_hits(i),1);
let peak=0;
for(let i=0;i<120;i++){
 e.web_render(1024);assert(e.web_synth_active()<=1);
 for(const x of new Float32Array(e.memory.buffer,e.web_out_l(),1024)){assert(Number.isFinite(x));peak=Math.max(peak,Math.abs(x));}
}
assert(peak>0.005 && peak<0.999,'combined audio is audible and unclipped at test settings');
e.web_midi(0x90,60,100);run(e,3);assert.equal(e.web_live_count(),1);assert.equal(e.web_synth_active(),1);
e.web_midi(0x90,64,100);run(e,3);assert.equal(e.web_live_count(),2);assert.equal(e.web_synth_active(),1);
e.web_midi(0x80,60,0);e.web_midi(0x80,64,0);run(e,3);assert.equal(e.web_live_count(),0);
const hits=e.web_drum_hits(0);hold(e,6);assert.equal(e.web_preview_page(),0);run(e,100);assert(e.web_drum_hits(0)>hits);
hold(e,6);assert.equal(e.web_preview_page(),3);
const others=[0,1,2].map(i=>e.web_drum_mask(i));hold(e,11); // REC randomises once, does not start recording
assert.equal(e.web_recording(),0);assert(e.web_drum_mask(3));
assert.deepEqual([0,1,2].map(i=>e.web_drum_mask(i)),others);
press(e,10);assert.equal(e.web_drum_busy(),0);run(e,400);
assert.equal(e.web_performance_dirty(),0);
const storedHash=e.web_performance_hash(),nor=flash(e),b=await boot(nor);
assert.equal(b.web_performance_hash(),storedHash);assert.equal(b.web_playing(),0);
assert.equal(b.web_preview_page(),0);
// A real version-1 commit: preserve its settings and initialise empty drums.
const {instance:{exports:t}}=await WebAssembly.instantiate(wasm,{});t._initialize();t.web_nor_erase();
const bytes=new Uint8Array(t.memory.buffer,t.web_nor(),t.web_nor_size());bytes.set(nor);
const view=new DataView(bytes.buffer,bytes.byteOffset,bytes.byteLength);
const base=view.getUint32(0xBA008,true)>view.getUint32(0xBB008,true)?0xBA000:0xBB000;
const payload=bytes.slice(base+256,base+256+872);payload[4]=1;payload[6]=872&255;payload[7]=872>>8;
function crc(a){let c=0xffffffff;for(const v of a){c^=v;for(let i=0;i<8;i++)c=(c>>>1)^((c&1)?0xedb88320:0);}return (~c)>>>0;}
bytes.fill(255,0xBA000,0xBC000);bytes.set(payload,0xBA100);
view.setUint32(0xBA000,0x554c4546,true);view.setUint16(0xBA004,23,true);view.setUint16(0xBA006,0,true);
view.setUint32(0xBA008,1,true);view.setUint32(0xBA00C,872,true);view.setUint32(0xBA010,crc(payload),true);
view.setUint32(0xBA01C,crc(bytes.slice(0xBA000,0xBA01C)),true);
const migrated=await boot(bytes.slice());assert.deepEqual([0,1,2,3].map(i=>migrated.web_drum_mask(i)),[0,0,0,0]);
assert.equal(migrated.web_playing(),0);
console.log(`WASM drums: hold HOME, four voices, mono arbitration, randomisation, V4 mix power cycle and V1 migration OK (peak ${peak.toFixed(3)})`);

// Dense, maximum-level drums at centre and full drum balance stay bounded.
const stress=await boot();hold(stress,6);
for(let lane=0;lane<4;lane++) {
 turn(stress,4,200);turn(stress,6,200);
 for(let slot=0;slot<16;slot++){turn(stress,3,1);turn(stress,0,1);}
 if(lane<3)turn(stress,1,1);
}
press(stress,10);let stressPeak=0;
for(let balance=0;balance<2;balance++) {
 if(balance)turn(stress,2,128);
 for(let block=0;block<500;block++) {
  stress.web_render(1024);
  for(const x of new Float32Array(stress.memory.buffer,stress.web_out_l(),1024)) {
   assert(Number.isFinite(x));stressPeak=Math.max(stressPeak,Math.abs(x));
  }
 }
}
assert(stressPeak>0.01 && stressPeak<0.999,'maximum drum levels/decays remain unclipped at centre and full drums');
press(stress,10);console.log(`WASM mix stress: dense four-lane patterns, maximum level/decay, peak ${stressPeak.toFixed(3)}`);
