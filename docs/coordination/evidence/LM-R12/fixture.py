#!/usr/bin/env python3
"""Generate isolated synthetic SD tree, no playable ROMs; explicit output only."""
import argparse, hashlib, json, pathlib, struct
def generate(root):
    root.mkdir(parents=True, exist_ok=False)
    strings=bytearray(b'\0'); offsets={'':0}
    def off(s):
        if s not in offsets:
            offsets[s]=len(strings); strings.extend(s.encode('utf-8')+b'\0')
        return offsets[s]
    rows=[('I1/Alfa.sfc','Alfa','USA','USA',0,255,0),
          ('I1/Aurora-old.sfc','Aurora','USA','USA Rev 0',7,0,1),
          ('I1/Aurora-new.sfc','Aurora','USA','USA Rev 2',7,2,1),
          ('I1/Aurora-jp.sfc','Aurora JP','Japan','Japan Rev 1',7,1,1),
          ('I1/Beta.sfc','Beta','USA','USA',9,0,1),
          ('I1/Café.sfc','Café','Europe','Europe',10,0,1),
          ('I1/Missing.sfc','Missing','USA','USA',11,0,1)]
    records=bytearray()
    for path,title,region,label,g,rev,kind in rows:
        records.extend(struct.pack('<9IH4B3H',*[off(s) for s in [path,title,'','','','',region,label]],g,0,rev,kind,0,0,0,0,0))
        if g!=11:
            f=root/path; f.parent.mkdir(exist_ok=True)
            f.write_bytes(b'I1 synthetic placeholder; NOT A ROM\n')
    start=32+len(records)
    blob=struct.pack('<8s4H4I',b'S2LIBIDX',1,32,48,0,len(rows),32,start,start+len(strings))+records+strings
    d=root/'sd2snes';d.mkdir();(d/'library.idx').write_bytes(blob)
    manifest={'index_size':len(blob),'index_sha256':hashlib.sha256(blob).hexdigest(),'files':[str(f.relative_to(root)) for f in sorted(root.rglob('*')) if f.is_file()]}
    (root/'fixture-manifest.json').write_text(json.dumps(manifest,indent=2,ensure_ascii=False)+'\n',encoding='utf-8')
    print(json.dumps(manifest,ensure_ascii=False))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('new_directory',type=pathlib.Path);generate(p.parse_args().new_directory)
