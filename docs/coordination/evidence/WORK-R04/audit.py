"""Read existing release and rebuild ZIPs; writes no binary files."""
import collections
import hashlib
from itertools import groupby
from pathlib import Path
import re
import sys
from zipfile import ZipFile

def digest(data):
    return hashlib.sha256(data).hexdigest()

def runs(indices):
    for _, group in groupby(enumerate(indices), lambda pair: pair[1] - pair[0]):
        values = [value for _, value in group]
        yield values[0], values[-1], len(values)

def ips_byte(path, wanted):
    blob = Path(path).read_bytes()
    assert blob[:5] == b"PATCH"
    index = 5
    result = None
    while blob[index:index + 3] != b"EOF":
        off = int.from_bytes(blob[index:index + 3], "big")
        length = int.from_bytes(blob[index + 3:index + 5], "big")
        index += 5
        if length:
            if off <= wanted < off + length:
                result = blob[index + wanted - off]
            index += length
        else:
            count = int.from_bytes(blob[index:index + 2], "big")
            if off <= wanted < off + count:
                result = blob[index + 2]
            index += 3
    return result

menus = []
for source in sys.argv[1:3]:
    with ZipFile(source) as archive:
        print("ZIP", source, Path(source).stat().st_size, digest(Path(source).read_bytes()))
        for item in archive.infolist():
            print("member", item.file_size, item.filename)
        data = archive.read("sd2snes/m3nu.bin")
        menu = archive.read("sd2snes/menu.bin")
        assert data == menu and len(data) == 458752
        menus.append(data)
        print("menus", len(data), digest(data), "FFD7", hex(data[0xFFD7]))
        for start, end in ((0xFF00, 0x10000), (0x3FF00, 0x3FF50), (0x46E10, 0x46E40), (0x4D900, 0x4D940)):
            for offset in range(start, end, 16):
                print(f"{offset:06X}", data[offset:offset + 16].hex(" "))
        for mark in [b"FMB1", b"LNK1", b"LNK5", b"LNK6", b"C4END\xa5\x5a\xc4", b"EXT1"]:
            print("menu marker", mark, [hex(m.start()) for m in re.finditer(re.escape(mark), data)])
        for name in ("firmware.im3", "firmware.stm", "firmware.img"):
            if "sd2snes/" + name not in archive.namelist():
                print(name, "NOT AVAILABLE")
                continue
            fw = archive.read("sd2snes/" + name)
            print(name, digest(fw), "string bare version", [hex(m.start()) for m in re.finditer(rb"3\.0\.1\x00", fw)][:30])
        c4 = data[0x40000:0x50000]
        print("C4 non-FF before 7000 / after", *(sum(v != 255 for v in part) for part in (c4[:0x7000], c4[0x7000:])))
        print("C4 after C4END distribution", sorted(collections.Counter(data[0x46E27:0x50000]).items())[:12])
assert ips_byte(sys.argv[3], 0xC0FFD7) == 8
print("header.ips writes C0FFD7=08; assembled records parsed")
official, rebuild = menus
indices = [i for i, (a, b) in enumerate(zip(official, rebuild)) if a != b]
print("diff", len(indices), hex(indices[0]), hex(indices[-1]))
for start in range(0, len(official), 65536):
    end = start + 65536
    pairs = collections.Counter((official[i], rebuild[i]) for i in indices if start <= i < end)
    print(f"C{start >> 16:X}", sum(pairs.values()), digest(official[start:end]), digest(rebuild[start:end]), "non-filler pairs", sum(n for (a,b),n in pairs.items() if a not in (0,255) or b not in (0,255)))
print("pair histogram", sorted(collections.Counter((official[i], rebuild[i]) for i in indices).items()))
for start, end, length in runs(indices):
    print(f"run\t{start:06x}\t{end:06x}\t{length}")
