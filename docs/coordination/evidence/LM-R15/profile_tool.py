"""Read-only CLI: author candidate or verify pinned profile; JSON to stdout only."""
import argparse
import json
import pathlib
import sys
from validator import (Invalid, require, canonical_path, identity, bps, ips,
                       validate, MAX_ROM, MAX_PATCH, MAX_STAGES)

def keys(obj, expected):
    require(type(obj) is dict and set(obj)==set(expected), "SCHEMA")

def unique(pairs):
    obj={}
    for k,v in pairs:
        require(k not in obj, "DUPLICATE_JSON_KEY")
        obj[k]=v
    return obj

def load_json(path):
    with open(path,"rb") as f:
        raw=f.read(65537)
    require(len(raw)<=65536,"JSON_LIMIT")
    return json.loads(raw,object_pairs_hook=unique)

def read_exact(root, path, cap):
    canonical_path(path)
    p=pathlib.Path(root)
    for component in path.split("/"):
        # Exact enumeration, not OS case-insensitive lookup. Host-only;
        # race-free resolution requires an immutable offline card snapshot.
        require(component.split(".")[0].upper() not in
                {"CON","PRN","AUX","NUL",*[f"COM{i}" for i in range(1,10)],
                 *[f"LPT{i}" for i in range(1,10)]},"PATH")
        matches=[x for x in p.iterdir() if x.name==component]
        require(len(matches)==1,"PATH_MISSING_OR_ALIAS")
        p=matches[0]
        require(not p.is_symlink(),"SYMLINK")
    require(p.is_file(),"NOT_FILE")
    with p.open("rb") as f:
        data=f.read(cap+1)
    require(len(data)<=cap,"FILE_LIMIT")
    return data

def process(root, doc, author):
    keys(doc, ("version","base","stages"))
    require(type(doc["version"]) is int and doc["version"]==1,"VERSION")
    base=doc["base"]
    keys(base, ("path","copier_header") if author else ("path","copier_header","identity"))
    original=read_exact(root,base["path"],MAX_ROM+512)
    header=base["copier_header"]
    require(type(header) is int and header in (0,512),"BASE_HEADER")
    require(header==(512 if len(original)%1024==512 else 0),"BASE_HEADER_SIZE")
    require(header<len(original)<=MAX_ROM+header,"BASE_SIZE")
    require(base["path"].lower().endswith((".sfc",".smc")),"BASE_TYPE")
    stages=doc["stages"]
    require(type(stages) is list and 1<=len(stages)<=MAX_STAGES,"STAGE_COUNT")
    current=original[header:]
    profile={"version":1,"base":{**base,"identity":identity(current)},"stages":[]}
    files={}; total=0
    for i,st in enumerate(stages,1):
        try:
            keys(st,("path","type","header") if author else
                 ("path","type","header","patch","input","output"))
            path=st["path"];canonical_path(path)
            require(path not in files,"DUPLICATE_PATCH")
            require(st["type"] in ("ips","bps") and path.lower().endswith("."+st["type"]),"PATCH_TYPE")
            patch=read_exact(root,path,MAX_PATCH)
            total+=len(patch);require(total<=64*1024*1024,"TOTAL_PATCH_LIMIT")
            files[path]=patch
            if author:
                before=identity(current)
                if st["type"]=="bps":
                    require(st["header"]=="headerless","BPS_CONVENTION")
                    current=bps(current,patch)
                else:
                    current,_=ips(current,patch,st["header"])
                profile["stages"].append({**st,"patch":identity(patch),
                                          "input":before,"output":identity(current)})
        except Invalid as exc:
            raise Invalid(f"stage {i}: {exc}") from None
    if not author:
        profile=doc
    result=validate(profile,original,files)
    # Authoring produces a candidate for explicit review, never an approval.
    return {"status":"candidate_review_required" if author else "verified_bytes",
            "profile":profile,"result":result}

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode",choices=("author","verify"))
    parser.add_argument("root")
    parser.add_argument("json")
    a=parser.parse_args()
    try:
        result=process(a.root,load_json(a.json),a.mode=="author")
    except (Invalid,OSError,UnicodeError,ValueError,KeyError,TypeError) as e:
        print(json.dumps({"status":"refused","error":str(e)},ensure_ascii=True),file=sys.stderr)
        return 1
    print(json.dumps(result,indent=2,ensure_ascii=True))
    return 0
if __name__=="__main__":
    sys.exit(main())
