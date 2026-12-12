"""Execute isolated linked I1 validator, CONTROL check, CRC and ASCII renderer.

Native A8/X16, DBR 7E and DP 0. No interrupts or MMIO. Renderer replaces
only the final hiprint call with capture of its WRAM buffer.
"""
from pathlib import Path
import json
import re
import struct
import sys
from zlib import crc32

snes, evidence = map(Path,sys.argv[1:])
rom=(snes/"m3nu.bin").read_bytes()

def symbols(name):
    return {label:int(addr,16) for addr,label in re.findall(
        r"^\s*([0-9A-Fa-f]{6})\s+(\w+)\s*$",(snes/name).read_text(),re.M)}

labels=symbols("i1-client.map")
wram=symbols("i1-data.map")
print_sink=symbols("gameinfo.map")["gi_call_hiprint"]
ids=struct.pack("<III",0xabc01234,0x87654321,1)
context=struct.pack("<I",1)

def run(label,page,logical=None,ident=ids,op=1):
    mem=bytearray(65536)
    def setvar(name,value):
        p=wram[name]&65535
        mem[p:p+len(value)]=value
    setvar("i1_page",page)
    setvar("i1_size",struct.pack("<H",len(page) if logical is None else logical))
    setvar("i1_identity",ident)
    setvar("i1_context",context)
    setvar("i1_op",bytes((op,)))
    setvar("i1_q",bytes((op,10 if op==1 else 0)))
    if label=="i1_render":setvar("i1_count",page[5:6])
    pc=labels[label]
    a=x=y=0
    bits=8
    carry=zero=negative=False
    stack=[]
    calls=[]
    lines=[]
    def fetch(n=1):
        nonlocal pc
        pos=pc-0xc00000
        assert 0<=pos<=len(rom)-n
        pc+=n
        return int.from_bytes(rom[pos:pos+n],"little")
    def addr(mode):
        if mode=="long" or mode=="longx":
            return (fetch(3)+(x if mode=="longx" else 0))&0xffffff
        return 0x7e0000|((fetch(2)+(x if mode=="x" else y if mode=="y" else 0))&65535)
    def load(address,n):
        if 0x7e0000<=address<=0x7effff:
            offset=address&65535
            return int.from_bytes(mem[offset:offset+n],"little")
        assert 0xc00000<=address<=0xc6ffff,hex(address)
        return int.from_bytes(rom[address-0xc00000:address-0xc00000+n],"little")
    def store(address,value,n):
        assert 0x7e0000<=address<=0x7effff,hex(address)
        offset=address&65535
        mem[offset:offset+n]=value.to_bytes(n,"little")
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
    }.items():
        for code,mode in zip(entries,("imm","abs","x","y","long","longx")):
            amap[code]=(typ,mode)
    for _ in range(350000):
        if pc==labels["i1_fail"]:return False,mem,lines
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
            assert flags in (0x10,0x20)
            if flags==0x20:bits=16 if code==0xc2 else 8
        elif code in (0x18,0x38):carry=code==0x38
        elif code==0x48:stack.append((size,a&mask))
        elif code==0x68:
            n,v=stack.pop();assert n==size;a=(a&~mask)|v;nz(a,bits)
        elif code in (0xd0,0xf0,0x90,0xb0,0x30,0x10,0x80):
            take={0xd0:not zero,0xf0:zero,0x90:not carry,0xb0:carry,
                  0x30:negative,0x10:not negative,0x80:True}[code]
            offset=fetch()
            if take:pc+=offset if offset<128 else offset-256
        elif code in (0x4c,0x20,0x22):
            target=fetch(3 if code==0x22 else 2)
            if code==0x22:
                assert target==print_sink,hex(target)
                p=wram["i1_line"]&65535
                lines.append(bytes(mem[p:p+39]).rstrip())
            else:
                if code==0x20:calls.append(pc)
                pc=(pc&0xff0000)|target
        elif code in (0x60,0x6b):
            if calls:pc=calls.pop()
            else:
                assert not stack and bits==8
                return (carry if code==0x6b else True),mem,lines
        else:raise AssertionError(f"opcode {code:02x} at {here:06x}")
    raise AssertionError("instruction budget exhausted")

def page(rows,state=3,op=1):
    head=bytearray(64)
    head[:6]=bytes((76,66,3,state,op,len(rows)))
    head[8:24]=ids+context
    head[32:40]=b"\xff"*8
    head[40]=len(rows);head[45]=10 if op==1 else 0
    head[47]=1 if state==3 and op==1 else 3
    return bytes(head)+b"".join(struct.pack("<48s80sIIB",title.encode("cp1252"),desc.encode("cp1252"),
                                           ordinal,key,kind) for ordinal,kind,key,title,desc in rows)

four=json.loads((evidence/"LM-R12/expected.json").read_text())["cases"][0]["rows"]
ten=[(r["ordinal"],r["kind"],r["key"],r["label"],r["description"]) for r in
     json.loads((evidence/"LM-R13/expected-ten.json").read_text())["rows"]]
for rows in ([],four,ten):
    b=page(rows)
    assert run("i1_validate_page",b)[0]
    _,mem,_=run("i1_crc_page",b)
    p=wram["i1_crc"]&65535
    assert int.from_bytes(mem[p:p+4],"little")^0xffffffff==crc32(b[64:])
    print(f"linked TITLES {len(rows)} rows, {len(b)} bytes, row CRC {crc32(b[64:]):08X}")
b=page(four)
alternate=struct.pack("<III",0x76543210,0xcafed00d,5)
alternate_page=b[:8]+alternate+b[20:]
assert run("i1_validate_page",alternate_page,ident=alternate)[0]
assert not run("i1_validate_page",alternate_page)[0]
_,mem,_=run("i1_crc_page",alternate_page)
p=wram["i1_crc"]&65535
assert int.from_bytes(mem[p:p+4],"little")^0xffffffff==crc32(b[64:])
print("PASS changed runtime token/nonce/ticket: exact identity gate, same row CRC")
_,_,lines=run("i1_render",b)
assert lines==[b"Alfa",b"Aurora",b"Beta",b"Cafe"]+[b""]*6,lines
print("renderer sink: Alfa, Aurora, Beta, Cafe; six empty rows")
for offset,value in [(5,11),(8,0),(12,0),(16,2),(20,0),(64,0),(70,65),
                     (201+128,0),(475+3,0x81),(6,1),(40,5)]:
    bad=bytearray(b);bad[offset]=value
    assert not run("i1_validate_page",bad)[0],offset
for size in (0,63,611,1435):
    assert not run("i1_validate_page",b,logical=size)[0]
for state in (4,5,6,7,8,9,11):
    control=page([],state=state)
    assert run("i1_control",control)[0]
    bad=bytearray(control);bad[47]=1
    assert not run("i1_control",bad)[0]
assert run("i1_control",page([],op=5),op=5)[0]
print("PASS isolated linked 65816: 15 invalid page cases, seven CONTROL states, CLOSE")
