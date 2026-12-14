#!/usr/bin/env python3
"""Reproducible benchmark driver. Requires checkout containing frozen LM-R12."""
import argparse,json,pathlib,subprocess,tempfile
from importlib.machinery import SourceFileLoader
fixture=SourceFileLoader("scale",str(pathlib.Path(__file__).with_name("scale-fixture.py"))).load_module()
def main():
    p=argparse.ArgumentParser();p.add_argument("new_root",type=pathlib.Path);p.add_argument("--files",action="store_true");a=p.parse_args()
    a.new_root.mkdir(parents=True,exist_ok=False)
    binary=a.new_root/"bench"
    src=pathlib.Path(__file__).with_name("benchmark.c")
    subprocess.run(["cc","-std=c99","-O2","-Wall","-Wextra","-Werror","-pedantic",str(src),"-o",str(binary)],check=True)
    for n in fixture.SIZES:
        root=a.new_root/str(n);fixture.generate(root,n,a.files)
        expected=json.loads((root/"expected.json").read_text())
        proc=subprocess.run([str(binary.resolve()),str(root),"files" if a.files else "synthetic"],capture_output=True,text=True,check=True)
        pages=[json.loads(line) for line in proc.stdout.splitlines()]
        checks=[]
        for page in pages:
            label=page["page"];oracle=expected["titles"] if label in ("first","second","reverse","warm") else expected["queries"][label]
            key="second" if label=="second" else "first"
            checks.append(page["ordinals"]==oracle[key] and page["total"]==oracle["total"])
        complete=[p["page"] for p in pages]==["first","second","reverse","TWIN","missing","warm"]
        print(json.dumps({"n":n,"mode":"posix" if a.files else "synthetic","sha256":expected["index_sha256"],"all_pages_match":complete and all(checks),"pages":pages}),flush=True)
if __name__=="__main__":main()
