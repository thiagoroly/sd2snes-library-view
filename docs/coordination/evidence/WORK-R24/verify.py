from pathlib import Path
import sys,struct,zlib,hashlib
def log(f):
    b=f.read_bytes()
    print(hashlib.sha256(b).hexdigest(),len(b),f)
    return b
for t in sys.argv[1:]:
    s=Path(t)/'snes'
    if (s/'menu.bin').exists():
        assert log(s/'m3nu.bin')==log(s/'menu.bin')
        log(s/'igmenu.bin')
    a=Path(t)/'src/obj-mk3-stm32'
    if not (a/'firmware.stm').exists():continue
    fw=log(a/'firmware.stm')
    assert fw[:512]==(a/'fw.hdr').read_bytes()
    print('build %08X'%int.from_bytes(fw[12:16],'little'))
    for i in (1,2,5,6,7):
        ov=log(a/f'ovl{i}.stm')
        assert ov[:4]==b'SOV'+str(i).encode() and ov[4:8]==fw[12:16]
        assert struct.unpack_from('<II',ov,8)==(len(ov),zlib.crc32(ov[:12]+bytes(4)+ov[16:]))
