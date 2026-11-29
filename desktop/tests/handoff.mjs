// SPDX-License-Identifier: GPL-3.0-only
// Exercise the actual silent-core -> AudioWorklet state handoff without browser audio policy.
import assert from 'node:assert/strict';
import fs from 'node:fs';
const script=fs.readFileSync(new URL('../../build/desktop/worklet.js',import.meta.url),'utf8');
const {FeluccaCore}=await import('data:text/javascript;base64,'+Buffer.from(script).toString('base64'));
const wasm=Uint8Array.from(fs.readFileSync(new URL('../../build/desktop/felucca.wasm',import.meta.url))).buffer;
async function core(state) {
  const c=new FeluccaCore(); const messages=[];
  c.port={postMessage:m=>messages.push(m)};
  await c.onMessage({type:'load',wasm:wasm.slice(0),master:700,state});
  assert(messages.some(m=>m.type==='ready'),JSON.stringify(messages));
  return c;
}
const out=[[new Float32Array(128),new Float32Array(128)]];
const silent=await core();
for(let i=0;i<1500;i++) silent.process([],out);
const time=silent.ex.web_now_ms(); assert(time>3030);
// The wake click is still queued when the new audio core takes over.
silent.onMessage({type:'buttons',mask:1<<9});
silent.onMessage({type:'buttons',mask:0});
const active=await core(silent.snapshot());
assert.equal(active.ex.web_now_ms(),time,'handoff must preserve device time instead of rebooting');
assert.equal(active.queue.length,2,'first button press/release must survive');
for(let i=0;i<40;i++) active.process([],out);
assert.equal(active.ex.web_preview_page(),1,'first SEQ click must open SEQ after handoff');
assert(active.ex.web_now_ms()<time+200,'handoff must not fast-forward through another splash');
// Preserve non-persisted configuration and note transport, not just flash sectors.
active.ex.web_enc(6,-5); for(let i=0;i<20;i++) active.process([],out);
active.ex.web_buttons(1<<10); for(let i=0;i<20;i++) active.process([],out);
active.ex.web_buttons(0); for(let i=0;i<20;i++) active.process([],out);
assert.equal(active.ex.web_playing(),1);
const restored=await core(active.snapshot());
assert.equal(restored.ex.web_playing(),1);
assert.equal(restored.ex.web_preview_page(),1);
assert.equal(restored.ex.web_now_ms(),active.ex.web_now_ms());
restored.process([],out);
assert(out[0].every(channel=>channel.every(Number.isFinite)));
console.log('Audio handoff: preserved clock/state/transport and first SEQ click; no second boot OK');
