"""Hash menu regions and disassemble bounded reachable EXT1 entry prefixes."""
from hashlib import sha256
from pathlib import Path
from zipfile import ZipFile
import sys

def sha(data):
    return sha256(data).hexdigest()

def read16(image, pos):
    return int.from_bytes(image[pos:pos+2], "little")

def decode(image, start, end, m8=False, x8=False):
    pos = start
    while pos < end:
        addr = pos
        ins = image[pos]
        pos += 1
        if ins in (0xC2, 0xE2):
            mask = image[pos]
            pos += 1
            if mask & 0x20: m8 = ins == 0xE2
            if mask & 0x10: x8 = ins == 0xE2
            out = f"{'REP' if ins == 0xC2 else 'SEP'} #${mask:02X}"
        elif ins in (0x5C, 0xAF, 0xBF, 0x8F, 0x9F, 0xCF):
            operand = int.from_bytes(image[pos:pos+3], "little")
            op = {0x5C:"JML",0xAF:"LDA",0xBF:"LDA",0x8F:"STA",0x9F:"STA",0xCF:"CMP"}[ins]
            out = f"{op} ${operand:06X}" + (",X" if ins in (0xBF,0x9F) else "")
            pos += 3
        elif ins in (0xA2,0xA9,0xC9,0xE0,0x29):
            width = (1 if x8 else 2) if ins in (0xA2,0xE0) else (1 if m8 else 2)
            out = "%s #$%0*X" % ({0xA2:"LDX",0xA9:"LDA",0xC9:"CMP",0xE0:"CPX",0x29:"AND"}[ins], 2*width, int.from_bytes(image[pos:pos+width],"little"))
            pos += width
        elif ins in (0x20,0x4C,0xF4):
            out = f"{ {0x20:'JSR',0x4C:'JMP',0xF4:'PEA'}[ins]} ${read16(image,pos):04X}"
            pos += 2
        elif ins in (0xD0,0x80,0x90):
            delta = int.from_bytes(image[pos:pos+1],"little",signed=True)
            pos += 1
            out = f"{ {0xD0:'BNE',0x80:'BRA',0x90:'BCC'}[ins]} ${0xC00000+pos+delta:06X}"
        else:
            out = {0x08:"PHP",0x8B:"PHB",0x0B:"PHD",0xE8:"INX",0xC8:"INY",0xA8:"TAY",0x98:"TYA",0x8A:"TXA",0x2B:"PLD",0x48:"PHA",0xAB:"PLB",0x28:"PLP",0x68:"PLA",0x6B:"RTL"}.get(ins)
            if out is None:
                raise ValueError(f"unsupported opcode {ins:02X} at {addr:X}")
        print(f"{addr+0xC00000:06X}: {out}")
    assert pos == end, (hex(start),hex(pos),hex(end))

menus = []
for path in map(Path,sys.argv[1:]):
    with ZipFile(path) as z:
        image = z.read("sd2snes/m3nu.bin")
        assert image == z.read("sd2snes/menu.bin") and len(image)==0x70000
    menus.append(image)
    print(path.name,"ZIP",sha(path.read_bytes()),"menu",sha(image))
    for bank in range(7):
        print(f"C{bank}",sha(image[bank*0x10000:(bank+1)*0x10000]))
    for magic in (b"FMB1",b"LNK1",b"LNK5",b"LNK6",b"C4END",b"EXT1"):
        print(magic.decode(),hex(image.find(magic)))
    for l,h in [(0x3ff00,0x3ff50),(0x4d900,0x50000)]:
        print(f"region {l:06x}:{h:06x}",sha(image[l:h]))
for l,h in [(0x3ff00,0x40000),(0x4d900,0x50000)]:
    assert menus[0][l:h]==menus[1][l:h]
print("EXT1 tails identical; limited linear decode, no jump-table traversal")
for bounds in [(0x3ff04,0x3ff0c),(0x3ff10,0x3ff2f),(0x3ff30,0x3ff4f),(0x4d900,0x4d908),(0x4d908,0x4d95f),(0x4d9de,0x4da0f)]:
    decode(menus[0],*bounds)
