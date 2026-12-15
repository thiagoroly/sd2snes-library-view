# Separate native trace. The APU/graphics, CIC, CJK and cover routines are not emulated.
def native_trace():
    sym=env['symbols']
    main=sym('i1-main')
    fs=sym('filesel')
    skip={sym('cover')['cover_sync_before_cmd'],sym('ui')['hide_cursor'],
          sym('ui')['draw_loading_window'],sym('i1-menubggate')['bgx_flush_gate']}
    class Native:
        case='native'
        def __init__(self):
            from collections import defaultdict
            self.mem=defaultdict(int)
        def read(self,a):
            if 0x2a00<=a<0x2b00 or a>=0xff0000:return lib.joint_read(a)
            return self.mem[a]
        def write(self,a,v):
            if 0x2a00<=a<0x2b00 or a>=0xff0000:lib.joint_write(a,v)
            else:self.mem[a]=v
    assert read(ack,1)==b'U' and not any(read(0x2afd,2))
    src=cpu[cpu.index('def run('):]
    src=src.replace('if case!="locked":','if case=="positive":')
    src=src.replace('        here=pc','''        if pc in native_stops:return pc,low_sp
        here=pc''')
    src=src.replace('if code==0x89:', '''if code==0x82:
            delta=fetch(2)
            pc+=delta if delta<32768 else delta-65536
        elif code==0x08:push(bits,1)
        elif code==0x28:bits=pull(1)
        elif code==0x8b:push(dbr,1)
        elif code==0x89:''')
    src=src.replace('            if code in (0x20,0x22):','''            if (target if far else (pc&0xff0000)|target) in skip:continue
            if code in (0x20,0x22):''')
    native_env=dict(env,skip=skip)
    exec(src,native_env)
    box=Native()
    def segment(start,stop):
        native_env['native_stops']={stop}
        assert native_env['run'](box,env['rom'],start)[0]==stop
    segment(main['GAME_MAIN'],main['coldboot'])
    segment(main['cb_wait_mcu'],main['cb_mcu_up'])
    segment(fs['filesel_init'],fs['filesel_request_filelist_wait_mcu'])
    assert read(cmd,1)==b'\x0a' and read(ack,1)==b'\0'
    assert read(param,3)==bytes.fromhex('0000ff') and read(param+4,3)==bytes.fromhex('0000db')
    assert read(0xff0000,2)==b'/\0'
    print('PASS linked native slices GAME_MAIN->coldboot, cb_wait_mcu->cb_mcu_up, filesel_init->READDIR / FF0000 DB0000')
