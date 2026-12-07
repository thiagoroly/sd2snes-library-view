"""Replay the published UI logical streams against the independent FW C codec."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile

codec, fixture = map(Path, sys.argv[1:3])
vectors = json.loads(fixture.read_text())
def literal(data):
    return "(const uint8_t[]){" + ",".join(str(x) for x in bytes.fromhex(data)) + "}"
lines = ['#define main author_main', '#include "codec-host.c"', '#undef main', 'int main(void){uint8_t o[12]; unsigned failures=0;']
seeded = len(sys.argv) == 4 and sys.argv[3] == "--seed-context"
for name in ("titles", "pick"):
    stream = vectors[name]
    logical = stream["header64"] + " " + stream["row137" if name=="titles" else "path256"]
    lines.append('{Session s={0};')
    if name=="pick":
        # Standalone PICK fixture specifies a previously consumed RELEASES page.
        lines.append('s=(Session){.epoch=1,.token=0x11223344,.nonce=0x55667788,.seq=0x60,.live=true,.last=0x01020304,.source=0x01020304,.consumed=true,.state=DONE,.q={.op=2,.context=0x05060708}}; memcpy(s.q.q,"Mario",5); s.reply[5]=1;s.reply[47]=PAGE;wr(s.reply+64+128,12);')
    for frame in stream["exchanges"]:
        req, reply = literal(frame["request"]), literal(frame["reply"])
        if bytes.fromhex(frame["request"])[0] == 0x18:
            lines.append(f'if(!complete(&s,1,s.source,{literal(logical)},{len(bytes.fromhex(logical))})){{puts("{name} complete GAP");failures++;}}')
        label = frame["name"]
        if seeded and name == "titles" and label == "TITLES BEGIN_WRITE":
            lines.append("s.context_id=0x01020303;")
        lines.append(f'if(!exchange(&s,{req},12,o,12,1,0x11223344,true)||memcmp(o,{reply},12)){{puts("{label} GAP");failures++;}}else puts("{label} PASS");')
    lines.append('}')
for case in vectors["negative"]:
    if case["reply"] is None:
        lines.append(f'{{Session s={{.token=0x11223344,.source=0x01020305,.epoch=1,.seq=0x90,.live=true,.closing=true,.outstanding=true}};memset(o,0xa5,12);if(!exchange(&s,{literal(case["request"])},12,o,12,1,0,true)||s.live||s.outstanding)failures++;for(unsigned i=0;i<12;i++)if(o[i]!=0xa5)failures++;puts("FENCE host one-way probe executed");}}')
    else:
        lines.append(f'if(accepted({literal(case["request"])},{literal(case["reply"])}))failures++;else puts("{case["case"]} rejected");')
lines.append('printf("mismatches=%u\\n",failures);return failures!=0;}')
with tempfile.TemporaryDirectory() as tmp:
    source=Path(tmp)/"golden.c"
    source.write_text("\n".join(lines))
    cmd=["gcc","-std=c11","-Wall","-Wextra","-Werror","-pedantic","-fsanitize=address,undefined","-fno-sanitize-recover=all","-no-pie","-I"+str(codec.parent.resolve()),str(source),"-o",str(Path(tmp)/"golden")]
    print(*cmd,flush=True)
    subprocess.run(cmd,check=True)
    sys.exit(subprocess.run([cmd[-1]]).returncode)
