#!/usr/bin/env python3
"""Run and check original scale benchmarks without changing frozen sources."""
import argparse,hashlib,json,pathlib,struct,subprocess,os
def verify(pages,e):
    assert [x["page"] for x in pages]==["first","second","reverse","TWIN","missing","warm"]
    for x in pages:
        name=x["page"]
        o=e["titles"] if name in ("first","second","reverse","warm") else e["queries"][name]
        assert x["status"]==1 and x["total"]==o["total"]
        assert x["ordinals"]==o["second" if name=="second" else "first"]
def main():
    p=argparse.ArgumentParser();p.add_argument("new_root",type=pathlib.Path);a=p.parse_args()
    src=pathlib.Path(__file__).resolve().parent
    root=a.new_root.resolve();root.mkdir(parents=True,exist_ok=False)
    env=dict(os.environ,ASAN_OPTIONS="detect_leaks=0")
    for name,file,flags in [
        ("bench","benchmark.c",["-O2"]),
        ("bench-san","benchmark.c",["-O1","-g","-fsanitize=address,undefined","-no-pie"]),
        ("reader-scale","reader-scale.c",["-O2"]),
        ("cache-bench","cache-benchmark.c",["-O2"])]:
        subprocess.run(["cc","-std=c99","-Wall","-Wextra","-Werror","-Wno-unused-function","-pedantic",*flags,str(src/file),"-o",str(root/name)],check=True)
    checks=0
    for n in (100,1000,8000,16000):
        data=root/str(n)
        subprocess.run(["python3",str(src/"scale-fixture.py"),str(data),str(n),"--files"],check=True)
        e=json.loads((data/"expected.json").read_text())
        assert hashlib.sha256((data/"sd2snes/library.idx").read_bytes()).hexdigest()==e["index_sha256"]
        for exe in ("bench","bench-san"):
            for mode in ("files","synthetic"):
                out=subprocess.check_output([str(root/exe),str(data),mode],text=True,env=env)
                (root/f"{n}-{exe}-{mode}.jsonl").write_text(out)
                pages=[json.loads(s) for s in out.splitlines()];verify(pages,e);checks+=len(pages)
        out=subprocess.check_output([str(root/"reader-scale"),str(data)],text=True)
        (root/f"{n}-reader.log").write_text(out)
        lines=out.splitlines()
        ords=[int(s.split()[1]) for s in lines if s.startswith("ORD ")]
        assert hashlib.sha256(b"".join(struct.pack("<I",i) for i in ords)).hexdigest()==e["representative_sha256"]
        assert ords[:10]==e["titles"]["first"] and ords[10:20]==e["titles"]["second"] and ords[-10:]==e["titles"]["last"]
        assert len(ords)==e["titles"]["total"]
        assert f'eligible={e["eligible"]}' in next(s for s in lines if s.startswith("GROUP "))
        for s in lines:
            if s.startswith("QUERY "):
                _,q,*vals=s.split();total=int(vals.pop().split("=")[1])
                assert total==e["queries"][q]["total"]
                assert list(map(int,vals))==e["queries"][q]["first"]+e["queries"][q]["second"]
        for slots in (2,4,8,16):
            out=subprocess.check_output([str(root/"cache-bench"),str(data),str(slots)],text=True)
            (root/f"{n}-cache-{slots}.log").write_text(out)
            pages=[json.loads(s) for s in out.splitlines() if s.startswith("{")]
            verify(pages,e);checks+=len(pages)
    assert checks==192
    print("PASS 192 pages, four full representative hashes and five reference queries per scale")
if __name__=="__main__":main()
