class Fault(Pad):
    stuck=False
    def read(self,a):
        if a==0x4212 and self.fault=='video' and self.mem[0x7e0fb2]==8:return 0
        return super().read(a)
    def write(self,a,v):
        f=self.fault
        op=lib.joint_read(param) if a==cmd and v==91 else None
        if a==cmd:
            if v==3 and f=='stale':lib.joint_write(param+8,lib.joint_read(param+8)^1)
            if (v==3 and f.startswith('serial')) or (v==85 and f.startswith('exit')) or (op==16 and f.startswith('hello')):
                lib.inject_ticks(int(f[-3:]))
            if (v==80 and f=='FM') or (v==3 and f=='SI') or (op==26 and f=='CAP') or (op and op not in (16,26) and f=='read'):
                lib.joint_write(a,v)
                self.stuck=True
                return
        super().write(a,v)
        if a==cmd:
            if (v==85 and f=='exit500') or (op==16 and f=='hello500'):
                assert lib.joint_read(cmd)==v
                self.stuck=True
            if v==3 and f in ('id','torn'):
                if f=='torn':lib.joint_write(si+522,lib.joint_read(si+522)^1)
                self.stuck=True
            if (op==16 and f=='wrongHello') or (op==26 and f=='wrongCap'):
                lib.joint_write(param+4,lib.joint_read(param+4)^1)
def isolate(fn):
    def fresh(*args,**kw):
        sys.stdout.flush()
        pid=os.fork()
        if pid==0:
            fn(*args,**kw)
            os._exit(0)
        assert os.waitpid(pid,0)[1]==0,args
    return fresh
@isolate
def check(f,p=3,l=6,m=0,mode=0,fm=0,siwait=0):
    boot(mode)
    lib.custom(0);lib.prompt(5,0)
    lib.latency(fm,siwait)
    if f=='busyCmd':lib.joint_write(cmd,99)
    if f=='badFM':lib.joint_write(0xffaa00,0)
    if 0x21<=m<=0x24:lib.custom(m-32)
    if m==0x25:lib.prompt(4,0)
    if m==0x26:lib.prompt(5,1)
    b=Fault(f)
    end,sp=env['run'](b,env['rom'],env['caller'])
    row=''.join(' 0123456789ABCDEFPLMT?'[i] for i in b.vram[0x134a:0x137a:2])
    print(f,row,counters(),hex(end),hex(sp),flush=True)
    if p==9:
        assert counters()[7] and b.pages and end==env['resident']['i2_spin']
        return
    assert row==f'24 C{p-1:02X} P{p:02X} L{l:02X} M{m:02X} T0000'
    assert not b.blanked and not counters()[7] and not counters()[4]
    assert end==(env['resident']['i1_rspin'] if p<=4 else env['labels']['i1_stop'])
    assert p>=5 or not b.ops
    if p==3 and m:assert not counters()[0] and read(cmd,1)==b'\3'
check('busyCmd',1,2)
check('badFM',1,3)
check('FM',2,4)
check('SI',3,7)
check('noRestage',m=0x11,mode=11)
check('stale',m=0x12)
check('clear',m=0x13,mode=55)
check('mapper',m=0x15,mode=13)
check('serial500',m=0x14)
check('serial501',m=0x14)
for m in range(0x21,0x27):check('profile',m=m)
check('overlay',m=0x30,mode=52)
check('slow500',m=0x31,siwait=500)
check('slow751',m=0x31,siwait=751)
check('blocked',m=0x32,mode=53,siwait=500)
check('quiet',m=0x41,mode=8)
check('drainFail',m=0x42,mode=54)
check('crc',m=0x43,mode=10)
check('id',3,7,mode=17)
check('torn',3,7,mode=8)
check('exit500',4,5)
check('hello500',5,17)
check('wrongHello',5,16)
check('wrongCap',6,16)
check('CAP',6,17)
check('read',7,17)
check('video',8,16)
for f in ('serial499','exit499','hello499'):check(f,9,fm=1750,siwait=499)
@isolate
def edge(mode):
    result=lib.joint_open(os.fsencode(fixture/'card.img'),mode)
    assert result==-3,(mode,result)
    print('boot post-theme mutation refused',mode,flush=True)
for mode in range(60,72):edge(mode)
print('PASS ingress matrix')
