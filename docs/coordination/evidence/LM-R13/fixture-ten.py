#!/usr/bin/env python3
import pathlib, struct, hashlib, sys
root=pathlib.Path(sys.argv[1]);root.mkdir(parents=True,exist_ok=False)
(root/'sd2snes').mkdir();(root/'I1').mkdir()
s=bytearray(b'\0');records=bytearray()
def add(x):
    o=len(s);s.extend(x.encode('utf8')+b'\0');return o
for i in range(10):
    label=f'Diag {i:02d}';path=f'I1/Diag{i:02d}.sfc';desc=f'Synthetic row {i:02d}'
    records.extend(struct.pack('<9IH4B3H',add(path),add(label),0,0,0,0,add('USA'),add(desc),i+1,0,0,1,0,0,0,0,0))
    (root/path).write_bytes(b'I1 synthetic placeholder; NOT A ROM\n')
start=32+len(records)
blob=struct.pack('<8s4H4I',b'S2LIBIDX',1,32,48,0,10,32,start,start+len(s))+records+s
(root/'sd2snes/library.idx').write_bytes(blob)
print(len(blob),hashlib.sha256(blob).hexdigest())
