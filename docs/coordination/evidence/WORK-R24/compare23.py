"""From exact R23 review root. Reuse linked R23 processor, C and pair guard.
Borrow only R24 host clock, latency injection and isolated reset per case."""
import os
from pathlib import Path
d=Path(__file__).resolve().parent
a=(d.parent/'WORK-R23/test.py').read_text()
b=(d/'test.py').read_text()
a=a[:a.index("(tmp/'joint.c').write_text(j)")] + b[b.index('j=j.replace("static uint32_t'):b.index('setup=(old/')] + a[a.index('setup=(old/'):]
a=a.replace("exec((here/'cases.py').read_text())","exec((here/'cases.py').read_text().split('if os.getenv(\"INGRESS\")')[0])")
a=a.replace('env={}',"""cpu=cpu.replace('        here=pc','        if getattr(box,"stuck",False) and pc==resident["i1_rpoll"]:y=1;ram[wram["i1_budget"]]=1\\n        here=pc')
env={}""")
os.environ.update(REVIEW23='1',ARM23='src/obj-mk3-stm32')
exec(a)
exec((d/'ingress.py').read_text().split('@isolate')[0])
@isolate
def compare(f):
    boot()
    lib.custom(0);lib.prompt(4 if f=='profile' else 5,0)
    lib.latency(1750,751 if f=='slow' else 0)
    class Old(Pad):
        def write(self,a,v):
            if a==cmd and ((v==85 and f=='exit') or (v==91 and not self.ops and f=='hello')):
                lib.inject_ticks(500)
            super().write(a,v)
            if a==cmd and v==3 and f in ('profile','slow'):self.stuck=True
            if a==cmd and v==85 and f=='exit':
                assert counters()[1] and lib.joint_read(cmd)==0
                raise Refused
            if a==cmd and v==91 and f=='hello':
                assert counters()[2]==1
                raise Refused
    bus=Old(f)
    if f=='video':bus.case='no-vblank'
    try:
        end,sp=env['run'](bus,env['rom'],env['caller'])
        if f=='video':
            assert end==env['labels']['i1_stop'] and bus.blanked and not bus.ops
            print('R23 PASS forced blank with missing VBlank',hex(end),counters(),flush=True)
            return
        assert end==env['resident']['i1_rspin'] and not bus.blanked and bus.mem[0x212c]==0 and not bus.ops
        print('R23 PASS unblanked backdrop terminal reproduced',f,hex(end),counters(),flush=True)
    except Refused:
        print('R23 PASS late acceptance reproduced',f,counters(),flush=True)
for f in ('profile','slow','exit','hello','video'):compare(f)
