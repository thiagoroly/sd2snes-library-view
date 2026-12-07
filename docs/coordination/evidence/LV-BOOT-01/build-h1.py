"""Generate the LV-BOOT-01 H1 image from the official v2.15 menu."""
from argparse import ArgumentParser
from hashlib import sha256
from pathlib import Path

parser = ArgumentParser(description=__doc__)
parser.add_argument("official", type=Path)
parser.add_argument("output", type=Path)
args = parser.parse_args()
original = args.official.read_bytes()
official_sha = "4dd42fef8715b753608d81f91e5bcf1edaf0ddd608f2c9fae59e41701e9b72e3"
h1_sha = "b894be2dca2da060caec52fa43cf2a9e860ef739729e00374d083d7fb0cd7858"
if len(original) != 131072 or sha256(original).hexdigest() != official_sha:
    parser.error("expected the unmodified m3nu.bin from v1.11.2-br-v2.15")
h1 = original + b"\xff" * 131072
if sha256(h1).hexdigest() != h1_sha:
    raise ValueError("unexpected H1 checksum")
with args.output.open("xb") as output:
    output.write(h1)
print(f"{len(h1)} bytes, SHA-256 {h1_sha}")
