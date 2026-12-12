"""Verify the locked entry and the static envelope using the final linked pair."""
from hashlib import sha256
from pathlib import Path
import re
import sys
from zlib import crc32

opt_in, opt_out = map(Path, sys.argv[1:])

def symbols(directory, name):
    return {label: int(addr, 16) for addr, label in re.findall(
        r"^\s*([0-9A-Fa-f]{6})\s+(\w+)\s*$",
        (directory / f"{name}.map").read_text(), re.M)}

def rom(directory):
    result = (directory / "menu.bin").read_bytes()
    assert len(result) == 0x70000
    assert result == (directory / "m3nu.bin").read_bytes()
    return result

active, control = rom(opt_in), rom(opt_out)
assert (opt_in / "igmenu.bin").read_bytes() == (opt_out / "igmenu.bin").read_bytes()
for start, end in ((0x3ff00, 0x40000), (0x47000, 0x50000), (0xffb0, 0xffdc), (0xffe0, 0x10000)):
    assert active[start:end] == control[start:end], hex(start)

native = symbols(opt_out, "data")
experimental = symbols(opt_in, "i1-data")
assert all(experimental[k] == v for k, v in native.items() if k != "_END")
flag = experimental["i1_active"]
assert flag == experimental["i1_state_end"]
assert experimental["_END"] == flag + 1

def at(address, n):
    offset = address - 0xc00000
    return active[offset:offset + n]

def long_instruction(op, address):
    return bytes((op,)) + address.to_bytes(3, "little")

resident = symbols(opt_in, "i1-resident")
client = symbols(opt_in, "i1-client")
memtest = symbols(opt_in, "i1-memtest")
entry, fail = resident["i1_resident"], resident["i1_rfail"]
assert at(memtest["show_memtest"], 4) == long_instruction(0x5c, entry)

# Execute the straight-line entry up to its first control transfer.
# No MMIO, C5 fetch or call is possible before the verified red-terminal jump.
assert at(entry, 14) == bytes.fromhex("78 d8 c2 30 a9 00 00 5b e2 20 a9 00 48 ab")
assert at(entry + 14, 3) == bytes((0x4c,)) + (fail & 0xffff).to_bytes(2, "little")
assert entry >> 16 == fail >> 16 == 0xc0
spin = resident["i1_rspin"]
assert at(spin, 2) == bytes.fromhex("80 fe")
assert long_instruction(0x5c, client["i1_entry"]) in at(
    resident["i1_rgate"], resident["i1_rtick"] - resident["i1_rgate"])

main = symbols(opt_in, "i1-main")["GAME_MAIN"]
clear_a8 = bytes((0xa9, 0)) + long_instruction(0x8f, flag)
assert at(main, 0x120).count(clear_a8) == 2
nmi = symbols(opt_in, "i1-header")["NMI_16bit"]
assert long_instruction(0x22, resident["i1_nmi_volume"]) in at(nmi, 31)
vol = at(resident["i1_nmi_volume"], 21)
assert vol.startswith(bytes.fromhex("e2 20") + long_instruction(0xaf, flag))
assert bytes.fromhex("a9 ff 8d 06 20") in vol

print("PASS: paired menu and native igmenu; EXT1 and C4 reserved tails and header/vectors except recomputed checksum preserved")
print(f"PASS: {len(native)-1} existing WRAM labels; warm/cold A8 clears of {flag:06X}")
print(f"PASS: show_memtest -> {entry:06X} -> {fail:06X}, C0 terminal loop {spin:06X}")
print("PASS: linked NMI guard and native byte store at $2006")
for directory in (opt_in, opt_out):
    for name in ("menu.bin", "m3nu.bin", "igmenu.bin"):
        data = (directory / name).read_bytes()
        print(directory.parent.name, name, len(data), sha256(data).hexdigest())
print("CRC envelopes for review only. C0/C1 contain runtime theme patches; C5 is borrowed.")
for start, end in ((0xc00000, 0xc10000), (0xc10000, 0xc20000), (0xc50000, 0xc60000)):
    print(f"{start:06X}..{end:06X} exclusive CRC32 {crc32(at(start,end-start)):08X}")
