"""Report the release menu binaries, taking the downloaded ZIP paths as arguments."""
from hashlib import sha256
from pathlib import Path
import sys
from zipfile import ZipFile

for name in sys.argv[1:]:
    package = Path(name)
    with ZipFile(package) as archive:
        def read_asset(filename):
            path, = (path for path in archive.namelist() if path.endswith("/" + filename))
            return archive.read(path)

        data = read_asset("m3nu.bin")
        identical = data == read_asset("menu.bin")
    banks = [sum(value != 255 for value in data[start:start + 65536])
             for start in range(0, len(data), 65536)]
    print(package.name, sha256(package.read_bytes()).hexdigest(), len(data),
          sha256(data).hexdigest(), identical, f"{data[0xffd7]:02X}",
          ",".join(map(str, banks)), sep="\t")
