// FW-R05 isolated model; no real firmware/hardware. Run node lease-model.mjs.
let checks=0;const eq=(a,b)=>{if(a!==b)throw Error(JSON.stringify({a,b}));checks++};
const U=0xffffffff, validInt=(x,min,max)=>Number.isInteger(x)&&x>=min&&x<=max;
const Q=[...Array(48)].map(()=>0);
const reqBytes=new Set([...Array(64)].map((_,i)=>32+i).concat([124,125,126,127,140,141,142,143,164,165,166,167,172,173,174,175]));
const replyBytes=new Set([...Array(32)].map((_,i)=>i).concat([128,129,130,131,132,136,137,138,139,144,145,146,147,148,149,...Array.from({length:13},(_,i)=>150+i),168,169,170,171,176,177,178,179]));
eq([...reqBytes].some(x=>replyBytes.has(x)),false);
const validQuery=q=>Array.isArray(q)&&q.length===48&&q.every(x=>validInt(x,0,255))&&q.indexOf(0)>=0&&q.indexOf(0)<=12&&q.slice(0,q.indexOf(0)).every(x=>x>=32&&x<=126)&&q.slice(q.indexOf(0)).every(x=>x===0);
const validPage=(p,r)=>validInt(p.count,0,r.limit)&&validInt(p.flags,0,5)&&!(p.flags&2)&&((p.next!==U)===!!(p.flags&1))&&((p.prev!==U)===!!(p.flags&4))&&!(p.count===0&&p.flags&1)&&validInt(p.total,0,U)&&(p.total===U||p.total>=p.count)&&p.keys.length===p.count&&p.keys.every(k=>validInt(k.id,0,U)&&(r.op===1?(k.kind===1?k.id>0:k.kind===2):k.kind===3));
const contextKey=r=>JSON.stringify([r.op,r.kind,r.key,r.limit,r.sort,r.query]);
class M{
 mode='menu';owner=false;token=0;nonce=0;ticket=0;seq=0;job=null;lease=null;pending=null;stage=null;reset=false;contexts=new Map();nextContext=0;reads=0;writes=0;copy=null;
 open(n){if(this.mode!=='menu'||!validInt(n,1,U)||this.lease||this.pending)return false;this.revoke();this.owner=true;this.token++;this.nonce=n;this.ticket=0;this.seq=0;this.contexts.clear();return true}
 revoke(){if(this.lease)throw Error('revoke without drain');this.owner=false;this.job=null;this.stage=null;this.copy=null;this.contexts.clear()}
 request(r){if(!this.owner||this.mode!=='menu'||this.lease||this.pending||r.token!==this.token||r.nonce!==this.nonce||r.ticket!==this.ticket+1||!validInt(r.ticket,1,U)||r.seq!==((this.seq+1)&255)||![1,2,3,4,5].includes(r.op))return null;
 if(this.job&&![4,5].includes(r.op))return null;
 if([1,2].includes(r.op)){if(!validInt(r.limit,1,32)||r.sort!==0||!validQuery(r.query)||!validInt(r.cursor,0,U-1)||!validInt(r.context,0,U)||!validInt(r.key,0,U))return null;if(r.op===1&&(r.kind!==0||r.key!==0))return null;if(r.op===2&&!(r.kind===1&&r.key>0||r.kind===2))return null;const k=contextKey(r);if(r.context===0){if(r.cursor!==0)return null;const id=++this.nextContext;this.contexts.set(id,{key:k,cursors:new Set([0])});r={...r,context:id};}else {const c=this.contexts.get(r.context);if(!c||c.key!==k||!c.cursors.has(r.cursor))return null;}}
 if(r.op===3&&(r.kind!==3||!validInt(r.key,0,U)||!this.contexts.has(r.context)||!this.copy||!this.copy.keys?.includes(r.key)))return null;
 this.ticket=r.ticket;this.seq=r.seq;const j={...r};this.job=j;if(r.op===4){this.job=null;this.stage=null;}if(r.op===5){this.revoke();}return j}
 finish(j,p){if(!this.owner||this.job!==j||this.mode!=='menu'||this.pending||!validPage(p,j))return false;this.job=null;const c=this.contexts.get(j.context);for(const x of [p.prev,p.next])if(x!==U)c.cursors.add(x);this.copy={j,p,keys:p.keys.map(x=>x.id)};this.writes++;return true}
 grant(j,id){if(!this.owner||this.mode!=='menu'||this.job||this.pending||this.lease||this.copy?.j!==j||!validInt(id,1,U))return false;this.lease={id,j};return true}
 read(id){if(!this.lease||this.lease.id!==id||this.mode!=='menu'||this.reset)return false;this.reads++;return true}
 transition(what){if(this.lease){this.pending=what;return false;}this.revoke();if(what==='game')this.mode='game';return true}
 release(id){if(!this.lease||this.lease.id!==id)return false;this.lease=null;if(this.pending){let x=this.pending;this.pending=null;this.transition(x);return false;}return true}
 forceReset(){this.reset=true;this.lease=null;let x=this.pending;this.pending=null;this.revoke();if(x==='game')this.mode='game';}
}
const m=new M();eq(m.open(7),true);const r=(op=1,extra={})=>({op,token:m.token,nonce:m.nonce,ticket:m.ticket+1,seq:(m.seq+1)&255,limit:10,sort:0,query:Q,cursor:0,context:0,key:0,kind:0,...extra});
eq(m.request(r(99)),null);eq(m.request(r(1,{limit:0})),null);eq(m.request(r(1,{query:[65,...Q.slice(1,12),65,...Q.slice(13)]})),null);eq(m.request(r(1,{kind:1})),null);
let j=m.request(r());const page={count:1,flags:1,next:1,prev:U,total:U,keys:[{kind:1,id:4}]};
eq(m.finish(j,{...page,count:-1}),false);eq(m.finish(j,{...page,count:11}),false);eq(m.finish(j,{...page,count:0,keys:[]}),false);eq(m.finish(j,{...page,flags:2}),false);eq(m.finish(j,{...page,keys:[{kind:1,id:0}]}),false);eq(m.finish(j,page),true);
eq(m.request(r(1,{context:j.context,cursor:2})),null);eq(m.request(r(1,{context:j.context,cursor:1,limit:9})),null);
eq(m.grant(j,8),true);eq(m.read(8),true);eq(m.transition('game'),false);eq(m.read(8),true);eq(m.release(8),false);eq(m.mode,'game');eq(m.read(8),false);eq(m.finish(j,page),false);
const n=new M();eq(n.open(8),true);let a=n.request({...r(),token:n.token,nonce:n.nonce,ticket:1,seq:1});eq(n.finish(a,page),true);eq(n.grant(a,1),true);eq(n.transition('game'),false);n.forceReset();eq(n.read(1),false);eq(n.mode,'game');
const z=new M();eq(z.open(9),true);let b=z.request({...r(),token:z.token,nonce:z.nonce,ticket:1,seq:1});eq(z.request({...r(4),token:z.token,nonce:z.nonce,ticket:2,seq:2})!==null,true);eq(z.finish(b,page),false);
console.log('PASS '+checks+' checks (abstract lease/context model)');
