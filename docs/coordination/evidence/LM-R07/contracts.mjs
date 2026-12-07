function run(){
 let checks=0;const check=(x)=>{if(!x)throw Error("check "+checks);checks++};
 function classify(marker,proof){if(typeof marker!=="string")return {kind:"unknown",write:false};if(/^1\.11\.2-br-2\.(?:1[5-9])(?:[a-z0-9.]*)$/i.test(marker))return {kind:"legacy-fork",write:false};if(/^3\.\d+\.\d+$/.test(marker)&&proof&&proof.exactTrustedArtifact===true&&proof.namespacedLayoutConfirmed===true)return {kind:"fork3",write:true,layout:"namespaces"};return {kind:"unknown",write:false}}
 function limit(n){return Number.isInteger(n)&&n>=1&&n<=32}
 function cursor(s,c){return !!c&&c===s.issued&&c.context===s.context&&Number.isInteger(c.offset)&&c.offset>=0&&c.offset<=s.total}
 function fast(){return false} // no real global availability witness
 for(const n of [0,-1,33,1.5,NaN,Infinity])check(!limit(n));for(const n of [1,10,32])check(limit(n));
 let s={context:"snapshot/query/view/key/limit",total:20};s.issued=Object.freeze({context:s.context,offset:10});check(cursor(s,s.issued));check(!cursor(s,{...s.issued}));check(!cursor({...s,context:"other"},s.issued));check(!fast());
 check(!classify("3.0.1",{}).write);check(!classify("3.0.1",{exactTrustedArtifact:true}).write);check(!classify("3.0.1",{namespacedLayoutConfirmed:true}).write);check(classify("3.0.1",{exactTrustedArtifact:true,namespacedLayoutConfirmed:true}).kind==="fork3");check(!classify("1.11.2",{}).write);check(!classify("3.0.1",{exactTrustedArtifact:false,namespacedLayoutConfirmed:true}).write);check(!classify(null,{}).write);
 function compare(a,b){for(let i=0;i<Math.min(a.length,b.length);i++){let x=a[i],y=b[i];if(x>=65&&x<=90)x+=32;if(y>=65&&y<=90)y+=32;if(x!==y)return x<y?-1:1}return Math.sign(a.length-b.length)}
 check(compare([65],[97])===0);check(compare([238,128,128],[240,144,128,128])<0);check(compare([97,98],[65,66,67])<0);
 return checks
}
console.log('PASS '+run());
