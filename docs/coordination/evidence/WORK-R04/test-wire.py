"""Compile the frozen C/i65 constants and R06 C validator with the UI vectors."""
import json
from pathlib import Path
import re
import subprocess
import sys
import tempfile

root = Path(sys.argv[1]).resolve()
fw = root / "FW-R05"
wire = root / "FW-R06/wire-host.c"
fixture = root / "UI-R06/request-vectors.json"
with tempfile.TemporaryDirectory() as tmp:
    dest = Path(tmp)
    constants = dict(re.findall(r"^#define (LB_\w+) UINT32_C\((\d+)\)", (fw / "library_abi_candidate.h").read_text(), re.M))
    mirrored = dict(re.findall(r"^#define (LB_\w+) \$([0-9a-fA-F]+)", (fw / "library_abi_candidate.i65").read_text(), re.M))
    assert constants.keys() == mirrored.keys()
    verification = ['#include "library_abi_candidate.h"']
    verification += [f'_Static_assert({k}==0x{v}u,"{k}");' for k,v in mirrored.items()]
    verification.append('int main(void){return 0;}')
    (dest / "constants.c").write_text("\n".join(verification))
    configs = [("constants", dest / "constants.c"), ("wire", wire)]
    code = ['#define main original_main', '#include "wire-host.c"', '#undef main', 'int main(void){']
    for vector in json.loads(fixture.read_text())["vectors"]:
        raw = bytearray(256)
        written = set()
        for item in vector["request_ranges"]:
            offset = item["offset"]
            for i, value in enumerate(bytes.fromhex(item["hex"]), offset):
                assert i not in written and 0 <= i < len(raw)
                written.add(i)
                raw[i] = value
        ctl = int.from_bytes(bytes(vector["ctl"]), "little")
        code += ['{ uint8_t b[256]={' + ','.join(f'[{i}]={raw[i]}' for i in sorted(written) if raw[i]) + '};',
                 'Req r={.token=rd(b,32),.nonce=rd(b,124),.ticket=rd(b,140),.context=rd(b,164),.lease=rd(b,172),.cursor=rd(b,36),.key=rd(b,40),.kind=b[44],.limit=b[45],.sort=b[46]};',
                 f'uint32_t ctl=0x{ctl:08x}u; r.op=ctl; r.seq=ctl>>8; memcpy(r.query,b+48,48);',
                 f'printf("{vector["name"]} request=%d\\n",request_ok(b,sizeof b,ctl,&r));',
                 'assert(request_ok(b,sizeof b,ctl,&r));',
                 'assert(!request_ok(b,255,ctl,&r)); assert(!request_ok(b,sizeof b,ctl^0x10000,&r));',
                 'b[47]=1; assert(!request_ok(b,sizeof b,ctl,&r)); }']
    code.append('return 0;}')
    (dest / "golden.c").write_text("\n".join(code))
    configs.append(("golden", dest / "golden.c"))
    print("C/i65 compiled assertions", len(constants), flush=True)
    for name, source in configs:
        cmd = ["gcc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-g", "-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-no-pie", "-I"+str(fw), "-I"+str(wire.parent), str(source), "-o", str(dest/name)]
        print(" ".join(cmd), flush=True)
        subprocess.run(cmd, check=True)
        subprocess.run([dest/name], check=True)
        print(name, "exit=0", flush=True)
