"""Build and verify the D21 review-only overlay, without staging on a card."""
import csv
from hashlib import sha256
from pathlib import Path
from sys import argv
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo
from zlib import crc32

root, official, out, docs = map(Path, argv[1:])
firm = root / "src/obj-mk3-stm32"
files = {name: (root/"snes"/name).read_bytes() for name in ("menu.bin","m3nu.bin","igmenu.bin")}
assert files["menu.bin"] == files["m3nu.bin"] and len(files["m3nu.bin"]) == 458752
crc = crc32(files["m3nu.bin"])
assert f"0x{crc:08x}u" in (root/"src/bramdiag_digest.h").read_text()
assert sha256(official.read_bytes()).hexdigest()=="be4befb7285d021d385e75fe439a511d3021b8536190b47b26dfae63a63e6478"
for name in ("firmware.stm","ovl1.stm","ovl2.stm","ovl5.stm","ovl6.stm","ovl7.stm",
             "fdsdisk.bin","fileops.bin","memtest.bin","nsfplay.bin","pcmplay.bin",
             "rmdir.bin","romidx.bin","rtc7110.bin","xc_soc.bin"):
    files[name]=(firm/name).read_bytes()
with ZipFile(official) as z:
    base=z.read("sd2snes/fpga_base.bi3")
    assert all("sd2snes/"+name in z.namelist() for name in files)
fw=files["firmware.stm"]
build=fw[12:16]
assert build==(firm/"fw.hdr").read_bytes()[12:16]
assert ((crc ^ 0xffffffff).to_bytes(4,"little")) in fw
for id in (1,2,5,6,7):
    raw=files[f"ovl{id}.stm"]
    assert raw[:4]==f"SOV{id}".encode() and raw[4:8]==build
    assert int.from_bytes(raw[8:12],"little")==len(raw)
    assert crc32(raw[:12]+bytes(4)+raw[16:])==int.from_bytes(raw[12:16],"little")
payload={"sd2snes/"+name: data for name,data in files.items()}
manifest="sha256\tbytes\tpath\n"
manifest+="".join(f"{sha256(data).hexdigest()}\t{len(data)}\t{name}\n" for name,data in sorted(payload.items()))
prereqs=f"sha256\tbytes\tpath\n{sha256(base).hexdigest()}\t{len(base)}\tsd2snes/fpga_base.bi3\n"
prereqs+=f"{sha256(official.read_bytes()).hexdigest()}\t{official.stat().st_size}\t{official.name}\n"
payload["MANIFEST.tsv"]=manifest.encode()
payload["prerequisite-verified.tsv"]=prereqs.encode()
payload["REVIEW-ONLY.md"]=(docs/"REVIEW-ONLY.md").read_bytes()
with ZipFile(out,"w") as z:
    for name,data in sorted(payload.items()):
        z.writestr(ZipInfo(name),data,compress_type=ZIP_DEFLATED,compresslevel=9)
with ZipFile(out) as z:
    assert set(z.namelist())==set(payload) and z.testzip() is None
    for row in csv.DictReader(z.read("MANIFEST.tsv").decode().splitlines(),delimiter="\t"):
        data=z.read(row["path"])
        assert len(data)==int(row["bytes"]) and sha256(data).hexdigest()==row["sha256"]
(docs/"MANIFEST.tsv").write_text(manifest)
(docs/"prerequisite-verified.tsv").write_text(prereqs)
print(f"PASS {len(files)} matched payload files; overlay build {int.from_bytes(build,'little'):08X}; menu CRC {crc:08X}")
print(f"{out.name} {out.stat().st_size} bytes SHA-256 {sha256(out.read_bytes()).hexdigest()}")
