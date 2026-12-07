import {spawnSync} from "node:child_process";
import assert from "node:assert/strict";
const enc=new TextEncoder();
function cmp(a: string,b: string): number {
 const x=enc.encode(a),y=enc.encode(b);
 const fold=(c:number)=>c>=65&&c<=90?c+32:c;
 for(let i=0;i<Math.min(x.length,y.length);i++){
   const delta=fold(x[i])-fold(y[i]);
   if(delta)return Math.sign(delta);
 }
 return Math.sign(x.length-y.length);
}
const values=["","A","a","AB","Abc","é","é","€","\ue000","\u{10000}","😀","漢","Ä","ä"];
const hex=(s:string)=>Buffer.from(enc.encode(s)).toString("hex");
const cases=values.flatMap(a=>values.map(b=>({a,b})));
const input=cases.map(({a,b})=>(hex(a)||"-")+" "+(hex(b)||"-")).join("\n")+"\n";
const p=spawnSync(process.argv[2],{input,encoding:"utf8"});
assert.equal(p.status,0,p.stderr);
const r=p.stdout.trim().split("\n").map(Number);
assert.deepEqual(r,cases.map(({a,b})=>cmp(a,b)));
console.log("C R07 × TS candidate comparator",cases.length,"pairs PASS");
