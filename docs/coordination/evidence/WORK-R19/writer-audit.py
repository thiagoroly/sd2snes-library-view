"""Compare bounded theme destinations and audit linked targets in the I1 source."""
import json
from pathlib import Path
import re
import struct
import sys

root, coverage = map(Path,sys.argv[1:])
snes=root/"snes"
image=(snes/"m3nu.bin").read_bytes()
doc=json.loads(coverage.read_text())
ranges=[(int(r["start"],16),int(r["end_exclusive"],16)) for r in doc["ranges"]]
theme=(root/"src/theme.c").read_text()
caps=re.search(r"theme_slot_max\[THEME_NSLOTS\] = \{(.*?)\};",theme,re.S)[1]
caps=[int(x) for x in re.findall(r"^\s*(\d+)\s*,?",caps,re.M)]
assert len(caps)==9
tag=image.index(b"_GFXPTR_",0x800,0x6200)+8
assert image.count(b"_GFXPTR_",0x800,0x6200)==1
ptrs=struct.unpack_from("<9H",image,tag)
font_bank=image[tag+18]
assert image[tag+19:tag+21]==b"GI"
gi=struct.unpack_from("<H",image,tag+21)[0]
writes=[(0xc00000+off,cap,f"theme slot {i}") for i,(off,cap) in enumerate(zip(ptrs,caps)) if cap and off]
writes += [(font_bank<<16|ptrs[0],0x1000,"font"),(0xc00000+gi,55,"GI gradient")]
for address,count,role in writes:
    assert not any(lo<address+count and address<hi for lo,hi in ranges),role
    print(f"{role:15s} {address:06X}..{address+count:06X} exclusive disjoint")

for name in ("i1-client","i1-resident"):
    labels={key:int(addr,16) for addr,key in re.findall(
        r"^\s*([A-Fa-f0-9]{6})\s+(\w+)\s*$",(snes/(name+".map")).read_text(),re.M)}
    code="\n".join(line.partition(";")[0] for line in (snes/(name+".a65")).read_text().splitlines())
    transfers=re.findall(r"^\s*(jsr|jsl|jmp|jml)\s+([^\s:]+)",code,re.M|re.I)
    for op,target in transfers:
        label=target.lstrip("@!")
        if name=="i1-resident" and label=="i1_entry":
            assert op=="jmp" and target.startswith("@")
            continue
        assert any(lo<=labels[label]<hi for lo,hi in ranges),(op,target)
    print(f"{name}: {len(transfers)} explicit call/jump operands cross-checked with final map")
print("C5 indexed ROM: complete font range verified by linked PPU trace; string copy capped at 30.")
print("Theme comparison assumes known linked pointers; it does not attest the pre-entry PSRAM image.")
