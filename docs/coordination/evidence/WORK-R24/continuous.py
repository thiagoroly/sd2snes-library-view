boot()
b,end,sp=run('ok')
assert counters()[7] and end==env['resident']['i2_spin']
print('RESTORED',counters(),read(ack,1))
stock=os.getenv("STOCK")
if stock:
    menu=(out/"m3nu.bin").read_bytes()
    C.memmove(base+0xc00000,menu,len(menu))
s9=C.CDLL('/tmp/s9x23.so')
callback=C.CFUNCTYPE(C.c_int,C.c_uint)
log=[]
@callback
def request(op):
    log.append(op)
    print('NATIVE',frame,hex(op),read(param,12).hex())
    if op==10:print('READDIR',lib.root_request(),read(0xdc0000,14));lib.resume_native()
    elif op==80 and os.getenv("PANEL"):pass
    elif op in (80,3,85,91):lib.joint_step()
    return 0
s9.retro_i2_start.argtypes=[C.c_void_p,callback]
s9.retro_i2_vram.restype=C.c_void_p
s9.retro_i2_ram.restype=C.c_void_p
frame=-1
assert s9.retro_i2_start(base,request)
for frame in range(240):
    pc=s9.retro_i2_frame(0)
    if frame%30==0:print('frame',frame,hex(pc),s9.retro_i2_pixels(),hex(s9.retro_i2_hash()&0xffffffff))
v=C.string_at(s9.retro_i2_vram(),65536)
print('VRAM',v[::2].find(b'I1'),v[::2].find(b')\x11'),read(cmd,4))
def snap(name):
    s9.retro_i2_screen.restype=C.c_void_p
    w,h=s9.retro_i2_width(),s9.retro_i2_height()
    pix=C.string_at(s9.retro_i2_screen(),2*w*h)
    rgb=b''.join(bytes((v>>11<<3,(v>>5&63)<<2,(v&31)<<3)) for v, in struct.iter_unpack('<H',pix))
    (tmp/(name+'.ppm')).write_bytes(f'P6\n{w} {h}\n255\n'.encode()+rgb)
    import hashlib
    print(name,w,h,s9.retro_i2_pixels(),hashlib.sha256(rgb).hexdigest(),tmp)
    assert s9.retro_i2_pixels()>(230 if name in ("slow","timeout","refusal") else 300)
    if name in ('again','unhide'):
        assert hashlib.sha256(rgb).hexdigest()=='1fd536c6bbd7967d5e788609bdf189e800d71c83f6964a85012128f4d9b98f2a'
snap('browser')
def key(id,n=14):
    global frame
    for i in range(n):
        frame+=1
        pc=s9.retro_i2_frame(1<<id if i<3 else 0)
    print('pad',id,hex(pc))
key(9,35)
snap('menu')
for _ in range(3):key(5)
if stock:
    snap("stock")
    assert log==[10] and s9.retro_i2_pixels()>80000
    print("PASS opt-out browser and fourth row, no experimental command")
    raise SystemExit
if os.getenv("PANEL"):
    lib.prompt(4,0)
    key(8,75)
    def panel(name,prefix):
        tiles=C.string_at(s9.retro_i2_vram()+0x09a5*2,48)[::2]
        s=''.join(' 0123456789ABCDEFPLMT?'[i] for i in tiles)
        print(name,s)
        assert s.startswith(prefix) and int(s[-4:],16)>=32
        snap(name)
    panel('slow','24 C01 P02 L00 M00 T')
    if os.getenv('STALL'):
        for frame in range(400,4000):
            if s9.retro_i2_frame(0)==env['resident']['i1_rspin']:break
        else:raise AssertionError('unbounded FM')
        for _ in range(60):assert s9.retro_i2_frame(0)==env['resident']['i1_rspin']
        assert log==[10,80]
        print('terminal after',frame-400+76,'frames from A including dispatch')
        panel('timeout','24 C01 P02 L04 M00 T')
        print('PASS full FM timeout and 60 additional frames')
        raise SystemExit
    lib.joint_step()
    key(0,40)
    panel('refusal','24 C02 P03 L06 M25 T')
    assert log==[10,80,3] and s9.retro_i2_frame(0)==env['resident']['i1_rspin']
    print('PASS delayed FM and retained onboarding refusal')
    raise SystemExit
key(8,100)
snap('again')
key(1,25)
snap('diag')
if os.getenv('TOGGLE'):
    key(1,25)
    snap('unhide')
key(0,25)
print('back',counters(),hex(s9.retro_i2_frame(0)))
assert counters()[7]
assert s9.retro_i2_frame(0)==env['resident']['i2_spin'] and s9.retro_i2_resume()==0
print("PASS zero CPU mailbox access after COMMIT to reset")
s9.retro_reset()
for frame in range(500,600):s9.retro_i2_frame(0)
snap('back')
assert log[:4]==[10,80,3,85] and log[4:-1]==[91]*138 and log[-1]==10,log
assert read(ack,1)==b'U' and read(0xdc0000,10)==b' <dir>I1/\0'
native()
print('PASS continuous root, X down x3 A, Y, B, spin, reset, root, SI2')
