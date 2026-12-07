function batch(rows,k=10,batchSize=32){
 let out=[],visits=0,total=0,max=0;
 for(const r of rows){visits++;max=Math.max(max,r.g)}
 // singleton pass, group windows: compact IDs assumed only for performance, not correctness.
 function take(r){total++;out.push(r);out.sort((a,b)=>a.t.localeCompare(b.t)||a.i-b.i);if(out.length>k+1)out.pop()}
 for(const r of rows){visits++;if(!r.g)take(r)}
 for(let lo=1;lo<=max;lo+=batchSize){
  let best=new Array(batchSize);
  for(const r of rows){visits++;if(r.g<lo||r.g>=lo+batchSize)continue;let i=r.g-lo,old=best[i];if(!old||r.pref<old.pref||(r.pref===old.pref&&r.i<old.i))best[i]=r}
  for(const r of best)if(r)take(r)
 }
 return {ids:out.slice(0,k).map(r=>r.i),visits,total,hasMore:out.length>k}
}

function test(){let results=[];for(const n of [1000,16000]){let g=n/2,rows=Array.from({length:n},(_,i)=>({i,g:i%g+1,t:"T"+String(i%g).padStart(5,"0"),pref:i<g?1:0}));for(const b of [16,32,64,128]){let v=batch(rows,10,b);if(v.total!==g||v.ids.some((x,i)=>x!==g+i)||!v.hasMore)throw Error("mismatch");results.push({n,b,...v})}}return results}
console.log(JSON.stringify(test(),null,2));
