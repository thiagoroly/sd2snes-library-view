"""Compile real firmware TUs with host devices and generate a read-only FAT12 card."""
import importlib.util
from pathlib import Path
import shutil
import struct
import subprocess
import sys

root, snes, evidence, dest = [Path(x).resolve() for x in sys.argv[1:]]
here=Path(__file__).resolve().parent
dest.mkdir()
src=dest/"src"
src.mkdir()
files="""i1_owner.c i1_owner.h sysloop.c library_i1.c i1_wire.c i1_backend.h i1_lm.c
i1_fat.c i1_storage.h lm_i1.c lm_i1.h ff.c ff.h ffconf.h integer.h diskio.h dirindex.h
crc32.c crc32.h psram_io.c psram_io.h sysinfo.h""".split()
for name in files:shutil.copyfile(root/"src"/name,src/name)
shutil.copytree(root/"LM-R12",dest/"LM-R12")
(src/"option").mkdir()
shutil.copyfile(root/"src/ccsbcs.c",src/"option/ccsbcs.c")
h=src/"integer.h"
h.write_text(h.read_text().replace("unsigned long   DWORD","uint32_t        DWORD")
             .replace("unsigned long   ULONG","uint32_t        ULONG")
             .replace("long            LONG","int32_t         LONG"))
for name in "config snes memory fpga_spi module usbinterface radio msu1 gameinfo timer netblk fileops".split():
    (src/(name+".h")).write_text('#include "shim.h"\n')
(src/"uart.h").write_text('#include <stdio.h>\n')
for name in ("shim.h","joint.c"):shutil.copyfile(here/name,src/name)
manifest=(here/"i1_manifest.candidate.h").read_text()
(src/"i1_manifest.h").write_text(manifest.replace("I1_MANIFEST_APPROVED 0","I1_MANIFEST_APPROVED 1"))
memory=(root/"src/memory.c").read_text()
a=memory.index("#ifdef LIBRARY_I1\nstatic int i1_boot_menu_path")
b=memory.index("\n/* Apply the patch",a)
(src/"load-stream.inc").write_text(memory[a:b])
fileman=(root/"src/fileman.c").read_text()
a=fileman.index("void fileman_bank(void)")
b=fileman.index("\nstatic void fm_stat_error",a)
(src/"restage.inc").write_text(fileman[a:b])
subprocess.run(["cc","-shared","-fPIC","-O2","-std=gnu11","-D_XOPEN_SOURCE=700",
                "-include","stdint.h","-I.", "-o",str(dest/"joint.so"),
                "joint.c",*[n for n in files if n.endswith(".c")],"option/ccsbcs.c"],
               cwd=src,check=True)
subprocess.run([sys.executable,str(evidence/"LM-R12/fixture.py"),str(dest/"fixture")],check=True)
spec=importlib.util.spec_from_file_location("fat_fixture",evidence/"WORK-R17/fixture-fat12.py")
fat_fixture=importlib.util.module_from_spec(spec)
spec.loader.exec_module(fat_fixture)
idx=(dest/"fixture/sd2snes/library.idx").read_bytes()
image=fat_fixture.make(idx,False)

# Add candidate menu plus the synthetic title paths needed for the independent oracle.
def entry(name,cluster=0,size=0):
    assert len(name)==11
    b=bytearray(32);b[:11]=name;b[11]=0x20
    struct.pack_into("<HI",b,26,cluster,size)
    return bytes(b)
def lfn(name,short):
    seq=list(struct.unpack("<"+"H"*len(name),name.encode("utf-16le")))+[0]
    while len(seq)%13:seq.append(0xffff)
    check=0
    for x in short:check=(((check>>1)|((check&1)<<7))+x)&255
    result=bytearray()
    total=len(seq)//13
    for i in range(total,0,-1):
        row=bytearray(32);row[0]=i|(0x40 if i==total else 0);row[11]=15;row[13]=check
        for off,val in zip((1,3,5,7,9,14,16,18,20,22,24,28,30),seq[(i-1)*13:i*13]):
            struct.pack_into("<H",row,off,val)
        result.extend(row)
    return bytes(result)+entry(short)
def set_fat(c,v):
    for base in (512,5120):
        k=base+c+c//2
        x=int.from_bytes(image[k:k+2],"little")
        x=(x&15)|(v<<4) if c&1 else (x&0xf000)|v
        image[k:k+2]=x.to_bytes(2,"little")
def append_entries(off,content):
    pos=next(p for p in range(off,off+512,32) if not image[p])
    assert pos+len(content)<=off+512
    image[pos:pos+len(content)]=content
append_entries(33*512,lfn("Aurora-new.sfc",b"AURORA~1SFC")+lfn("Beta.sfc",b"BETA    SFC"))
menu=(snes/"m3nu.bin").read_bytes()
assert len(menu)==0x70000
first=8
append_entries(34*512,entry(b"M3NU    BIN",first,len(menu)))
for i in range(len(menu)//512):
    cluster=first+i
    set_fat(cluster,0xfff if i+1==len(menu)//512 else cluster+1)
    pos=(33+cluster-2)*512
    image[pos:pos+512]=menu[i*512:(i+1)*512]
(dest/"card.img").write_bytes(image)
wrong=bytearray(image)
wrong[(33+first-2)*512+123]^=1
(dest/"wrong.img").write_bytes(wrong)
short=bytearray(image)
struct.pack_into("<I",short,34*512+2*32+28,len(menu)-512)
(dest/"short.img").write_bytes(short)
