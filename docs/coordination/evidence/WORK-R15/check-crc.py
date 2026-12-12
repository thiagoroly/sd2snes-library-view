"""Check host full-page CRCs with JSON expectations and zlib."""
from pathlib import Path
import json
import re
import struct
import sys
from zlib import crc32

root = Path(sys.argv[1])
small = json.loads((root / "LM-R12/expected.json").read_text())["cases"][0]["rows"]
ten = json.loads((root / "LM-R13/expected-ten.json").read_text())["rows"]
large = [(r["ordinal"],r["kind"],r["key"],r["label"],r["description"]) for r in ten]
expected = []
for rows, ticket, context in [(small,1,1),(large,1,1),(large,2,2)]:
    header=bytearray(64)
    header[:6]=bytes((76,66,3,3,1,len(rows)))
    struct.pack_into("<9I",header,8,0xabc01234,0x87654321,ticket,context,0,0,
                     0xffffffff,0xffffffff,len(rows))
    header[45]=10
    header[47]=1
    body=b"".join(struct.pack("<48s80sIIB",title.encode("cp1252"),desc.encode("cp1252"),
                              ord_,key,kind) for ord_,kind,key,title,desc in rows)
    expected.append(f"{crc32(header+body):08x}")
actual=re.findall(r"CRC=([0-9a-f]{8})",(root/"WORK-R15/host.log").read_text())
assert expected==actual,(expected,actual)
print("PASS independent JSON + zlib:",", ".join(expected))
