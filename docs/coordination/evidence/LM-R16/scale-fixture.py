#!/usr/bin/env python3
"""Deterministic synthetic v1 collections; output must be a NEW directory.
All .sfc files are text placeholders, NOT ROMs. No existing fixture touched.
"""
import argparse, hashlib, json, pathlib, struct
from collections import defaultdict

SIZES=(100,1000,8000,16000)
def fold(s):
    return bytes(c+32 if 65<=c<=90 else c for c in s.encode("utf-8"))
def records(n):
    # SFN-like directories: 16 root buckets * 16 subdirectories * 8 leaves.
    # Max 8 files per leaf; max 16 siblings at each upper level.
    # Four path components, <= 16+16+8+4 readdir calls incl EOD;
    # root also contains sd2snes, still below R17 cap64.
    rows=[]
    for i in range(n):
        unit=i//4
        g=0 if unit%13==0 else unit*17+7
        variant=i%4
        # Long shared-prefix titles stress comparator; CP1252 and Unicode
        # display (not path) are separate cases.
        name=("Quest %05d"%(n//4-unit))
        if unit%19==0:name="Café "+name
        if unit%23==0:name="A"*64+" "+name
        if unit%29==0:name="Twin"
        if unit%31==0:name="Z\U00010000 "+name
        if variant==3:name+=" JP"
        region=("USA","USA","Europe","Japan")[variant]
        kind=(1,1,2,1)[variant];rev=(0,2,255,1)[variant]
        if i%41==0:region=""
        if i%47==0:kind,rev=0,255
        leaf=i//8
        # 2048 leaves maximum: 16 x 16 x 8.
        path="B%02X/S%02X/L%02X/%s%05d.sfc"%(leaf//128,(leaf//8)%16,leaf%8,
              "Café-" if i%37==0 else "Game-",i)
        if i%113==0:
            path=path.rsplit("/",1)[0]+"/"+("Long name "*12)+("%05d.sfc"%i)
        if i%127==0:path=path.rsplit("/",1)[0]+"/日本-%05d.sfc"%i
        present=i%17!=0
        representable=True
        try:path.encode("cp1252")
        except UnicodeEncodeError:representable=False
        rows.append(dict(original=i,g=g,path=path,title=name,region=region,kind=kind,
          rev=rev,label=region+" Rev "+str(rev),present=present,eligible=present and representable,
          developer=("Studio %02d"%(unit%19) if unit%11 else ""),
          genre=("Action","Puzzle","RPG","")[unit%4],
          chip=("None","SA-1","Super FX","")[unit%4],
          players=(unit%4),year=1985+unit%15 if unit%7 else 0))
    # Keep physical v1 monotonic. Stable original order within group.
    rows.sort(key=lambda r:r["g"])
    for i,r in enumerate(rows):r["ordinal"]=i
    return rows

def encode(rows):
    strings=bytearray(b"\0"); offsets={"":0}
    def off(s):
        if s not in offsets:offsets[s]=len(strings);strings.extend(s.encode("utf-8")+b"\0")
        return offsets[s]
    genres={s:i+1 for i,s in enumerate(sorted({r["genre"] for r in rows}-{""}))}
    devs={s:i+1 for i,s in enumerate(sorted({r["developer"] for r in rows}-{""}))}
    chips={s:i+1 for i,s in enumerate(sorted({r["chip"] for r in rows}-{""}))}
    payload=bytearray()
    for r in rows:
        fields=[r["path"],r["title"],r["developer"],r["genre"],r["chip"],str(r["players"]) if r["players"] else "",r["region"],r["label"]]
        payload.extend(struct.pack("<9IH4B3H",*[off(s) for s in fields],r["g"],r["year"],r["rev"],r["kind"],0,r["players"],genres.get(r["genre"],0),devs.get(r["developer"],0),chips.get(r["chip"],0)))
    start=32+len(payload)
    return struct.pack("<8s4H4I",b"S2LIBIDX",1,32,48,0,len(rows),32,start,start+len(strings))+payload+strings

def expected(rows):
    groups=defaultdict(list)
    for r in rows:
        if r["eligible"]:groups[(1,r["g"]) if r["g"] else (2,r["ordinal"])].append(r)
    def priority(r):return (not bool(r["region"]),{1:0,2:1,0:2}[r["kind"]],-r["rev"] if r["kind"]==1 else 0,r["ordinal"])
    reps=[min(v,key=priority) for v in groups.values()]
    reps.sort(key=lambda r:(fold(r["title"]),r["ordinal"]))
    def ords(v):return [r["ordinal"] for r in v]
    def view(q):
        found=[r for r in reps if fold(q) in fold(r["title"])]
        return {"total":len(found),"first":ords(found[:10]),"second":ords(found[10:20]),"last":ords(found[-10:])}
    # Numeric sort golden for future I2 (not supported by frozen R12 adapter).
    sorts={}
    for key in ("year","players","genre","developer","chip"):
        for desc in (False,True):
            known=[r for r in reps if r[key]]
            unknown=[r for r in reps if not r[key]]
            known.sort(key=lambda r:r[key],reverse=desc)
            sorts[key+("_desc" if desc else "_asc")]=ords((known+unknown)[:10])
    return {"records":len(rows),"eligible":sum(r["eligible"] for r in rows),
            "titles":view(""),"queries":{q:view(q) for q in ("Quest","TWIN","jp","missing","AAAAAAAAAAAA")},
            "future_sort_first":sorts,
            "representative_sha256":hashlib.sha256(b"".join(struct.pack("<I",r["ordinal"]) for r in reps)).hexdigest()}

def generate(root,n,files):
    root.mkdir(parents=True,exist_ok=False)
    rows=records(n);blob=encode(rows)
    d=root/"sd2snes";d.mkdir();(d/"library.idx").write_bytes(blob)
    if files:
        for r in rows:
            if r["present"]:
                p=root/r["path"];p.parent.mkdir(parents=True,exist_ok=True)
                p.write_bytes(b"Synthetic LM-R16 placeholder; NOT A ROM\n")
    # independent expected computation uses source objects, not parser output.
    result=expected(rows);result.update(index_size=len(blob),index_sha256=hashlib.sha256(blob).hexdigest(),files_materialized=files)
    (root/"expected.json").write_text(json.dumps(result,indent=2,ensure_ascii=False)+"\n",encoding="utf-8")
    # machine-readable independent per-record availability for memory benchmark
    (root/"availability.bin").write_bytes(bytes(r["eligible"] for r in rows))
    # actual FAT/host paths can be generated separately, never deploy on a card.
    print(json.dumps({"n":n,**{k:result[k] for k in ("index_size","index_sha256","eligible","titles")}},ensure_ascii=False))
if __name__=="__main__":
    p=argparse.ArgumentParser();p.add_argument("new_root",type=pathlib.Path);p.add_argument("n",type=int,choices=SIZES);p.add_argument("--files",action="store_true");a=p.parse_args();generate(a.new_root,a.n,a.files)
