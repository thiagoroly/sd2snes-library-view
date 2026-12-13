"""Drive existing 65816 opcode model against real cooperative MCU code."""
import ctypes as C
import os
from pathlib import Path
import sys

active, locked, out, evidence, fixture = map(Path,sys.argv[1:])
source=evidence/"WORK-R19/linked-local.py"
# Import only the interpreter and linked-map checks; do not replay its scripted MCU suite.
env={"__name__":"joint_65816"}
sys.argv=[str(source),*map(str,(active,locked,out,evidence,fixture/"coverage.json"))]
exec(compile(source.read_text().split('\nfor case in ("locked"',1)[0],source,"exec"),env)
lib=C.CDLL(str(fixture.resolve()/"joint.so"))
lib.joint_open.argtypes=[C.c_char_p,C.c_int]
lib.joint_open.restype=C.c_int
for name in ("joint_read","joint_counter"):
    f=getattr(lib,name)
    f.argtypes=[C.c_uint]
    f.restype=C.c_uint
lib.joint_write.argtypes=[C.c_uint,C.c_uint]
lib.joint_write.restype=None
lib.joint_step.argtypes=[]
lib.joint_step.restype=None
lib.joint_reacquire.argtypes=[]
lib.joint_reacquire.restype=C.c_int
cmd,ack,param,si=(env[x] for x in ("cmd","ack","param","si"))

for mode,file,status in ((0,"wrong.img",-2),(0,"short.img",-1),(3,"card.img",-1),
                         (4,"card.img",-1),(5,"card.img",-1),(6,"card.img",-3),(14,"card.img",-3)):
    got=lib.joint_open(os.fsencode(fixture/file),mode)
    assert got==status,(file,mode,got)
    assert lib.joint_counter(0)==0
    print("PASS no CPU fetch",file,mode,got)

original=env["slice_rom"]
def visible(start,end,image=env["rom"]):
    if image is env["rom"]:return bytes(lib.joint_read(a) for a in range(start,end))
    return original(start,end,image)
env["slice_rom"]=visible

class JointBus(env["Bus"]):
    def __init__(self,case,mode):
        super().__init__(case)
        self.mode=mode
    @property
    def proved(self):
        return bool(lib.joint_counter(0) and lib.joint_counter(1))
    @proved.setter
    def proved(self,_):pass
    def read(self,a):
        if cmd<=a<param+12 or si<=a<si+152 or 0xffaa00<=a<0xffaa07:
            assert not lib.joint_counter(4),"CPU mailbox after real FENCE"
            if a==cmd and self.mode==9 and lib.joint_counter(6):
                return 0
            return lib.joint_read(a)
        return super().read(a)
    def write(self,a,v):
        if cmd<=a<param+12 or si<=a<si+152:
            assert not lib.joint_counter(4),"CPU mailbox write after real FENCE"
            lib.joint_write(a,v)
            if a==cmd:
                self.commands.append(v)
                lib.joint_step()
            return
        return super().write(a,v)

for mode,case in ((8,"failed-restage"),(9,"restage-timeout"),(10,"failed-restage"),
                  (11,"failed-restage"),(12,"failed-restage"),(13,"failed-restage"),
                  (15,"restage-timeout"),(16,"failed-restage"),(17,"failed-restage"),
                  (7,"positive"),(0,"positive")):
    assert lib.joint_open(os.fsencode(fixture/"card.img"),mode)==0
    # Inject an earlier SI2 ID in PSRAM. CPU must clear it before the real exchange.
    lib.joint_write(si,ord("S"))
    lib.joint_write(si+1,ord("I"))
    for off,b in enumerate(b"3.0.1-I1B8-01"):lib.joint_write(si+48+off,b)
    bus=JointBus(case,mode)
    # The native manual viewer may borrow C5. Restage must replace it.
    lib.joint_write(0xc56616,0)
    terminal,sp=env["run"](bus,env["rom"],env["caller"])
    seen=[lib.joint_counter(x) for x in range(7)]
    if case=="positive":
        assert seen[0]==1 and seen[1]>1 and seen[2]==1 and seen[4]==1,seen
        assert bus.commands[:3]==[0x50,3,0x55] and set(bus.commands[3:])=={0x5b}
        def line(i):
            off=2*(0x0801+(i+2)*32)
            data=bus.vram[off:off+60]
            assert not any(data[1::2])
            return bytes(v+32 for v in data[::2]).rstrip().decode()
        assert [line(i) for i in range(2,6)]==["Alfa","Aurora","Beta","Cafe"],[line(i) for i in range(2,6)]
        assert all(not line(i) for i in range(6,12))
        assert line(13).startswith("4DBB7A54 0264 ") and line(14)=="FENCE SENT - POWER OFF"
        assert line(13).endswith(f"{seen[3]-1:04X}")
        assert lib.joint_reacquire()==0
        print("VRAM",*[line(i) for i in (2,3,4,5,13,14)])
    else:
        assert seen[2]==seen[3]==seen[4]==0,seen
        assert terminal==env["resident"]["i1_rspin"]
        assert not seen[1]
    print(f"PASS mode={mode}: commands={bus.commands[:3]} seal/rdy/hello/frames/fence/sectors/reset={seen} terminal={terminal:06X} sp={sp:04X}")
