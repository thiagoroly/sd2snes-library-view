"""Instruction traces of the linked gate/client against a deterministic MCU/PPU sink."""
from collections import defaultdict
from hashlib import sha256
from pathlib import Path
import json
import re
import struct
import sys
from zlib import crc32

active, locked, out, evidence, output = map(Path,sys.argv[1:])
rom=(active/"m3nu.bin").read_bytes()
default=(locked/"m3nu.bin").read_bytes()
control=(out/"m3nu.bin").read_bytes()
assert len(rom)==len(default)==len(control)==458752
for directory,image in ((active,rom),(locked,default),(out,control)):
    assert (directory/"menu.bin").read_bytes()==image
    assert (directory/"igmenu.bin").read_bytes()==(out/"igmenu.bin").read_bytes()
    print(directory.parent.name,len(image),sha256(image).hexdigest())

def symbols(name, directory=active):
    return {label:int(addr,16) for addr,label in re.findall(
        r"^\s*([0-9A-Fa-f]{6})\s+(\w+)\s*$",(directory/f"{name}.map").read_text(),re.M)}

def slice_rom(start,end,image=rom):
    return image[start-0xc00000:end-0xc00000]

resident=symbols("i1-resident")
labels=symbols("i1-client")
wram=symbols("i1-data")
caller=symbols("i1-memtest")["show_memtest"]
native=symbols("data",out)
assert all(wram[k]==v for k,v in native.items() if k!="_END")
flag=wram["i1_active"]
main=symbols("i1-main")["GAME_MAIN"]
assert slice_rom(main,main+0x120).count(b"\xa9\x00\x8f"+flag.to_bytes(3,"little"))==2
print(f"{len(native)-1} native WRAM symbols, A8 warm/cold clears at {flag:06X}")
for a,b in ((0x3ff00,0x40000),(0x47000,0x50000),(0xffb0,0xffdc),(0xffe0,0x10000)):
    assert rom[a:b]==default[a:b]==control[a:b]
assert slice_rom(caller,caller+4)==b"\x5c"+resident["i1_resident"].to_bytes(3,"little")
table=symbols("i1-contextdata")["menu_enttab_mm"]
rowptrs=resident["i1_menu_label"].to_bytes(3,"little")+(caller-1).to_bytes(3,"little")
table_end=table+23*32
table_bytes=slice_rom(table,table_end)
assert table_bytes.count(rowptrs)==1
row=table+table_bytes.index(rowptrs)-1
assert (row-table-4)%23==0
assert slice_rom(row+11,row+14)==resident["i1_menu_desc"].to_bytes(3,"little")

ranges=[
    (resident["i1_menu_label"],resident["i1_resident_end"],"resident gate, labels, ID and NMI wrapper","pre-entry writer exclusion pending"),
    (caller,caller+4,"linked native dispatch JML","pre-entry writer exclusion pending"),
    (row,row+23,"exact linked Memtest table row","pre-entry writer exclusion pending"),
    (labels["i1_title"],labels["i1_client_end"],"local transport, PPU, text and font","C5 borrowed; sealed restage and CRC required"),
]
ranges.sort()
doc={"menu_sha256":sha256(rom).hexdigest(),"ranges":[
    {"start":f"{a:06X}","end_exclusive":f"{b:06X}","dependency":d,"lifetime":l}
    for a,b,d,l in ranges],"roles":{
        "resident_gate":f"{resident['i1_resident']:06X}", "client":f"{labels['i1_entry']:06X}",
        "renderer":f"{labels['i1_print_line']:06X}","nmi":f"{resident['i1_nmi_volume']:06X}",
        "identity":f"{resident['i1_rid']:06X}"}}
output.write_text(json.dumps(doc,indent=2)+"\n")
for a,b,d,_ in ranges:
    print(f"{a:06X}–{b:06X} exclusive CRC32 {crc32(slice_rom(a,b)):08X} {d}")

rows=json.loads((evidence/"LM-R12/expected.json").read_text())["cases"][0]["rows"]
packed=b"".join(struct.pack("<48s80sIIB",s.encode("cp1252"),d.encode("cp1252"),o,k,t)
                for o,t,k,s,d in rows)
token=b"tok1"
context=b"ctx1"
si=0xff1200
cmd=0x2a00
ack=0x2a02
param=0x2a04

class Bus:
    def __init__(self, case):
        self.mem=defaultdict(int)
        self.case=case
        self.commands=[]
        self.mailbox_count=0
        self.proved=self.fence=False
        self.vram=bytearray(65536)
        self.vaddr=0
        self.blanked=False
        self.ticks=0
        self.mem[ack]=0x55
        self.mem[si],self.mem[si+1]=0x53,0x49
        for n,v in enumerate(b"3.0.1-I1B8-01".ljust(24,b"\0")):
            self.mem[si+48+n]=v
        if case=="not-idle":self.mem[cmd]=0x99
        for n,v in enumerate(b"FC\x01"):self.mem[0xffaa00+n]=v
        if case=="cover":self.mem[wram["cover_request_pending"]]=1
        if case=="bad-cap":self.mem[0xffaa00]=0
        self.seq=0
        self.query=bytearray(48)
        self.response=b""
        self.nonce=b""
        self.ops=[]

    def read(self,addr):
        if cmd<=addr<param+12:
            assert not self.fence,"mailbox read after FENCE"
            self.mailbox_count+=1
        if addr==0x4212:
            self.ticks+=1
            return 0 if self.case=="no-vblank" else (self.ticks&1)*0x80
        return self.mem[addr]

    def write(self,addr,v):
        if cmd<=addr<param+12:
            assert not self.fence,"mailbox write after FENCE"
            self.mailbox_count+=1
        self.mem[addr]=v
        if addr==0x2100:self.blanked=bool(v&0x80)
        if addr==0x2116:self.vaddr=(self.vaddr&0xff00)|v
        if addr==0x2117:self.vaddr=(self.vaddr&255)|(v<<8)
        if addr in (0x2118,0x2119):
            assert self.blanked and self.mem[0x2115]==0x80
            self.vram[self.vaddr*2+(addr-0x2118)]=v
            if addr==0x2119:self.vaddr+=1
        if addr!=cmd:return
        self.commands.append(v)
        if v==0x50:
            assert self.mem[param+8]==1
            if self.case=="restage-timeout":return
        elif v==3:
            assert not any(self.mem[si+i] for i in [0,1,*range(48,72)])
            self.mem[ack]=3
            if self.case=="no-fresh":return
            ident=b"3.0.1-I1B8-01".ljust(24,b"\0")
            if self.case=="wrong-id":ident=b"x"+ident[1:]
            if self.case=="failed-restage":ident=b"native".ljust(24,b"\0")
            for i,b in enumerate(ident):self.mem[si+48+i]=b
            self.mem[si],self.mem[si+1],self.mem[si+2]=0x53,0x49,2
            self.mem[si+3]=2 if self.case=="bad-flags" else 0
            return
        elif v==0x55:
            assert self.case in ("positive","no-vblank","wrong-token")
            self.proved=True
        elif v==0x5b:
            assert self.proved
            req=bytes(self.mem[param+i] for i in range(12))
            op,seq,offset=struct.unpack("<BBH",req[:4])
            assert seq==self.seq&255
            self.seq+=1
            self.ops.append(op)
            arg=req[4:]
            if op==0x10:
                self.nonce=arg[:4]
                assert self.nonce!=bytes(4) and arg[4:]==b"LBR1"
                result=self.nonce+token
            elif op==0x11:result=arg
            elif op==0x12:
                self.query[offset:offset+8]=arg
                result=bytes(8)
            elif op==0x13:
                assert arg[:4]==token
                ident=arg[4:]
                assert ident==self.query[8:12]
                mode=self.query[0]
                head=bytearray(64)
                head[:6]=bytes((76,66,3,3,mode,len(rows) if mode==1 else 0))
                head[8:24]=token+self.nonce+ident+context
                head[32:40]=bytes([255])*8
                if mode==1:
                    head[40],head[45],head[47]=len(rows),10,1
                else:head[47]=3
                if self.case=="wrong-token":head[8]^=1
                self.response=bytes(head)+(packed if mode==1 else b"")
                result=ident+b"\3\0\0\0"
            elif op==0x14:
                result=struct.pack("<HBB",len(self.response),self.response[47],0)+arg[4:]
            elif op==0x15:result=self.response[offset:offset+8].ljust(8,b"\0")
            elif op==0x16:result=arg
            elif op==0x19:
                assert self.query[0]==5 and arg==token+struct.pack("<I",2)
                self.fence=True
                return
            else:raise AssertionError(f"wire op {op:02x}")
            for i,b in enumerate(b"\xa5"+req[1:4]+result):self.mem[param+i]=b
        else:raise AssertionError(f"command {v:02x}")
        self.mem[cmd],self.mem[ack]=0,0x55

def run(box,image,start):
    case=box.case
    pc=start
    local_resident=symbols("i1-resident",locked) if case=="locked" else resident
    ram=box.mem
    a=x=y=0
    dbr=0
    bits=8
    sp=low_sp=0x1fff
    carry=zero=negative=False
    def push(value,n):
        nonlocal sp,low_sp
        for i in reversed(range(n)):
            ram[0x7e0000+sp]=(value>>(8*i))&255
            sp-=1
        low_sp=min(low_sp,sp)
    def pull(n):
        nonlocal sp
        v=0
        for i in range(n):
            sp+=1
            v|=ram[0x7e0000+sp]<<(8*i)
        return v
    def check(address,n):
        if case=="locked":assert address>>16 in (0xc0,0xc1)
        if case!="locked":
            assert any(lo<=address and address+n<=hi for lo,hi,_,_ in ranges),hex(address)
            if address>>16==0xc5:assert box.proved
    def fetch(n=1):
        nonlocal pc
        check(pc,n)
        v=int.from_bytes(slice_rom(pc,pc+n,image),"little")
        pc+=n
        return v
    def addr(mode):
        if mode in ("long","longx"):return fetch(3)+(x if mode=="longx" else 0)
        return (dbr<<16)|((fetch(2)+(x if mode=="x" else y if mode=="y" else 0))&65535)
    def load(address,n):
        if 0xc00000<=address<0xc70000:
            check(address,n)
            return int.from_bytes(slice_rom(address,address+n,image),"little")
        return sum(box.read(address+i)<<(8*i) for i in range(n))
    def store(address,value,n):
        for i in range(n):box.write(address+i,(value>>(8*i))&255)
    def nz(v,width):
        nonlocal negative,zero
        zero=(v&((1<<width)-1))==0
        negative=bool(v&(1<<(width-1)))
    amap={}
    for typ, entries in {
        "lda":[0xa9,0xad,0xbd,0xb9,0xaf,0xbf],
        "cmp":[0xc9,0xcd,0xdd,0xd9,0xcf,0xdf],
        "ora":[0x09,0x0d,0x1d,0x19,0x0f,0x1f],
        "and":[0x29,0x2d,0x3d,0x39,0x2f,0x3f],
        "eor":[0x49,0x4d,0x5d,0x59,0x4f,0x5f],
        "adc":[0x69,0x6d,0x7d,0x79,0x6f,0x7f],
        "sbc":[0xe9,0xed,0xfd,0xf9,0xef,0xff],
    }.items():
        for code,mode in zip(entries,("imm","abs","x","y","long","longx")):
            amap[code]=(typ,mode)
    for _ in range(2200000):
        if pc in (labels["i1_stop"],local_resident["i1_rspin"]):
            return pc, low_sp
        # Fast-forward only the outer bounded loops when the scripted MCU is
        # permanently blocked. The actual 16-bit underflow/dec branches still run.
        if pc==resident["i1_rwloop"] and case=="restage-timeout":
            x=y=1
        if pc==resident["i1_rpoll"] and case in ("wrong-id","bad-flags","failed-restage","no-fresh"):
            y=1; ram[wram["i1_budget"]]=1
        here=pc
        code=fetch()
        size=bits//8
        mask=(1<<bits)-1
        if code in amap:
            kind,mode=amap[code]
            v=fetch(size) if mode=="imm" else load(addr(mode),size)
            low=a&mask
            if kind=="cmp":carry=low>=v;nz(low-v,bits);continue
            if kind=="adc":
                v+=low+carry;carry=v>mask
            elif kind=="sbc":
                v=low-v-(not carry);carry=v>=0
            elif kind=="ora":v|=low
            elif kind=="and":v&=low
            elif kind=="eor":v^=low
            a=(a&~mask)|(v&mask);nz(a,bits)
        elif code in (0x8d,0x9d,0x99,0x8f,0x9f,0x9c,0x9e,0x8e):
            mode={0x9d:"x",0x99:"y",0x8f:"long",0x9f:"longx",0x9e:"x"}.get(code,"abs")
            v=0 if code in (0x9c,0x9e) else x if code==0x8e else a&mask
            store(addr(mode),v,2 if code==0x8e else size)
        elif code in (0xa2,0xa0,0xae,0xac):
            v=fetch(2) if code in (0xa2,0xa0) else load(addr("abs"),2)
            if code in (0xa2,0xae):x=v
            else:y=v
            nz(v,16)
        elif code in (0xe0,0xc0,0xec,0xcc):
            reg=x if code in (0xe0,0xec) else y
            v=fetch(2) if code in (0xe0,0xc0) else load(addr("abs"),2)
            carry=reg>=v;nz(reg-v,16)
        elif code in (0xe8,0xca,0xc8,0x88,0xaa):
            if code in (0xe8,0xca,0xaa):
                x=(a if code==0xaa else x+(1 if code==0xe8 else -1))&65535;nz(x,16)
            else:y=(y+(1 if code==0xc8 else -1))&65535;nz(y,16)
        elif code in (0x4e,0x6e,0xee,0xce):
            dest=addr("abs");v=load(dest,size)
            if code in (0x4e,0x6e):
                old=v;v=(v>>1)|(((1<<(bits-1)) if carry else 0) if code==0x6e else 0)
                carry=bool(old&1)
            else:v=(v+(1 if code==0xee else -1))&mask
            store(dest,v,size);nz(v,bits)
        elif code in (0xc2,0xe2):
            flags=fetch()
            assert flags in (0x10,0x20,0x30)
            if flags&0x20:bits=16 if code==0xc2 else 8
        elif code in (0x18,0x38):carry=code==0x38
        elif code==0x48:push(a&mask,size)
        elif code==0xda:push(x,2)
        elif code==0xfa:x=pull(2);nz(x,16)
        elif code in (0x68,0xab):
            v=pull(size if code==0x68 else 1)
            if code==0x68:a=(a&~mask)|v;nz(a,bits)
            else:dbr=v;nz(dbr,8)
        elif code==0x9a:sp=x
        elif code==0x5b:assert a==0
        elif code in (0x78,0xd8):pass
        elif code in (0x0a,0x4a,0x1a,0x3a):
            v=a&mask
            if code==0x0a:carry=bool(v&(1<<(bits-1)));v<<=1
            if code==0x4a:carry=bool(v&1);v>>=1
            if code==0x1a:v+=1
            if code==0x3a:v-=1
            a=(a&~mask)|(v&mask);nz(a,bits)
        elif code in (0xd0,0xf0,0x90,0xb0,0x30,0x10,0x80):
            take={0xd0:not zero,0xf0:zero,0x90:not carry,0xb0:carry,
                  0x30:negative,0x10:not negative,0x80:True}[code]
            offset=fetch()
            if take:pc+=offset if offset<128 else offset-256
        elif code in (0x4c,0x20,0x22,0x5c):
            far=code in (0x22,0x5c)
            target=fetch(3 if far else 2)
            if code in (0x20,0x22):
                if far:push(pc>>16,1)
                push((pc-1)&65535,2)
            target=target if far else (pc&0xff0000)|target
            if target==labels["i1_entry"]:assert box.proved
            pc=target
        elif code in (0x60,0x6b):
            target=(pull(2)+1)&65535
            pc=target|((pull(1)<<16) if code==0x6b else pc&0xff0000)
        else:raise AssertionError(f"opcode {code:02x} at {here:06x}")
    raise AssertionError("instruction budget exhausted")

for case in ("locked","cover","not-idle","bad-cap","restage-timeout","failed-restage","wrong-id","bad-flags","no-fresh",
             "no-vblank","wrong-token","positive"):
    bus=Bus(case)
    image=default if case=="locked" else rom
    start=symbols("i1-memtest",locked)["show_memtest"] if case=="locked" else caller
    terminal,sp=run(bus,image,start)
    if case=="locked":assert not bus.mailbox_count and not bus.commands
    if case in ("cover","not-idle","bad-cap"):assert not bus.commands
    if case in ("restage-timeout","failed-restage","wrong-id","bad-flags","no-fresh"):assert not bus.proved
    if case=="no-vblank":assert bus.blanked and 0x5b not in bus.commands and bus.ticks==65537
    if case=="wrong-token":assert not bus.fence and bus.ops[0]==0x10
    if case=="positive":
        assert bus.fence and bus.ops[0]==0x10 and bus.ops[-1]==0x19
        assert bus.commands[:3]==[0x50,3,0x55] and set(bus.commands[3:])=={0x5b}
        font=slice_rom(labels["i1_font"],labels["i1_font_end"])
        assert len(font)==1536 and bytes(bus.vram[:1536])==font
        assert font[:16]==bytes(16) and not any(font[1::2])
        assert not bus.blanked
        def line(index):
            start=2*(0x0801+(index+2)*32)
            raw=bus.vram[start:start+60]
            assert not any(raw[1::2])
            return bytes(v+32 for v in raw[::2]).rstrip().decode()
        for i,title in enumerate(("Alfa","Aurora","Beta","Cafe"),2):assert line(i)==title,(i,line(i))
        for i in range(6,12):assert line(i)==""
        assert line(14)=="FENCE SENT - POWER OFF"
        stats=f"{crc32(packed):08X}"
        assert stats=="4DBB7A54" and len(packed)+64==612
        assert stats in line(13) and "0264" in line(13),line(13)
        print("VRAM rows:",[line(i) for i in range(2,6)],"stats:",line(13))
    print(f"PASS {case}: commands={bus.commands[:3]} I1 frames={len(bus.ops)} terminal={terminal:06X} stack_low={sp:04X}")
