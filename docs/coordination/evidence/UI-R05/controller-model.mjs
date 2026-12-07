// UI-R05 host-only controller/lease model. No actual SPI, CPU, FAT or wire serialization.
const END=0xffffffff;
let checks=0;
const check=(x,m)=>{if(!x)throw Error(m);checks++};
const context=(q,view,sort,key,limit,token)=>JSON.stringify([q,view,sort,key,limit,token]);
const req={q:"Mario",view:"TITLES",sort:0,key:0,limit:10,token:19,nonce:41,ticket:257,seq:1,op:1,cursor:0};
const ctx=r=>context(r.q,r.view,r.sort,r.key,r.limit,r.token);
const cursor=(n,r)=>({n,ctx:ctx(r)});
const cursorOK=(c,r)=>c!==END&&Number.isInteger(c.n)&&c.n>=0&&c.ctx===ctx(r);
function valid(r,p){
 if(p.magic!=="LB"||p.abi!==2||p.commit!==1||p.state!=="DONE")return false;
 for(const k of ["token","nonce","ticket","seq","op","limit","sort","key","cursor"])if(p[k]!==r[k])return false;
 if(!Number.isInteger(p.count)||p.count<0||p.count>r.limit||p.count>10||p.rows.length!==p.count)return false;
 if(!Number.isInteger(p.flags)||p.flags<0||p.flags>7)return false;
 if(r.op===3)return p.count===0&&p.flags===2&&p.prev===END&&p.next===END;
 if(![1,2].includes(r.op)||p.flags&2)return false;
 if(Boolean(p.flags&1)!==(p.next!==END)||Boolean(p.flags&4)!==(p.prev!==END))return false;
 if(p.count===0&&p.flags&1)return false;
 if(p.next!==END&&!cursorOK(p.next,r)||p.prev!==END&&!cursorOK(p.prev,r))return false;
 return p.rows.every(x=>Number.isInteger(x.ordinal)&&x.ordinal>=0&&x.ordinal<END&&[1,2,3].includes(x.kind)&&(r.op===1?x.kind!==3:x.kind===3)&&typeof x.label==="string"&&x.label.length<48&&!x.label.includes("\0")&&typeof x.desc==="string"&&x.desc.length<160&&!x.desc.includes("\0"));
}
const reply=(r,patch={})=>({...r,magic:"LB",abi:2,commit:1,state:"DONE",count:1,flags:1,prev:END,next:cursor(1,r),rows:[{ordinal:1,kind:1,label:"Mario",desc:"USA",handler:"EVIL"}],...patch});
class Owner{
 constructor(){this.live=true;this.lease=false;this.pending=false;this.mode="MENU";this.reads=0;this.released=false}
 acquire(){if(!this.live||this.pending||this.mode!=="MENU")return false;this.lease=true;return true}
 revoke(){this.pending=true;this.live=false;/* do not reuse physical bytes until reader releases or reset held */}
 read(x){if(!this.lease||this.released||this.mode!=="MENU")throw Error("unsafe read");this.reads++;return x}
 release(){this.lease=false;this.released=true}
 handoff(){if(this.lease)return false;this.mode="GAME";return true}
 resetHeld(){this.lease=false;this.released=true;this.live=false;this.mode="RESET"}
}
function copy(r,p,o,inject=()=>{}){
 if(!valid(r,p)||!o.acquire())return null;
 let local=[];
 try{for(let i=0;i<p.count;i++){if(o.pending)return null;const a=o.read(p.rows[i]);inject(o,i);if(o.pending)return null;local.push({ordinal:a.ordinal,kind:a.kind,label:a.label,desc:a.desc,handler:"ITEM"});}
 if(o.pending||!valid(r,p))return null;
 return [...local,...(p.prev!==END?[{handler:"PREV"}]:[]),...(p.next!==END?[{handler:"NEXT"}]:[])];
 }finally{o.release()}
}
function restore({closed,idle,staged,expected,actual,origin,originExists=true,msu=null,revoked=false}){
 if(!closed||!idle)return {state:"RECOVERY",readDir:false,boot:false};
 const fail=()=>({state:"ROLLBACK",selected:originExists?origin:"/",boot:false});
 if(revoked||staged!==expected||actual!==expected||msu!==null&&(msu.length!==1||msu[0]!==expected))return fail();
 return {state:"BROWSER",selected:expected,boot:false};
}
let p=reply(req);check(valid(req,p),"valid");
for(const k of ["token","nonce","ticket","seq","op","limit","sort","key","cursor","abi","commit","count"])check(!valid(req,{...p,[k]:-1}),"bad "+k);
for(const patch of [{count:11},{count:0,rows:[]},{flags:0},{flags:5},{flags:9},{flags:3},{count:1.5},{rows:[{...p.rows[0],kind:3}]},{rows:[{...p.rows[0],label:"x".repeat(48)}]},{rows:[{...p.rows[0],desc:"x\0"}]}])check(!valid(req,{...p,...patch}),"malformed");
for(const change of [{q:"Zelda"},{view:"RELEASES"},{sort:1},{key:2},{limit:9},{token:20}])check(!cursorOK(p.next,{...req,...change}),"context");
check(cursorOK(p.next,req),"next");check(cursorOK(cursor(0,req),req),"prev");
let o=new Owner();let t=copy(req,p,o);check(t.length===2&&t[0].handler==="ITEM"&&t[1].handler==="NEXT","whitelist");check(o.released&&!o.lease,"release");
o=new Owner();check(copy(req,p,o,x=>{x.revoke();check(!x.handoff(),"defer reuse")})===null,"revoked discard");check(o.handoff(),"handoff after release");
o=new Owner();o.revoke();check(copy(req,p,o)===null&&o.reads===0,"revoked before");
o=new Owner();o.acquire();o.resetHeld();check(o.handoff(),"held reset handoff");
const pick={...req,op:3,view:"PICK"};check(valid(pick,reply(pick,{count:0,rows:[],flags:2,next:END})),"pick");check(!valid(pick,reply(pick,{count:0,rows:[],flags:0,next:END})),"pick flag");
const st={closed:true,idle:true,staged:"/A/Game.sfc",expected:"/A/Game.sfc",actual:"/A/Game.sfc",origin:"/Old.sfc"};
check(restore(st).state==="BROWSER"&&!restore(st).boot,"restore");
for(const patch of [{closed:false},{idle:false}])check(!restore({...st,...patch}).readDir,"close timeout");
for(const patch of [{staged:"/Other.sfc"},{actual:"/Other.sfc"},{revoked:true},{msu:["/A/Game.sfc","/A/Other.sfc"]}])check(restore({...st,...patch}).selected===st.origin,"rollback");
check(restore({...st,actual:"/X",originExists:false}).selected==="/","root");
check(!restore({...st,closed:false}).boot,"no autoboot");
console.log("PASS",checks);
