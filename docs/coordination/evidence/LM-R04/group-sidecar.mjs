function parse(b){
 const d=new DataView(b.buffer,b.byteOffset,b.byteLength),bad=(x)=>{throw Error(x)},u16=p=>d.getUint16(p,true),u32=p=>d.getUint32(p,true);
 if(b.length<32||String.fromCharCode(...b.slice(0,8))!=="S2LIBIDX")bad("BAD");
 if(u16(8)!==1||u16(10)!==32||u16(12)!==48)bad("UNSUPPORTED");
 const n=u32(16),r=u32(20),s=u32(24);
 if(u32(28)!==b.length||r<32||s<r||s>=b.length||n>(s-r)/48||r+n*48!==s||b[s]!==0)bad("BAD");
 const strings=new Map(); let start=s;
 // Strict UTF-8 decoder, including overlongs, surrogates and out-of-range.
 function decode(bytes){let out="";for(let i=0;i<bytes.length;){let a=bytes[i++],cp=a,k=0,min=0;if(a<128){}else if(a>=194&&a<=223){cp=a&31;k=1;min=128}else if(a>=224&&a<=239){cp=a&15;k=2;min=2048}else if(a>=240&&a<=244){cp=a&7;k=3;min=65536}else bad("UTF8");while(k--){let c=bytes[i++];if(c===undefined||(c&192)!==128)bad("UTF8");cp=cp*64+(c&63)}if(cp<min||cp>1114111||(cp>=55296&&cp<=57343))bad("UTF8");out+=String.fromCodePoint(cp)}return out}
 for(let i=s;i<b.length;i++)if(b[i]===0){strings.set(start-s,decode(b.subarray(start,i)));start=i+1}
 if(start!==b.length)bad("BAD");
 const rows=[];for(let i=0;i<n;i++){let p=r+i*48,ss=[];for(let j=0;j<8;j++){let o=u32(p+j*4);if(!strings.has(o))bad("OFFSET");ss.push(strings.get(o))}
 const [path,title,developer,genre,chip,players,region,label]=ss,rev=b[p+38],kind=b[p+39];
 if(!path||!title||kind>2||(kind===1&&rev===255)||(kind===2&&rev!==255))bad("RECORD");
 if(path.startsWith("/")||path.includes("\\")||path.includes(":")||path.split("/").some(x=>!x||x==="."||x===".."||x.toLowerCase().includes("sd2snes"))||!/\.(sfc|smc|swc|fig|sfrom|bs|st|sgb|gb|gbc|nes|sms|a26|fds)$/i.test(path))bad("PATH");
 rows.push({ordinal:i,path,title,developer,genre,chip,players,region,label,group:u32(p+32),year:u16(p+36),rev,kind,flags:b[p+40],playersMax:b[p+41],genreRank:u16(p+42),developerRank:u16(p+44),chipRank:u16(p+46)})}
 return {rows,warnings:u16(14)?["header flags"]:[]}
}

function ascii(s){return s.replace(/[A-Z]/g,c=>c.toLowerCase())}

function cmp(a,b){return a<b?-1:a>b?1:0}

function physicalPath(path){const extra="€\u0081‚ƒ„…†‡ˆ‰Š‹Œ\u008dŽ\u008f\u0090‘’“”•–—˜™š›œ\u009džŸ";let n=0;for(const c of path){const cp=c.codePointAt(0);if(!(cp<=127||(cp>=160&&cp<=255)||extra.includes(c)))return false;n++}return n<=254}

function preference(a,b,p){const prefs=p.regions.map(ascii);function rank(x){let s=ascii(x.region);if(!s)return 254;if(!prefs.length)return 0;let i=prefs.indexOf(s);return i<0?253:i}let ar=rank(a),br=rank(b);return cmp(ar,br)||(ar===253?cmp(ascii(a.region),ascii(b.region)):0)||cmp(a.kind===1?0:a.kind===2?1:2,b.kind===1?0:b.kind===2?1:2)||(a.kind===1&&b.kind===1?cmp(a.rev,b.rev)*(p.original?1:-1):0)||cmp(a.ordinal,b.ordinal)}

function order(a,b,p){let fields=p.sort||[["title",1]];if(!fields.some(x=>x[0]==="title"))fields=[...fields,["title",1]];for(const [f,d] of fields){let x=a[f],y=b[f];if(f==="title"){x=ascii(x);y=ascii(y)}else if(!x!==!y)return !x?1:-1;let c=cmp(x,y)*d;if(c)return c}return cmp(a.ordinal,b.ordinal)}

function eligible(r,exists){return physicalPath(r.path)&&exists(r.path)}

function key(r){return r.group?"G"+r.group:"S"+r.ordinal}

function oracle(rows,p,exists=()=>true){let m=new Map();for(const r of rows)if(eligible(r,exists)){let k=key(r),old=m.get(k);if(!old||preference(r,old,p)<0)m.set(k,r)}return [...m.values()].filter(r=>ascii(r.title).includes(ascii(p.query||""))).sort((a,b)=>order(a,b,p))}

function bounded(rows,p,after,limit,exists=()=>true){if(!Number.isInteger(limit)||limit<1||limit>32)throw Error("LIMIT");let out=[],scans=0,visits=0,total=0;for(const r of rows){visits++;if(!eligible(r,exists))continue;let best=r;if(r.group){scans++;for(const q of rows){visits++;if(q.group===r.group&&eligible(q,exists)&&preference(q,best,p)<0)best=q}}if(best.ordinal!==r.ordinal||!ascii(r.title).includes(ascii(p.query||"")))continue;total++;if(after&&order(r,after,p)<=0)continue;out.push(r);out.sort((a,b)=>order(a,b,p));if(out.length>limit+1)out.pop()}return {rows:out.slice(0,limit),hasMore:out.length>limit,total,visits,scans}}

function releases(rows,r,p,exists=()=>true){return rows.filter(q=>key(q)===key(r)&&eligible(q,exists)).sort((a,b)=>preference(a,b,p)||cmp(a.ordinal,b.ordinal))}

function encode(rows){const strings=[0],offs=new Map([["",0]]);function add(s){if(s.includes("\0"))throw Error("NUL");if(offs.has(s))return offs.get(s);let pos=strings.length;for(const c of s){let x=c.codePointAt(0);if(x>=55296&&x<=57343)throw Error("UTF8");if(x<128)strings.push(x);else if(x<2048)strings.push(192|(x>>6),128|(x&63));else if(x<65536)strings.push(224|(x>>12),128|((x>>6)&63),128|(x&63));else strings.push(240|(x>>18),128|((x>>12)&63),128|((x>>6)&63),128|(x&63))}strings.push(0);offs.set(s,pos);return pos}let records=rows.map(r=>["path","title","developer","genre","chip","players","region","label"].map(k=>add(r[k]||"")));let s=32+48*rows.length,b=new Uint8Array(s+strings.length),d=new DataView(b.buffer);b.set([83,50,76,73,66,73,68,88]);d.setUint16(8,1,true);d.setUint16(10,32,true);d.setUint16(12,48,true);d.setUint32(16,rows.length,true);d.setUint32(20,32,true);d.setUint32(24,s,true);d.setUint32(28,b.length,true);rows.forEach((r,i)=>{let p=32+48*i;records[i].forEach((v,j)=>d.setUint32(p+j*4,v,true));d.setUint32(p+32,r.group||0,true);d.setUint16(p+36,r.year||0,true);b[p+38]=r.rev??255;b[p+39]=r.kind||0;b[p+40]=r.flags||0;b[p+41]=r.playersMax||0;for(const [k,j] of [["genreRank",42],["developerRank",44],["chipRank",46]]){let v=r[k]||0;if(!Number.isInteger(v)||v<0||v>65535)throw Error("RANK");d.setUint16(p+j,v,true)}});b.set(strings,s);return b}


/* Host-only sidecar candidate: ordinal permutation, not an approved wire format.
 * The immutable source array is the exact v1 ordinal order. */
function permutation(rows){
 return rows.map(r=>r.ordinal).sort((a,b)=>{
  let x=rows[a],y=rows[b];
  return cmp(x.group,y.group)||cmp(a,b)
 })
}
function validatePermutation(rows,ord){
 if(ord.length!==rows.length)throw Error("COUNT");
 let seen=new Set(),prior=null;
 for(const i of ord){
  if(!Number.isInteger(i)||i<0||i>=rows.length||seen.has(i))throw Error("ORDINAL");
  let r=rows[i];if(r.ordinal!==i)throw Error("SOURCE");
  if(prior&&(cmp(prior.group,r.group)||cmp(prior.ordinal,r.ordinal))>=0)throw Error("ORDER");
  prior=r;seen.add(i)
 }
 return true
}
function queryPrefs(p){
 if(!/^[\x20-\x7e]{0,12}$/.test(p.query||""))throw Error("QUERY");
 return p
}
function pageByPermutation(rows,ord,p,limit=10,anchor=null,reverse=false,exists=()=>true,aliases=false,budget=Infinity){
 queryPrefs(p);if(!Number.isInteger(limit)||limit<1||limit>32)throw Error("LIMIT");
 let out=[],visits=0,total=0,complete=true,priorGroup=null,best=null,match=false;
 const accept=()=>{
  if(!best||!(aliases?match:ascii(best.title).includes(ascii(p.query||""))))return;
  total++;
  if(anchor&&(reverse?order(best,anchor,p)>=0:order(best,anchor,p)<=0))return;
  out.push(best);out.sort((a,b)=>(reverse?-1:1)*order(a,b,p));
  if(out.length>limit+1)out.pop()
 };
 for(const i of ord){
  if(visits>=budget){complete=false;break}visits++;
  let r=rows[i];
  if(!r.group||r.group!==priorGroup){accept();best=null;match=false}
  priorGroup=r.group;
  if(eligible(r,exists)){if(!best||preference(r,best,p)<0)best=r;if(ascii(r.title).includes(ascii(p.query||"")))match=true}
 }
 if(!complete)return {rows:[],total:null,hasMore:null,visits,status:"INCOMPLETE"};
 accept();let more=out.length>limit;out=out.slice(0,limit);if(reverse)out.reverse();
 return {rows:out,total,hasMore:more,visits,status:"DONE"}
}
function sidecarReleases(rows,ord,selected,p,limit=10,anchor=null,reverse=false,exists=()=>true){
 // binary search on group; singleton ordinal directly.
 let list=[];
 if(!selected.group){if(eligible(selected,exists))list=[selected]}
 else{let lo=0,hi=ord.length;while(lo<hi){let mid=(lo+hi)>>1;if(rows[ord[mid]].group<selected.group)lo=mid+1;else hi=mid}
 for(let j=lo;j<ord.length&&rows[ord[j]].group===selected.group;j++){let r=rows[ord[j]];if(eligible(r,exists))list.push(r)}}
 list.sort((a,b)=>preference(a,b,p));let total=list.length;
 if(anchor)list=list.filter(r=>reverse?preference(r,anchor,p)<0:preference(r,anchor,p)>0);
 if(reverse)list.reverse();let more=list.length>limit;list=list.slice(0,limit);if(reverse)list.reverse();
 return {rows:list,total,hasMore:more}
}
function crc32(bytes){let c=0xffffffff;for(const b of bytes){c^=b;for(let i=0;i<8;i++)c=(c>>>1)^((c&1)?0xedb88320:0)}return (c^0xffffffff)>>>0}
function buildSidecar(v1,gen){
 if(!Number.isInteger(gen)||gen<1||gen>0xffffffff)throw Error("GEN");
 let rows=parse(v1).rows,ord=permutation(rows),b=new Uint8Array(40+ord.length*4),d=new DataView(b.buffer);
 b.set([76,77,71,82,80,48,48,49]);d.setUint16(8,1,true);d.setUint16(10,40,true);
 d.setUint32(12,gen,true);d.setUint32(16,v1.length,true);d.setUint32(20,crc32(v1),true);d.setUint32(24,ord.length,true);d.setUint32(28,b.length,true);
 ord.forEach((x,i)=>d.setUint32(40+i*4,x,true));d.setUint32(32,crc32(b.subarray(40)),true);d.setUint32(36,crc32(b.subarray(0,36)),true);return b
}
function openSidecar(v1,b,dirty=false){
 if(dirty)throw Error("DIRTY");
 if(b.length<40||String.fromCharCode(...b.slice(0,8))!=="LMGRP001")throw Error("MAGIC");
 let d=new DataView(b.buffer,b.byteOffset,b.byteLength),u=p=>d.getUint32(p,true);
 if(d.getUint16(8,true)!==1||d.getUint16(10,true)!==40||!u(12)||u(16)!==v1.length||u(20)!==crc32(v1)||u(28)!==b.length||u(24)>(b.length-40)/4||40+4*u(24)!==b.length||u(32)!==crc32(b.subarray(40))||u(36)!==crc32(b.subarray(0,36)))throw Error("BAD_OR_STALE");
 let rows=parse(v1).rows,ord=Array.from({length:u(24)},(_,i)=>u(40+i*4));validatePermutation(rows,ord);return {rows,ord,generation:u(12)}
}
function run(){
 let passed=0,eq=(a,b)=>{if(JSON.stringify(a)!==JSON.stringify(b))throw Error(JSON.stringify([a,b]));passed++},reject=f=>{let ok=false;try{f()}catch(e){ok=true}eq(ok,true)},ids=r=>r.map(x=>x.ordinal);
 let p={regions:[],query:"",original:false};
 let v1=encode([{path:"A.sfc",title:"Zed",group:4294967295,region:"JP",kind:1,rev:2},{path:"B.sfc",title:"Same"},{path:"C.sfc",title:"Alias",group:7,region:"USA",kind:2},{path:"D.sfc",title:"Alpha",group:4294967295,region:"USA",kind:1,rev:1},{path:"E.sfc",title:"Same"},{path:"F.sfc",title:"Beta",group:7,region:"JP",kind:1,rev:0},{path:"日本.sfc",title:"Invisible",group:9},{path:"G.sfc",title:"Empty",group:4294967295,kind:1,rev:254}]);
 let b=buildSidecar(v1,1),{rows,ord}=openSidecar(v1,b);eq(ord,[1,4,2,5,6,0,3,7]);eq(ids(oracle(rows,p)),[5,1,4,0]);
 eq(pageByPermutation(rows,ord,p,10).total,4);eq(pageByPermutation(rows,ord,p,10,null,false,()=>true,false,1).total,null);eq(pageByPermutation(rows,ord,p,10,null,false,()=>true,false,1).rows,[]);
 for(const prefs of [p,{...p,regions:["USA","JP"]},{...p,original:true},{...p,sort:[["year",-1]]},{...p,query:"Same"}]){
  for(const k of [1,2,3,10,32]){
   let expected=ids(oracle(rows,prefs)),got=[],first=null,last=null;
   for(;;){let pg=pageByPermutation(rows,ord,prefs,k,last);if(!pg.rows.length)break;got.push(...ids(pg.rows));first=pg.rows[0];last=pg.rows.at(-1);if(!pg.hasMore)break}
   eq(got,expected);
   let back=[];if(first){let current=pageByPermutation(rows,ord,prefs,k,last,false); // last page recovered from known final boundary below
    let tail=expected.length%k||k;back=expected.slice(-tail);let a=rows[back[0]];
    while(true){let pg=pageByPermutation(rows,ord,prefs,k,a,true);if(!pg.rows.length)break;back=[...ids(pg.rows),...back];a=pg.rows[0];if(!pg.hasMore)break}
   }eq(back,expected)
  }
 }
 eq(ids(pageByPermutation(rows,ord,{...p,query:"Alias"},10).rows),[]);
 eq(ids(pageByPermutation(rows,ord,{...p,query:"Alias"},10,null,false,()=>true,true).rows),[5]);
 eq(ids(pageByPermutation(rows,ord,p,10,null,false,x=>x!=="A.sfc").rows),ids(oracle(rows,p,x=>x!=="A.sfc")));
 eq(ids(sidecarReleases(rows,ord,rows[0],p).rows),ids(releases(rows,rows[0],p)));
 reject(()=>pageByPermutation(rows,ord,{...p,query:"1234567890123"}));reject(()=>pageByPermutation(rows,ord,{...p,query:"é"}));reject(()=>openSidecar(v1,b,true));
 for(const i of [0,8,12,16,20,24,28,32,36,40,b.length-1]){let m=b.slice();m[i]^=1;reject(()=>openSidecar(v1,m))}
 reject(()=>openSidecar(v1,b.slice(0,-1)));let changed=v1.slice();changed[changed.length-2]^=1;reject(()=>openSidecar(changed,b));
 for(const invalid of [[...ord.slice(0,-1),ord[0]],[...ord.slice(0,-1),999],ord.slice().reverse()])reject(()=>validatePermutation(rows,invalid));
 // Recompute checksums on a semantically invalid permutation: must still reject.
 let forged=b.slice(),d=new DataView(forged.buffer);d.setUint32(44,d.getUint32(40,true),true);d.setUint32(32,crc32(forged.subarray(40)),true);d.setUint32(36,crc32(forged.subarray(0,36)),true);reject(()=>openSidecar(v1,forged));
 let empty=encode([]);eq(openSidecar(empty,buildSidecar(empty,2)).ord,[]);
 let many=Array.from({length:256},(_,i)=>({path:"R"+i+".sfc",title:"Game",group:5,kind:1,rev:i%255,region:"U"}));let vv=encode(many),oo=openSidecar(vv,buildSidecar(vv,3));eq(sidecarReleases(oo.rows,oo.ord,oo.rows[0],p).total,256);
 let costs=[];
 for(const n of [1000,16000]){let g=n/2,v=encode(Array.from({length:n},(_,i)=>({path:"R"+i+".sfc",title:"T"+String(i%g).padStart(5,"0"),group:i%g+1,region:i<g?"JP":"USA",kind:1,rev:i<g?0:1}))),s=buildSidecar(v,1),o=openSidecar(v,s),page=pageByPermutation(o.rows,o.ord,p);eq(ids(page.rows),ids(oracle(o.rows,p).slice(0,10)));eq(page.visits,n);eq(page.total,g);costs.push({n,groups:g,v1Bytes:v.length,sidecarBytes:s.length,visits:page.visits,recordBytes:n*48,ordinalBytes:n*4,randomRecordSectorUpper:n*2*512})}
 return {passed,costs}
}

console.log(JSON.stringify(run(),null,2));
