"""Recover the common embedded MK3 mini ZX0 stream from the v3.0.1 package."""
from hashlib import sha256
from pathlib import Path
import sys
from zipfile import ZipFile

release, output = map(Path, sys.argv[1:])
with ZipFile(release) as archive:
    im3 = archive.read("sd2snes/firmware.im3")
    stm = archive.read("sd2snes/firmware.stm")
length = 22588
stream = im3[124308:124308 + length]
expected = "3ea9c23fdeef451a17262e2493d858e55adc5e49945c55b6f7389e085303cd0e"
if stream != stm[125312:125312 + length] or sha256(stream).hexdigest() != expected:
    raise ValueError("cfgware stream does not match both images from the v3.0.1 release")
with output.open("xb") as destination:
    destination.write(stream)
print(f"{length} bytes, SHA-256 {expected}")
