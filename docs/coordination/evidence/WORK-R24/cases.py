def counters():return [lib.joint_counter(i) for i in range(9)]
def boot(mode=0,file='card.img'):
    assert lib.joint_open(os.fsencode(fixture/file),mode)==0
def write(a,data):
    for i,v in enumerate(data):lib.joint_write(a+i,v)
def read(a,n):return bytes(lib.joint_read(a+i) for i in range(n))
def send(op):
    lib.joint_write(cmd,op)
    lib.joint_step()
def native():
    send(3)
    assert read(si,3)==b'SI\2' and read(si+48,6)==b"3.0.1\0" and not counters()[0]
    send(85)
    assert not lib.joint_reacquire()
boot()
native()
write(param+8,b'\1')
send(80)
native()
for action in ('stale','expired','ordinary','replay'):
    write(param,b'I2GO'+bytes(4)+b'\1')
    send(80)
    id=read(param,4)
    assert int.from_bytes(id,'little')
    if action=='expired':lib.expire()
    if action in ('ordinary','replay'):native()
    write(param,b'I2-ADMIT'+(bytes(4) if action=='stale' else id))
    native()
    assert not any(read(param,12))
print('PASS native SI2 before/after FM and stale/expired/replayed intent')
for tour,clock in [(0,0),(4,0),(5,1)]:
    lib.prompt(tour,clock)
    write(param,b"I2GO"+bytes(4)+b"\1")
    send(80)
    write(param,b"I2-ADMIT"+read(param,4))
    native()
    assert not any(read(param,12))
    print("PASS rejected prompt",tour,clock)
lib.prompt(5,0)
for variant in range(1,5):
    lib.custom(variant)
    write(param,b"I2GO"+bytes(4)+b"\1")
    send(80)
    write(param,b"I2-ADMIT"+read(param,4))
    native()
    assert not any(read(param,12))
    print("PASS rejected external or remapped assets",variant)
lib.custom(0)
for n in (0,1,10,11):
    image=bytearray((fixture/'card.img').read_bytes())
    strings=bytearray(1)
    def add(s):
        pos=len(strings)
        strings.extend(s.encode()+b'\0')
        return pos
    rec=bytearray()
    image[33*512:34*512]=bytes(512)
    for k in range(max(n,1)):
        t=f'T{k:02}'
        if n:
            p=33*512+k*32
            image[p:p+12]=t.encode()+b'     SFC '
        rec.extend(struct.pack('<9IH4B3H',add('I1/'+t+'.SFC'),add(t),0,0,0,0,0,0,0,0,255,0,0,0,0,0,0))
    start=32+len(rec)
    blob=struct.pack('<8s4H4I',b'S2LIBIDX',1,32,48,0,max(n,1),32,start,start+len(strings))+rec+strings
    assert len(blob)<=1024
    image[36*512:36*512+len(blob)]=blob
    struct.pack_into('<I',image,34*512+32+28,len(blob))
    (fixture/f'{n}.img').write_bytes(image)
class Refused(Exception):pass
class Pad(JointBus):
    def __init__(self,case):
        super().__init__('positive',0)
        self.ops=[]
        self.pages=[]
        self.epochs=[]
        self.fault=case
        self.keys=iter([4,0,8,0,1,0,2,0,128])
        self.last=None
    def read(self,a):
        if a==0x4016:
            b=self.bits>>7&1
            self.bits<<=1
            return b
        return super().read(a)
    def write(self,a,v):
        if a==0x4016 and v==1:
            page=self.ops.count(22)
            if page and self.ops[-1] in (22,31):
                self.bits=next(self.keys,128)
                if len(self.pages)<page:
                    self.pages.append([bytes(x+32 for x in self.vram[2*(0x881+r*32):2*(0x881+r*32)+60:2]).rstrip() for r in range(10)])
            else:self.bits=128 if self.fault=='busy' else 0
        if a!=cmd or v!=91:return super().write(a,v)
        req=bytearray(read(param,12))
        op,seq,off=struct.unpack_from('<BBH',req)
        assert seq==len(self.ops)%256
        self.ops.append(op)
        inject={'seq':(27,0,1),'end':(22,0,2),'badcap':(26,0,4),
                'token':(28,0,4),'nonce':(28,0,8),'context':(28,8,4),
                'ticket':(28,8,8),'epoch':(28,16,4),'reserved':(28,16,8),
                'fragment':(28,8,2),'commit':(30,0,8)}
        if self.fault=='end' and op==22:off=0
        bad=False
        if self.fault in inject:
            code,offset,i=inject[self.fault]
            if (op,off)==(code,offset):
                req[i]^=1
                write(param,req)
                bad=op!=28 or i==2
        if op==29 and self.fault in ('token','nonce','context','ticket','epoch','reserved'):bad=True
        if op==29 and self.fault=='drain':lib.late();bad=True
        if op==28 and self.fault=='upload-timeout':lib.expire();bad=True
        if op==30:
            self.last=bytes(req)
            assert not any(read(0x2afd,2)+read(0x2af9,2))
            if self.fault=='reset':lib.reset_now();bad=True
            if self.fault=='missing':
                lib.expire();lib.joint_step()
                assert not counters()[7] and not lib.joint_read(cmd)
                raise Refused
        super().write(a,v)
        if bad:
            assert lib.joint_read(cmd)==91 and not counters()[7]
            raise Refused
        if op==26:self.epochs.append(read(param+8,4))
        if op==26 and self.fault=='abort':
            assert lib.abort_then_return(int.from_bytes(self.epochs[0],'little'),int.from_bytes(req[4:8],'little'),seq+1)
            raise Refused
        if op==30:assert self.ops[-6:]==[27,28,28,28,29,30]
def run(case):
    bus=Pad(case)
    end,sp=env['run'](bus,env['rom'],env['caller'])
    return bus,end,sp
if os.getenv("INGRESS"):
    exec((here/"ingress.py").read_text())
    raise SystemExit
if os.getenv("CONTINUOUS"):
    exec((here/"continuous.py").read_text())
    raise SystemExit
for n in ([] if os.getenv('NEG_ONLY') else [4,0,1,10,11]):
    boot(file='card.img' if n==4 else f'{n}.img')
    b,end,sp=run('ok')
    print(n,counters(),b.pages,hex(end),hex(sp),flush=True)
    assert end==env['resident']['i2_spin'] and counters()[7]==1
    assert b.ops.count(31)==11 and b.ops[:2]==[16,26] and not lib.joint_reacquire()
    base_diag=env['wram']['i2_times']
    diag=struct.unpack('<20I',bytes(b.mem[base_diag+i] for i in range(80)))
    assert diag[1]==0x40000 and diag[3]==1 and diag[5]==diag[7]>0 and diag[11]>0
    assert diag[9]==0xffffffff and diag[14]>=diag[16]==diag[17]+diag[18] and diag[19]==1
    print('DIAG simulated ticks/count',diag)
    expected=[b'Alfa',b'Aurora',b'Beta',b'Cafe'] if n==4 else [f'T{k:02}'.encode() for k in range(n)]
    assert [list(filter(None,p)) for p in b.pages]==([expected[:10],expected[10:],expected[:10]] if n>10 else [expected])
    lib.resume_native()
    native()
    b2,_,_=run('ok')
    assert counters()[7] and b.epochs!=b2.epochs
    print('PASS repeat generation',n,b.epochs,b2.epochs)
    assert not lib.i1_wire_exchange(b2.last,C.create_string_buffer(12),int.from_bytes(b2.epochs[0],'little'),int.from_bytes(b2.last[4:8],'little'))
    print('PASS duplicate COMMIT refused')
    if n==4:native_trace()
for case in 'abort seq end badcap token nonce context ticket epoch reserved fragment commit drain reset missing upload-timeout'.split():
    boot(file='1.img')
    try:run(case)
    except Refused:
        assert not counters()[7]
        print('PASS refusal',case,flush=True)
    else:raise AssertionError(case)
for mode,file in [(m,'1.img') for m in (32,33,34,35,37,38,39,40,41,42,43,44)]+[(0,'bad-id.img'),(0,'bad-crc.img')]:
    boot(mode,"card.img" if file.startswith("bad-") else file)
    if file.startswith("bad-"):
        native()
        lib.swap_media(os.fsencode(fixture/file))
    b,end,sp=run('restore')
    assert not counters()[7] and counters()[4] and (mode in (32,34) or counters()[6])
    print('PASS no native release on fault',mode,file)
    if mode==37:assert read(cmd,1)==b'\x0a'
boot()
b,end,sp=run('busy')
assert counters()[7] and not b.pages and b.ops.count(22)==2
print('PASS B during BUSY -> finish END CLOSE END DIAG RETURN')
boot(31,'1.img')
b,end,sp=run('close')
assert not counters()[7] and 27 not in b.ops and not lib.i1_storage_close_ok()
assert lib.i1_storage_open(C.byref(C.c_uint()))==6
print('PASS FatFs close error sticky, reopen blocked')
# Independent locked gate. No MCU emulation or CAP allowed.
lock=env['Bus']('locked')
pc,_=env['run'](lock,env['default'],env['symbols']('i1-memtest',locked)['show_memtest'])
assert pc==env['symbols']('i2-resident',locked)['i1_rspin'] and not lock.commands
print('PASS locked gate, zero MCU commands')
pending=env['Bus']('cover')
pc,_=env['run'](pending,env['rom'],env['caller'])
assert not pending.commands
print('PASS pending cover refuses before restage',hex(pc))
