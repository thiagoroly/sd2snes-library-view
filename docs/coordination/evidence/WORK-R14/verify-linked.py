"""Verify linked D2 menu, decoded literal records, reserved tails and WRAM map."""
import json
from pathlib import Path
import re
import sys
from zlib import crc32

root, baseline, evidence = map(Path, sys.argv[1:])
snes = root / "snes"
img = (snes / "m3nu.bin").read_bytes()
assert len(img) == 458752 and img == (snes / "menu.bin").read_bytes()

def symbols(path):
    return {label:int(address,16) for address,label in
            re.findall(r"^\s*([0-9A-Fa-f]{6})\s+(\w+)\s*$",path.read_text(),re.M)}

sym = symbols(snes / "diag_bram8.map")
main = symbols(snes / "d2_main.map")
assert 0xc00000 <= main["GAME_MAIN"] < 0xc0ff00
assert img[0xfffC:0xfffe] == (0xff14).to_bytes(2,"little")
assert img[0xff1d:0xff21] == b"\x5c"+main["GAME_MAIN"].to_bytes(3,"little")
assert img[sym["d1_id"]-0xc00000:sym["d1_id"]-0xc00000+24] == b"3.0.1-D24B8-06".ljust(24,b"\0")
image_crc = crc32(img)
assert f"0x{image_crc:08x}u" in (root / "src/bramdiag_digest.h").read_text()

for label, fixture, count in [
    ("d1_golden","WORK-R08/golden-chain.json",146),
    ("d1_ten","UI-R13/ten-golden.json",212),
]:
    start = sym[label]
    end = start + count*29
    assert 0xc50000 <= start < end <= 0xc60000
    cursor = start-0xc00000
    events = json.loads((evidence / fixture).read_text())["chain"]
    assert sum("request" in event for event in events)==count
    stream = None
    received = bytearray()
    crcs = []
    for event in events:
        if "completion" in event:
            stream=bytes.fromhex(event["completion"])
            received.clear()
            continue
        actual = img[cursor:cursor+29]
        cursor += 29
        req=bytes.fromhex(event["request"])
        reply=bytes.fromhex(event["reply"]) if event["reply"] else bytes(12)
        assert actual[:24]==req+reply,(label, cursor-29,actual[:24].hex(),(req+reply).hex())
        expected_tail=bytes(5)
        if req[0]==0x15:
            n=min(8,len(stream)-len(received))
            received.extend(reply[4:4+n])
            expected_tail=bytes([n])+bytes(4)
        if req[0]==0x16:
            assert received==stream
            value=crc32(stream)
            crcs.append(f"{value:08X}")
            expected_tail=bytes(1)+value.to_bytes(4,"little")
        assert actual[24:]==expected_tail,(label,req.hex(),actual[24:].hex(),expected_tail.hex())
    print(f"{label}: {count} exact records, {start:06X}..{end-1:06X}; CRCs {', '.join(crcs)}")

control=(baseline / "m3nu.bin").read_bytes()
for start,end in [(0x3ff00,0x40000),(0x4d900,0x50000)]:
    assert img[start:end]==control[start:end]
    print(f"reserved tail {start+0xc00000:06X}..{end+0xbfffff:06X} matches control")
old=symbols(baseline / "data.map")
new=symbols(snes/"d1_data.map")
end=old.pop("_END")
assert all(new.get(name)==address for name,address in old.items())
assert new["d1_ptr"]==end and new["_END"]-end<=256
print(f"{len(old)} WRAM symbols preserved, append {new['_END']-end} B")
print(f"menu={len(img)} B, CRC32 {image_crc:08X}")

hdr = symbols(snes / "d2_header.map")
nmi = symbols(snes / "reset.map")["NMI_ROUTINE"]
start = int.from_bytes(img[0xffea:0xffec], "little")
assert 0xc00000+start == hdr["NMI_16bit"]
end = hdr["IRQ_16bit"] - 0xc00000
# Save registers; JSL; restore registers; RTI.
entry = bytes.fromhex("08 c2 30 48 da 5a 0b 8b 22")+nmi.to_bytes(3,"little")
assert img[start:end] == entry+bytes.fromhex("c2 30 ab 2b 7a fa 68 28 40")
print(f"native NMI {start:04X} -> {nmi:06X}; exact wrapper, no MSU port access")
stop = sym["d1_stop"] - 0xc00000
assert img[stop:stop+2] == bytes.fromhex("80 fe")
print("terminal at %06X: BRA self" % sym["d1_stop"])

# Match the exact executable tail from the classic-path label to RTS.
dma = symbols(snes / "d2_dma.map")
base = dma["d2_hdma_classic"] - 0xc00000
wait = symbols(snes / "common.map")["waitblank"]
actual = img[base:dma["bgx_call_shdma"]-0xc00000]
assert actual == (bytes.fromhex("a900 8f00e87e a93f 48 20")
                  + (wait&0xffff).to_bytes(2,"little")
                  + bytes.fromhex("68 8d0c42 a981 8d0042 60")), actual.hex()
setup = dma["setup_hdma"]
entry = main["GAME_MAIN"]-0xc00000
entry_bytes = img[entry:main["emu_mode"]-0xc00000]
assert entry_bytes.endswith(b"\x20"+(setup&0xffff).to_bytes(2,"little")+
                            b"\x5c"+sym["d1_entry"].to_bytes(3,"little"))
assert bytes.fromhex("a9 0f 8d 68 04 8d 67 04 8d 69 04 8d 00 21") in entry_bytes
bgx = symbols(snes / "menubggate.map")["bgx_hdma_gate"]
assert b"\x22"+bgx.to_bytes(3,"little") not in img[setup-0xc00000:dma["bgx_call_shdma"]-0xc00000]
print(f"GAME_MAIN ends in JSR {setup:06X} / JML {sym['d1_entry']:06X}; classic HDMA tail {base+0xc00000:06X}, BGX_ON=0, HDMA=3F, NMI/autojoy=81")
