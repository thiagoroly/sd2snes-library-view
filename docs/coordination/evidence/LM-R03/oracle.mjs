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

function tests(){let passed=0;const eq=(a,b)=>{if(JSON.stringify(a)!==JSON.stringify(b))throw Error(JSON.stringify([a,b]));passed++},reject=(f)=>{let ok=false;try{f()}catch(e){ok=true}eq(ok,true)},hex=b=>Array.from(b,x=>x.toString(16).padStart(2,"0")).join(" ");
const g0="53 32 4c 49 42 49 44 58 01 00 20 00 30 00 00 00 00 00 00 00 20 00 00 00 20 00 00 00 21 00 00 00 00";
const g1="53 32 4c 49 42 49 44 58 01 00 20 00 30 00 00 00 01 00 00 00 20 00 00 00 50 00 00 00 59 00 00 00 01 00 00 00 07 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 ff 00 00 00 00 00 00 00 00 00 00 41 2e 73 66 63 00 41 00";
eq(hex(encode([])),g0);let b=encode([{path:"A.sfc",title:"A"}]);eq(hex(b),g1);eq(parse(b).rows[0].path,"A.sfc");eq(parse(encode([])).rows.length,0);
for(const [offset,value] of [[0,0],[8,2],[16,255],[24,79],[28,88],[80,1],[36,8],[36,9],[88,65],[71,1],[71,3],[81,192]]){let m=b.slice();m[offset]=value;reject(()=>parse(m))}
let m=b.slice();m[70]=0;m[71]=2;reject(()=>parse(m));m=b.slice();m[70]=0;m[71]=1;eq(parse(m).rows[0].rev,0);
reject(()=>parse(encode([{path:"../A.sfc",title:"A"}])));reject(()=>parse(encode([{path:"A.sfc",title:"A",kind:1}])));reject(()=>encode([{path:"A.sfc",title:"A",genreRank:65536}]));reject(()=>encode([{path:"A\0.sfc",title:"A"}]));
eq(physicalPath("Pokémon.sfc"),true);eq(physicalPath("日本.sfc"),false);eq(physicalPath("a".repeat(250)+".sfc"),true);eq(physicalPath("a".repeat(251)+".sfc"),false);
let rs=parse(encode([{path:"U0.sfc",title:"Game",group:1,region:"USA",kind:1,rev:0},{path:"X.sfc",title:"Game"},{path:"U1.sfc",title:"Game",group:1,region:"USA",kind:1,rev:1},{path:"Y.sfc",title:"Game"},{path:"US.sfc",title:"Game",group:1,region:"USA",kind:2},{path:"J.sfc",title:"Alias",group:1,region:"JP",kind:1,rev:2}])).rows;
let p={regions:["USA","JP"]};eq(oracle(rs,p).map(x=>x.ordinal),[1,2,3]);eq(oracle(rs,{...p,original:true}).map(x=>x.ordinal),[0,1,3]);eq(oracle(rs,p,x=>!["U0.sfc","U1.sfc"].includes(x)).map(x=>x.ordinal),[1,3,4]);eq(oracle(rs,p,x=>!["U0.sfc","U1.sfc","US.sfc"].includes(x)).map(x=>x.ordinal),[5,1,3]);eq(oracle(rs,{regions:["JP","USA"]}).map(x=>x.ordinal),[5,1,3]);eq(oracle(rs,{...p,query:"Alias"}).length,0);eq(releases(rs,rs[2],p).map(x=>x.ordinal),[2,0,4,5]);
for(const k of [1,2,10,32]){let all=[],after=null;for(;;){let pg=bounded(rs,p,after,k);all.push(...pg.rows.map(x=>x.ordinal));if(!pg.hasMore)break;after=pg.rows.at(-1)}eq(all,oracle(rs,p).map(x=>x.ordinal))}
let costs=[];for(const n of [1000,16000]){let g=n/2;let data=Array.from({length:n},(_,i)=>({ordinal:i,path:"R"+i+".sfc",title:"T"+String(i%g).padStart(5,"0"),group:i%g+1,region:i<g?"JP":"USA",kind:1,rev:0}));let pg=bounded(data,p,null,10);eq(pg.rows.map(x=>x.ordinal),oracle(data,p).slice(0,10).map(x=>x.ordinal));costs.push({n,groups:g,visits:pg.visits,passes:pg.scans,total:pg.total,hasMore:pg.hasMore})}
return {passed,costs,g0,g1}}
console.log(JSON.stringify(tests(),null,2));
