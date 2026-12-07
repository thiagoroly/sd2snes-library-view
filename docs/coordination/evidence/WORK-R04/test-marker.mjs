import {readFileSync} from 'node:fs';
import {basename} from 'node:path';
import assert from 'node:assert/strict';
import {stripTypeScriptTypes} from 'node:module';
const [source, ...images] = process.argv.slice(2);
const ts=readFileSync(source,'utf8');
const js=stripTypeScriptTypes(ts,{mode:'transform'})
  .replace(/import\s+\{ compareVersions \}\s+from ['"]compare-versions['"];?/, 'const compareVersions=()=>{throw Error("unexpected comparison of a fork version");};');
const {readFwVersion,layoutForFw}=await import('data:text/javascript;base64,'+Buffer.from(js).toString('base64'));
for (const image of images) {
  const bytes=readFileSync(image), name=basename(image);
  const offset=bytes.indexOf('fw ver.:');
  const directory={getFileHandle:async n=>{
    if(n!==name) throw Error('missing');
    return {getFile:async()=>new Blob([bytes])};
  }};
  const version=await readFwVersion({},async()=>directory);
  if(name!=='firmware.img'){
    assert.deepEqual(version,{kind:'official',raw:'3.0.1',base:'3.0.1'});
    assert.equal(layoutForFw(version,null),'legacy');
  }
  console.log(image,offset<0?'marker absent':'marker 0x'+offset.toString(16),version,layoutForFw(version,null));
}
