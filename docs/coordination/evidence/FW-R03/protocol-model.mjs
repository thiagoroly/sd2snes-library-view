// Isolated host model; not firmware. Run: node protocol-model.mjs
import assert from 'node:assert/strict';
class Model {
  token=0; owner='none'; active=false; seq=0; state='closed'; commit=0; nonce=0;
  open(nonce) { this.invalidate(); this.owner='LB'; this.active=true; this.token=(this.token+1)>>>0 || 1; this.nonce=nonce; this.seq=0; this.state='idle'; return this.token; }
  invalidate() { this.active=false; this.owner='none'; this.state='closed'; this.commit=0; }
  request(token, seq, op) {
    if(!this.active || token!==this.token || seq!==((this.seq+1)&255)) return false;
    if(this.state==='busy' && op!=='cancel' && op!=='close') return false;
    this.commit=0; this.seq=seq;
    if(op==='close'){this.invalidate();return true;}
    this.state=op==='cancel'?'cancelled':'busy'; this.commit=op==='cancel'?1:0;return true;
  }
  finish(count){if(!this.active || this.state!=='busy')return false; if(count>32){this.state='bad';this.commit=1;return false;}this.state='done';this.commit=1;return true;}
  accept(token,seq,nonce){return this.active&&this.owner==='LB'&&this.token===token&&this.seq===seq&&this.nonce===nonce&&this.state==='done'&&this.commit===1;}
}
const m=new Model();let t=m.open(123);
assert(!m.request(t+1,1,'titles'));assert(m.request(t,1,'titles'));assert(!m.accept(t,1,123));
assert(!m.request(t,2,'titles'));assert(m.finish(10));assert(m.accept(t,1,123));assert(!m.accept(t,1,124));
for(let i=2;i<=256;i++){assert(m.request(t,i&255,'titles'));assert(m.finish(0));}
assert(m.accept(t,0,123));assert(m.request(t,1,'titles'));assert(m.request(t,2,'cancel'));assert(!m.finish(1));assert(!m.accept(t,2,123));
assert(m.request(t,3,'titles'));m.invalidate();assert(!m.finish(1));assert(!m.accept(t,3,123));
let u=m.open(456);assert(u!==t);assert(!m.request(t,1,'pick'));assert(m.request(u,1,'titles'));assert(!m.finish(33));assert(!m.accept(u,1,456));assert(m.request(u,2,'close'));assert(!m.active);
console.log('PASS: token, nonce, seq wrap, busy, cancel, invalidation, bound, close');
