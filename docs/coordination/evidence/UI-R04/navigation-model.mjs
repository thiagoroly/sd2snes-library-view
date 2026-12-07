// UI-R04 isolated host model; no firmware addresses or actual FAT/65816.
export function run(){
let n=0;const ok=(v,m)=>{if(!v)throw Error(m);n++};
const END=0xffffffff, fold=s=>s.replace(/[A-Z]/g,c=>c.toLowerCase());
const legacy=s=>Array.from(s,c=>String.fromCharCode(c.charCodeAt(0)&0xdf)).join("");
const page=(rows,cursor,token,expected)=>{if(token!==expected||!Number.isInteger(cursor)||cursor<0||cursor%10||cursor>rows.length||(cursor!==0&&cursor===rows.length))throw Error("STALE");return {rows:rows.slice(cursor,cursor+10),prev:cursor?cursor-10:END,next:cursor+10<rows.length?cursor+10:END,cursor}};
const table=(p)=>{if(p.rows.length>10)throw Error("COUNT");return [...p.rows.map((r,i)=>({handler:"ITEM",slot:i})),...(p.prev!==END?[{handler:"PREV"}]:[]),...(p.next!==END?[{handler:"NEXT"}]:[])]};
const query=s=>{if(!/^[\x20-\x7e]{0,12}$/.test(s))throw Error("QUERY");return s};
const decode=s=>s.replace(/\x01/g,".");
// FS fixture uses exact canonical spelling. Ambiguous/case differences fail closed;
// real FAT canonical resolver is a dependency, not emulated.
const restore=(fs,target,origin,opts={})=>{
 const fail=reason=>({ok:false,reason,selected:fs.has(origin)?origin:"/",boot:false});
 if(opts.stale)return fail("STALE");
 if(!opts.closed)return fail("CLOSE");
 if(!target.startsWith("/")||target.length>255||target.split("/").slice(1).some(x=>!x||x==="."||x===".."))return fail("PATH");
 const parts=target.split("/").slice(1),leaf=parts.pop();if(parts.length>24)return fail("DEPTH");
 let cwd="";for(const p of parts){cwd+="/"+p;if(fs.get(cwd)?.type!=="dir")return fail("COMPONENT")}
 const actual=cwd+"/"+leaf, entry=fs.get(actual);if(!entry||entry.type!=="rom")return fail("GONE");
 if(opts.msu){const folder=fs.get(cwd);if(folder?.roms?.length!==1||folder.roms[0]!==actual)return fail("MSU");return {ok:true,selected:cwd,boot:false}}
 if(decode(opts.display??leaf)!==leaf||opts.actualCwd!==undefined&&opts.actualCwd!==cwd||opts.validOffset===false)return fail("IDENTITY");
 return {ok:true,selected:actual,boot:false};
};
const rows=Array.from({length:23},(_,i)=>({ordinal:i,handler:"EVIL"}));let p=page(rows,0,7,7);ok(p.rows.length===10&&p.prev===END&&p.next===10,"first");p=page(rows,p.next,7,7);ok(table(p).length===12&&table(p).every(x=>["ITEM","PREV","NEXT"].includes(x.handler)),"whitelist");let q=page(rows,p.next,7,7);ok(q.rows.length===3&&q.next===END&&q.prev===10,"last");ok(page(rows,q.prev,7,7).rows[0].ordinal===10,"prev");ok(page([],0,7,7).rows.length===0,"empty");for(const [c,t] of [[10,8],[1,7],[30,7]]){let caught=false;try{page(rows,c,t,7)}catch{caught=true}ok(caught,"bad cursor")}
ok(query("abcdefghijkl").length===12,"query12");for(const s of ["abcdefghijklm","é"]){let caught=false;try{query(s)}catch{caught=true}ok(caught,"query reject")}
ok(legacy("[")===legacy("{")&&fold("[")!==fold("{"),"punctuation");ok(legacy("@")===legacy("`"),"punctuation2");
const fs=new Map([["/A",{type:"dir",roms:["/A/Game.sfc"]}],["/A/Game.sfc",{type:"rom"}],["/A/G[.sfc",{type:"rom"}],["/A/G{.sfc",{type:"rom"}],["/Origin.sfc",{type:"rom"}],["/Game.sfc",{type:"rom"}]]);
const origin="/Origin.sfc", r=(t,o={})=>restore(fs,t,origin,{closed:true,...o});
ok(r("/A/Game.sfc").ok,"normal");ok(r("/A/Game.sfc",{display:"Game\x01sfc"}).ok,"hidden extension");ok(!r("/Missing/Game.sfc").ok&&r("/Missing/Game.sfc").selected===origin,"missing component rollback");ok(!r("/A/G{.sfc",{display:"G[.sfc"}).ok,"wrong punctuation");ok(!r("/A/Game.sfc",{actualCwd:""}).ok,"wrong cwd");ok(!r("/A/Game.sfc",{validOffset:false}).ok,"offset");ok(r("/A/Game.sfc",{msu:true}).selected==="/A","MSU unique");fs.get("/A").roms.push("/A/G[.sfc");ok(!r("/A/Game.sfc",{msu:true}).ok,"MSU multiple");ok(!r("/A/Game.sfc",{stale:true}).ok,"stale");ok(!r("/A/Game.sfc",{closed:false}).ok,"close");ok(r("/A/Absent.sfc").reason==="GONE","gone");fs.delete(origin);ok(r("/Missing/Game.sfc").selected==="/","root rollback");ok(!r("/A/Game.sfc").boot&&!r("/Missing/Game.sfc").boot,"no autoboot");
const buf=new Uint8Array(226);buf[0]=0xa5;buf[225]=0x5a;const writeRows=k=>{const bytes=4+23*k+1;if(bytes>224)return false;buf.fill(0,1,1+bytes);return true};ok(writeRows(9)&&!writeRows(10)&&buf[0]===0xa5&&buf[225]===0x5a,"start canary");
return n;
}

console.log('PASS',run());
