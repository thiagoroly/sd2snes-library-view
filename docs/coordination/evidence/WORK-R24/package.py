"""Build and verify the review-only overlay for the exact STM32 candidate."""
from hashlib import sha256
from pathlib import Path
import struct
import sys
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED
from zlib import crc32

root, official, fixture, out, docs = map(Path, sys.argv[1:])
firm = root / "src/obj-mk3-stm32"
assert sha256(official.read_bytes()).hexdigest() == "be4befb7285d021d385e75fe439a511d3021b8536190b47b26dfae63a63e6478"
files = {n:(root/"snes"/n).read_bytes() for n in ("menu.bin","m3nu.bin","igmenu.bin")}
menu = files["m3nu.bin"]
assert menu == files["menu.bin"] and len(menu)==458752
assert sha256(menu).hexdigest()=="c5491ce8a7f994d049c8630ab09180ddd01d426c3342798b2beab0fc86da5b6a"
assert crc32(menu)==0xebca7c2d
assert b"3.0.1-I2D4-24\0" in menu
assert "#define I1_MANIFEST_APPROVED 0" in (root/"src/i1_manifest.h").read_text()
assert "#define I2_REVIEW_R24 0xebca7c2du" in (root/"src/i1_manifest.h").read_text()
assert "inhibit" not in (root/"src/i1_owner.c").read_text()
assert sha256((firm/"cfgware.h").read_bytes()).hexdigest()=="6842b11a6b62faaa5503a341aba51339a697f82dc054e4debbb9eb83f9ba6b76"
overlays={f"ovl{i}.stm":(firm/f"ovl{i}.stm").read_bytes() for i in (1,2,5,6,7)}
files.update(overlays)
for name in ("firmware.stm","fdsdisk.bin","fileops.bin","memtest.bin","nsfplay.bin",
             "pcmplay.bin","rmdir.bin","romidx.bin","rtc7110.bin","xc_soc.bin"):
    files[name]=(firm/name).read_bytes()
fw=files["firmware.stm"]
assert fw[:512]==(firm/"fw.hdr").read_bytes()
assert b"3.0.1-I2D4-24\0" in fw
assert crc32(menu).to_bytes(4,"little") in fw
build=fw[12:16]
for name,raw in overlays.items():
    assert raw[:4]==b"SOV"+name[3:4].encode() and raw[4:8]==build
    size,checksum=struct.unpack_from("<II",raw,8)
    assert size==len(raw) and checksum==crc32(raw[:12]+bytes(4)+raw[16:])

def manifest(items):
    return "sha256\tbytes\tpath\n"+"".join(
        f"{sha256(data).hexdigest()}\t{len(data)}\t{name}\n" for name,data in sorted(items.items()))
with ZipFile(official) as stock:
    assert all("sd2snes/"+n in stock.namelist() for n in files)
    assert stock.testzip() is None
    originals={"sd2snes/"+name:stock.read("sd2snes/"+name) for name in files}
    base=stock.read("sd2snes/fpga_base.bi3")
    assert files["igmenu.bin"]==stock.read("sd2snes/igmenu.bin")
    bitstreams={name:stock.read(name) for name in stock.namelist()
                if Path(name).name.startswith("fpga_") and not name.endswith("/")}
    official_manifest=manifest({**originals,**bitstreams,"sd2snes_firmware_v3.0.1.zip":official.read_bytes()})
files["fpga_base.bi3"]=base
idx=(fixture/"sd2snes/library.idx").read_bytes()
assert len(idx)==564 and sha256(idx).hexdigest()=="e3000b1c9507f492d77f532f2879f738be88474c0ab8f165b87d38175c355a73"
files["library.idx"]=idx
payload={"overlay/sd2snes/"+name:data for name,data in files.items()}
for path in sorted((fixture/"I1").iterdir()):
    data=path.read_bytes()
    assert data==b"I1 synthetic placeholder; NOT A ROM\n"
    payload["overlay/I1/"+path.name]=data
assert len(payload)==26
listing=manifest(payload)
assert len(build)==4
assert set(payload)==set("overlay/"+name for name in originals)|{"overlay/sd2snes/fpga_base.bi3","overlay/sd2snes/library.idx"}|{"overlay/I1/"+name+".sfc" for name in ("Alfa","Aurora-jp","Aurora-new","Aurora-old","Beta","Café")}
for path,data in sorted(payload.items()):
    name=path.removeprefix("overlay/")
    baseline={**originals,**bitstreams}.get(name)
    print(name, "fixture" if baseline is None else "identical" if data==baseline else "changed")
details=f"pair_id=3.0.1-I2D4-24\narm_build_id_le={int.from_bytes(build,'little'):08X}\nmenu_crc32=EBCA7C2D\n"
payload.update({"MANIFEST.tsv":listing.encode(), "OFFICIAL.tsv":official_manifest.encode(),
                "BUILD-ID.txt":details.encode(), "REVIEW-ONLY.md":(docs/"REVIEW-ONLY.md").read_bytes()})
with ZipFile(out,"x") as z:
    for name,data in sorted(payload.items()):
        z.writestr(ZipInfo(name),data,compress_type=ZIP_DEFLATED,compresslevel=9)
with ZipFile(out) as z:
    assert z.testzip() is None and set(z.namelist())==set(payload)
    for name,data in payload.items():assert z.read(name)==data
for name,data in (("MANIFEST.tsv",listing),("OFFICIAL.tsv",official_manifest),("BUILD-ID.txt",details)):
    (docs/name).write_text(data)
print(details,end="")
print(f"PASS 26 payloads; verified ZIP readback, paired overlay headers and CRCs")
print(f"{out.name} {out.stat().st_size} bytes SHA-256 {sha256(out.read_bytes()).hexdigest()}")
