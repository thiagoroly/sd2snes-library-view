// FW-R04 isolated model. Node: node protocol-model.mjs. No firmware access.
const eq=(a,b)=>{if(a!==b)throw Error(JSON.stringify({a,b}));checks++};
let checks=0;
const B=0xffac00,R=0xe81000,E=0xe90000,T=0xe80000,D=0xff4b00,F=0xff4c00;
const mem=new Uint8Array(0x1000000).fill(0xa5), block=()=>new DataView(mem.buffer,B,256);
const put=(off,n)=>block().setUint32(off,n,true),get=off=>block().getUint32(off,true);
const byte=(o,v)=>mem[B+o]=v;
const hit=(a,n,l,h)=>n>0&&a<h&&n>l-a;
class Model {
 mode='menu';owner='none';token=0;nonce=0;ticket=0;seq=0;job=null;stage=false;
 open(n){if(this.mode!=='menu'||!n)return false;this.revoke();this.owner='LB';this.token++;this.nonce=n;this.ticket=0;this.seq=0;mem.fill(0,B,B+256);byte(0,76);byte(1,66);byte(2,2);put(8,this.token);put(128,n);byte(3,1);byte(30,32);byte(31,1);return true;}
 revoke(keep=false){this.job=null;if(this.owner==='LB'&&this.mode==='menu'){byte(31,0);byte(0,0);byte(1,0);}this.owner='none';if(!keep)this.stage=false;}
 request(op,seq,ticket,token=this.token){if(this.owner!=='LB'||this.mode!=='menu'||token!==this.token||seq!==((this.seq+1)&255)||ticket!==this.ticket+1||ticket>0xffffffff)return null;if(this.job&&op!==4&&op!==5)return null;byte(31,0);this.ticket=ticket;this.seq=seq;put(32,token);put(140,ticket);const j={token,nonce:this.nonce,ticket,seq,op};this.job=j;this.stage=false;if(op===4){this.publish(j,8,0);return j;}if(op===5){this.revoke();return j;}byte(3,2);return j;}
 publish(j,state,count){if(this.mode!=='menu'||this.owner!=='LB'||this.job!==j||j.token!==this.token||j.ticket!==this.ticket)return false;if(count>32)return false;if(state===3&&j.op===3){mem[D]=47;mem[D+1]=0;mem[F]=65;mem[F+1]=0;this.stage=true;}if(state===3&&j.op!==3&&count)mem[R]=42;byte(3,state);byte(4,j.seq);byte(5,count);put(8,j.token);put(128,j.nonce);byte(132,j.op);put(144,j.ticket);byte(31,1);this.job=null;return true;}
 accept(j){return this.owner==='LB'&&this.mode==='menu'&&mem[B]===76&&mem[B+1]===66&&mem[B+2]===2&&mem[B+31]===1&&mem[B+3]===3&&mem[B+4]===j.seq&&get(8)===j.token&&get(128)===j.nonce&&mem[B+132]===j.op&&get(144)===j.ticket;}
 closeAfterPick(seq,ticket){if(!this.stage||this.job||seq!==((this.seq+1)&255)||ticket!==this.ticket+1)return false;this.revoke(true);return true;}
 usb(op,space,ranges,execute=false){const allowed=!execute&&(op==='INFO'||(op==='GET'&&space==='SNES')||(op==='VGET'&&space==='SNES')||((op==='PUT'||op==='VPUT')&&space==='SNES'&&ranges.length>0&&ranges.length<=8&&ranges.every(([a,n])=>Number.isInteger(a)&&Number.isInteger(n)&&a>=0&&n>0&&a+n<=0x1000000&&![[B,B+256],[T,E],[D,F+256]].some(([l,h])=>hit(a,n,l,h)))));if(!allowed)this.revoke();return allowed;}
 game(){this.revoke();this.mode='game';}
}
const m=new Model();eq(m.open(0x12345678),true);eq(get(128),0x12345678);eq(mem[B+128],0x78);eq(mem[B+131],0x12);
let j=m.request(1,1,1);eq(m.accept(j),false);eq(m.publish(j,3,10),true);eq(m.accept(j),true);byte(132,2);eq(m.accept(j),false);byte(132,1);
const old=j;for(let i=2;i<=257;i++){j=m.request(1,i&255,i);eq(m.publish(j,3,0),true);}eq(j.seq,old.seq);eq(m.accept(old),false);eq(m.publish(old,3,1),false);
j=m.request(1,2,258);let c=m.request(4,3,259);eq(m.publish(j,3,1),false);eq(mem[B+3],8);eq(m.accept(c),false);
j=m.request(1,4,260);eq(m.usb('VPUT','SNES',[[0xff4000,8],[B-1,2]]),false);eq(m.publish(j,3,1),false);
eq(m.open(2),true);j=m.request(1,1,1);eq(m.usb('PUT','SNES',[[0xff4000,8]]),true);eq(m.publish(j,3,1),true);
j=m.request(3,2,2);eq(m.publish(j,3,0),true);eq(m.closeAfterPick(3,3),true);eq(mem[D],47);eq(mem[F],65);
eq(m.open(3),true);j=m.request(1,1,1);m.game();mem.fill(0x6c,T,E);eq(m.publish(j,3,1),false);eq(mem.subarray(T,E).every(x=>x===0x6c),true);eq(m.open(4),false);
for(const a of [0xff0780,0xff0249,0xdb0000,0xc80000,0xca0000,T-1,E,B-1,B+256,D-1,F+256])eq(mem[a],0xa5);
eq(hit(B-1,1,B,B+256),false);eq(hit(B-1,2,B,B+256),true);eq(hit(E,1,T,E),false);
console.log('PASS '+checks+' checks');
