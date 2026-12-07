import {readFileSync} from 'node:fs';
import {resolve} from 'node:path';
const root=process.argv[2];
async function replay(file, tail) {
  const src=readFileSync(resolve(root,file),'utf8');
  console.log(file);
  await import('data:text/javascript;base64,'+Buffer.from(src+'\n{\n'+tail+'\n}').toString('base64'));
}
const check=`const probe=(name,actual,expected)=>console.log(name, JSON.stringify(actual), Object.is(actual,expected)?'PASS':'GAP', 'oracle', JSON.stringify(expected));`;
await replay('FW-R04/protocol-model.mjs',check+`
  const fresh=()=>{const x=new Model();x.open(7);return x;};
  for(const [name,op,state,count] of [['enum',99,3,0],['negative',1,3,-1],['fraction',1,3,1.5],['pick-count',3,3,1],['state',1,255,0]]) {
    const x=fresh(),j=x.request(op,1,1);
    probe(name, !!j&&x.publish(j,state,count),false);
  }
  for(const action of ['cancel','reopen']){
    const x=fresh(),old=x.request(1,1,1);
    if(action==='cancel') x.request(4,2,2); else x.open(8);
    const seq=(x.seq+1)&255,job=x.request(1,seq,x.ticket+1);
    probe('late after '+action,x.publish(old,3,1),false);
    probe('current after '+action,x.publish(job,3,1),true);
  }
  const x=fresh();x.publish(x.request(3,1,1),3,0);
  probe('first close',x.closeAfterPick(2,2),true);
  probe('repeated close',x.closeAfterPick(2,2),false);
  for(const [label,ranges] of [['second overlap',[[0xff4000,8],[B-1,2]]],['overflow',[[0xffffff,2]]],['negative',[[0, -1]]],['CFG',[[0xff0249,8]]],['MEMTEST',[[0xff0780,8]]],['nine vectors',Array.from({length:9},()=>[1,1])]]) {
    probe(label,fresh().usb('VPUT','SNES',ranges),false);
  }
`);
await replay('FW-R05/lease-model.mjs',check+`
  const x=new M(); x.open(7);
  const make=(op=1,patch={})=>({...r(),token:x.token,nonce:x.nonce,ticket:x.ticket+1,seq:(x.seq+1)&255,op,...patch});
  for(const op of [99,6,7]) probe('request op '+op,!!x.request(make(op)),false);
  const j=x.request(make());
  for(const [name,patch] of [['negative',{count:-1}],['fraction',{count:1.5}],['flags',{flags:2}],['cursor type',{next:'x'}]]) {
    const y=new M();y.open(7);const k=y.request({...r(),token:y.token,nonce:y.nonce,ticket:1,seq:1});
    probe(name,y.finish(k,{...page,...patch}),false);
  }
  probe('valid page',x.finish(j,page),true);
  probe('transplant different limit',!!x.request(make(1,{context:j.context,cursor:1,limit:9})),false);
  probe('grant',x.grant(j,9),true);
  probe('handoff deferred',x.transition('game'),false);
  probe('wrong release',x.release(10),false);
  x.release(9);
  probe('read after release',x.read(9),false);
  probe('publish after handoff',x.finish(j,page),false);
`);
await replay('UI-R05/controller-model.mjs',check+`
  probe('query transplant',cursorOK(p.next,{...req,q:'Zelda'}),false);
  probe('cursor exceeds u32',cursorOK(cursor(2**32,req),req),false);
  probe('description exceeds compact 80 bytes',valid(req,{...p,rows:[{...p.rows[0],desc:'x'.repeat(81)}]}),false);
`);
await replay('LM-R04/group-sidecar.mjs',check+`
  const fixture=encode([{path:'A.sfc',title:'A',group:5},{path:'B.sfc',title:'B',group:5}]);
  const side=buildSidecar(fixture,2), opened=openSidecar(fixture,side);
  const rejects=f=>{try{f();return false}catch{return true}};
  for(const limit of [0,-1,33]) probe('release limit '+limit,rejects(()=>sidecarReleases(opened.rows,opened.ord,opened.rows[0],{regions:[]},limit)),true);
  const m=side.slice();const d=new DataView(m.buffer);
  d.setUint32(44,d.getUint32(40,true),true);d.setUint32(32,crc32(m.subarray(40)),true);d.setUint32(36,crc32(m.subarray(0,36)),true);
  probe('rechecksummed duplicate',rejects(()=>openSidecar(fixture,m)),true);
`);

const navigation = readFileSync(resolve(root,'UI-R04/navigation-model.mjs'),'utf8');
const injected = navigation.replace('return n;', `{
${check}
const foreign=rows.map(row=>({...row,ordinal:row.ordinal+100}));
let rejected=false;
try{page(foreign,10,7,7)}catch{rejected=true}
probe('UI-R04 cursor transplant',rejected,true);
}
return n;`);
if(injected===navigation) throw Error('UI-R04 fixture shape changed');
await import('data:text/javascript;base64,'+Buffer.from(injected).toString('base64'));
