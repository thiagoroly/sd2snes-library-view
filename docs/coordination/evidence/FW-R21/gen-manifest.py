#!/usr/bin/env python3
"""Generate candidate only; approval cannot be supplied by CLI.
Coverage JSON requires final linked addresses and dependency justification."""
import argparse, hashlib, json, pathlib, zlib
p=argparse.ArgumentParser()
p.add_argument("menu",type=pathlib.Path)
p.add_argument("m3nu",type=pathlib.Path)
p.add_argument("coverage",type=pathlib.Path)
p.add_argument("output",type=pathlib.Path)
a=p.parse_args()
b=a.menu.read_bytes()
if len(b)!=458752 or b!=a.m3nu.read_bytes(): raise SystemExit("paired menu mismatch")
doc=json.loads(a.coverage.read_text())
sha=hashlib.sha256(b).hexdigest()
if doc["menu_sha256"]!=sha: raise SystemExit("stale coverage")
ranges=[]
for r in doc["ranges"]:
    start=int(r["start"],16); end=int(r["end_exclusive"],16)
    if not 0xc00000<=start<end<=0xc70000: raise SystemExit("range bounds")
    if not r["dependency"].strip() or not r["lifetime"].strip(): raise SystemExit("missing audit")
    ranges.append((start-0xc00000,end-0xc00000))
ranges.sort()
if not ranges: raise SystemExit("empty coverage")
for i,(s,e) in enumerate(ranges):
    if i and s<ranges[i-1][1]: raise SystemExit("overlapping ranges")
for role in ("resident_gate","client","renderer","nmi","identity"):
    if role not in doc["roles"]: raise SystemExit("missing "+role)
    addr=int(doc["roles"][role],16)-0xc00000
    if not any(s<=addr<e for s,e in ranges): raise SystemExit("uncovered "+role)
lines=["#ifndef I1_MANIFEST_H","#define I1_MANIFEST_H",
       "#include <stdint.h>","#define I1_MANIFEST_APPROVED 0",
       "/* candidate menu SHA256 "+sha+" */",
       "#define I1_BOOT_IMAGE_CRC 0x%08xu"%zlib.crc32(b),
       "static const struct {uint32_t offset,size,crc;} i1_ranges[] = {"]
for s,e in ranges:
    lines.append(" {0x%xu,0x%xu,0x%08xu},"%(s,e-s,zlib.crc32(b[s:e])))
lines+=["};","#define I1_RANGE_COUNT (sizeof(i1_ranges)/sizeof(i1_ranges[0]))","#endif",""]
with a.output.open("x") as f: f.write("\n".join(lines))
