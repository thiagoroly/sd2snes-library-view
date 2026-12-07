function test(){
 const cmp=(a,b)=>a<b?-1:a>b?1:0,fold=s=>s.replace(/[A-Z]/g,c=>c.toLowerCase()),key=r=>r.g?"G"+r.g:"S"+r.i;
 function pref(a,b,p){function rank(r){if(!r.reg)return 254;if(!p.regions.length)return 0;let i=p.regions.indexOf(r.reg);return i<0?253:i}let x=rank(a),y=rank(b);return cmp(x,y)||(x===253?cmp(a.reg,b.reg):0)||cmp(a.kind,b.kind)||(a.kind===0&&b.kind===0?cmp(a.rev,b.rev)*(p.original?1:-1):0)||cmp(a.i,b.i)}
 function order(a,b){return cmp(fold(a.t),fold(b.t))||cmp(a.i,b.i)}
 function oracle(rs,p){let m=new Map;for(let r of rs)if(r.ok){let k=key(r);if(!m.has(k)||pref(r,m.get(k),p)<0)m.set(k,r)}return [...m.values()].filter(r=>fold(r.t).includes(fold(p.q))).sort(order)}
 function page(rs,ord,p,k,anchor,rev){let out=[],best=null,last=null,total=0,visits=0;function accept(){if(!best||!fold(best.t).includes(fold(p.q)))return;total++;if(anchor&&(rev?order(best,anchor)>=0:order(best,anchor)<=0))return;out.push(best);out.sort((a,b)=>(rev?-1:1)*order(a,b));if(out.length>k+1)out.pop()}for(let i of ord){visits++;let r=rs[i];if(!r.g||last!==r.g){accept();best=null}last=r.g;if(r.ok&&(!best||pref(r,best,p)<0))best=r}accept();let more=out.length>k;out=out.slice(0,k);if(rev)out.reverse();return {out,more,total,visits}}
 let checks=0,eq=(a,b)=>{if(JSON.stringify(a)!==JSON.stringify(b))throw Error(JSON.stringify([a,b]));checks++};let costs=[];
 for(let n of [0,1,31,1000,16000]){let g=Math.max(1,Math.floor(n/2));let rs=Array.from({length:n},(_,i)=>({i,g:i%11===0?0:i%g===0?4294967295:i%g+1,t:"T"+String(i%g).padStart(5,"0"),reg:i<g?"JP":"USA",kind:i%5===0?1:0,rev:i%255,ok:i%17!==0}));let ord=rs.map(r=>r.i).sort((a,b)=>cmp(rs[a].g,rs[b].g)||cmp(a,b));
 for(let p of [{regions:[],original:false,q:""},{regions:["USA","JP"],original:true,q:"T00"},{regions:["JP"],original:false,q:"missing"}]){let expected=oracle(rs,p);for(let k of [1,10,32]){let pg=page(rs,ord,p,k,null,false);eq(pg.out.map(r=>r.i),expected.slice(0,k).map(r=>r.i));eq(pg.total,expected.length);eq(pg.visits,n);if(expected.length>k){let next=page(rs,ord,p,k,pg.out.at(-1),false);eq(next.out.map(r=>r.i),expected.slice(k,2*k).map(r=>r.i));let prev=page(rs,ord,p,k,next.out[0],true);eq(prev.out.map(r=>r.i),pg.out.map(r=>r.i))}if(n<=31){let got=[],anchor=null;for(;;){let a=page(rs,ord,p,k,anchor,false);got.push(...a.out.map(r=>r.i));if(!a.more)break;anchor=a.out.at(-1)}eq(got,expected.map(r=>r.i))}}}
 if(n>=1000)costs.push({n,visits:n,recordBytes:n*48,sidecarBytes:40+n*4,recordSectorUpper:n*1024,temporaryOrdinalBytes:4*g})
 }return {checks,costs}
}
console.log(JSON.stringify(test(),null,2));
