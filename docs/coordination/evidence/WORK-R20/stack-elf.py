"""Conservative per-root direct call-chain stack from the final ARM ELF and LTO .su."""
from collections import defaultdict
from pathlib import Path
import re
import subprocess
import sys

elf=Path(sys.argv[1])
objdump=sys.argv[2] if len(sys.argv)>2 else "arm-none-eabi-objdump"
code=subprocess.check_output([objdump,"-d",elf],text=True)
funcs={}
frames={}
for file in sorted(elf.parent.glob("sd2snes-intermediate.elf.ltrans*.su")):
    for line in file.read_text().splitlines():
        match=re.fullmatch(r".*?:\d+:\d+:([^\t]+)\t(\d+)\t(.*)",line)
        if match:
            name,size,kind=match.groups()
            frames[name]=(int(size),kind)
for line in code.splitlines():
    begin=re.match(r"^[0-9a-f]+ <([^>]+)>:",line)
    if begin:
        name=begin[1];funcs[name]=[]
    insn=re.match(r"\s*([0-9a-f]+):\s+(?:[0-9a-f]{4}\s+)+([a-z][\w.]*)\s*(.*)",line)
    if insn:funcs[name].append(insn.groups())
graph=defaultdict(set)
indirect=defaultdict(list)
for name,insns in funcs.items():
    for addr,op,operand in insns:
        target=re.search(r"<([^>]+)>",operand)
        if target and op in ("bl","blx","b","b.n","b.w") and target[1] in funcs and target[1]!=name:
            graph[name].add(target[1])
        if op in ("blx","bx") and re.match(r"r(?:\d+|ip)\b",operand):
            indirect[name].append((addr,op,operand))

# The names and pointer slots below were cross-checked with this ELF and
# i1_lm_open -> lm_i1_init -> LM-R12. Candidate overestimates STAT sites.
def one(prefix):
    return next(n for n in funcs if n==prefix or n.startswith(prefix+".lto_priv."))
def resolve(site,targets):
    for n,insns in indirect.items():
        for item in insns[:]:
            if item[0]!=site:continue
            graph[n].update(one(t) for t in targets)
            insns.remove(item)
            print(f"closure {n}@{site}: {', '.join(targets) or 'NULL on I1 path'}")
            return
    raise AssertionError(site)
resolve("8028a08",("i1_storage_read",))
resolve("80117f8",("counted","bridge_stat","i1_storage_stat"))
resolve("8011afc",("counted","bridge_stat","i1_storage_stat"))
resolve("80161a2",())  # LM clock callback explicitly NULL
resolve("80269bc",())  # same LM clock callback
resolve("801504c",("i1_storage_stat",))
resolve("8028958",("bridge_stat",))
resolve("802361e",())  # fileman_bank supplies NULL pump
for site,_,_ in indirect["internal_nprintf"][:]:
    resolve(site,("outchar","outstr"))

def frame(name):
    for identity in (name,name.split(".lto_priv.")[0]):
        if identity in frames:
            size,kind=frames[identity]
            return size,"" if kind=="static" else kind
    # Library/assembly without compiler metadata: sum all explicit allocations
    # (overestimates separate paths) and flag a nonrecognized SP update.
    size=0;unknown=""
    for _,op,arg in funcs[name]:
        if op.startswith("push") or (op in ("stmdb","stmdb.w") and arg.startswith("sp!")):
            regs=re.search(r"\{([^}]+)\}",arg)
            if not regs:unknown="unparsed register allocation";continue
            size+=4*len(regs[1].split(","))
        elif op.split(".")[0]=="sub" and arg.startswith("sp,"):
            m=re.search(r"#(\d+)",arg)
            if m:size+=int(m[1])
            else:unknown="dynamic sp adjustment"
        elif op=="vpush":
            registers=re.findall(r"d(\d+)",arg)
            if not registers:unknown="unparsed vector allocation"
            elif "-" in arg:size+=8*(int(registers[-1])-int(registers[0])+1)
            else:size+=8*len(registers)
        elif op=="vstmdb" or (re.match(r"(mov|bic|and)",op) and arg.startswith("sp,")):
            unknown="unresolved SP update"
    return size,unknown

def maximum(root):
    unresolved=set()
    memo={}
    def walk(name,parents):
        if name in parents:
            unresolved.add(f"cycle {' → '.join((*parents,name))}");return 0,()
        if name in memo:return memo[name]
        size,unknown=frame(name)
        if unknown:unresolved.add(f"{name}: {unknown}")
        for a,op,r in indirect[name]:unresolved.add(f"{name}@{a}: {op} {r}")
        score,path=max((walk(child,(*parents,name)) for child in graph[name]),default=(0,()))
        value=(size+score,(name,*path));memo[name]=value;return value
    score,path=walk(root,())
    return score,path,sorted(unresolved)

def selected(prefix):
    return next(name for name in funcs if name==prefix or name.startswith(prefix+".lto_priv."))
for phase,root,main in (("boot readback","i1_boot_verify",True),("restage","fileman_bank",True),
                        ("prepare","verify",True),("admission/session","library_i1_enter",True),
                        ("reader pump","i1_wire_pump",False),("FatFs stat","i1_storage_stat",False),
                        ("SysTick","SysTick_Handler",False),("TIM2","TIM2_IRQHandler",False)):
    score,path,holes=maximum(selected(root))
    if main:score+=frame("main")[0];path=("main",*path)
    print(f"{phase}: direct-chain {score} B = "+" -> ".join(f"{n}[{frame(n)[0]}]" for n in path))
    for h in holes:print("  unresolved:",h)
print("External branches counted with the caller retained; phase prefixes omit unrelated main branches.")
print("Indirect targets, interrupt context and exception frames are separate from direct-chain totals.")
