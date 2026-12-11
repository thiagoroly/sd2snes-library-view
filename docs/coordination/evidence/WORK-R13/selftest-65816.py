"""Run linked CRC self-test in an isolated 65816 instruction-subset harness.

Model: native mode, A8/X16, DBR=7E, DP=0, no interrupts/peripherals.
Unexpected opcodes or control flow past the success/failure destinations fail.
"""
from pathlib import Path
import re
import sys
from zipfile import ZipFile
from zlib import crc32

snes, previous = map(Path,sys.argv[1:])
labels = {name:int(value,16) for value,name in re.findall(
    r"^\s*([0-9a-fA-F]{6})\s+(\w+)\s*$",(snes/"diag_bram8.map").read_text(),re.M)}
data_labels = dict((name,int(value,16)) for value,name in re.findall(
    r"^\s*([0-9a-fA-F]{6})\s+(\w+)\s*$",(snes/"d1_data.map").read_text(),re.M))
start = labels["d1_selftest"]
ok, fail = labels["d1_next"], labels["d1_failed"]
crc_addr = data_labels["d1_crc"] & 0xffff
want = crc32(b"123456789") ^ 0xffffffff
assert want == 0x340bc6d9

def run(image):
    pc, a, x, bits, sp = start, 0, 0, 8, 0x1fff
    carry = zero = False
    mem = bytearray(65536)
    mem[crc_addr:crc_addr+4]=b"\xff"*4
    comparisons = []
    def read(size=1):
        nonlocal pc
        p=pc-0xc00000
        assert 0 <= p <= len(image)-size
        pc+=size
        return int.from_bytes(image[p:p+size],"little")
    def push16(value):
        nonlocal sp
        mem[sp-1:sp+1]=value.to_bytes(2,"little")
        sp-=2
    def pop16():
        nonlocal sp
        sp+=2
        return int.from_bytes(mem[sp-1:sp+1],"little")
    for _ in range(20000):
        if pc in (ok,fail):
            assert sp==0x1fff and bits==8
            return pc,comparisons
        address=pc
        opcode=read()
        size=bits//8
        mask=(1<<bits)-1
        if opcode in (0xbf,0xad,0xa9,0x4d,0x49):
            if opcode==0xbf:
                value=image[read(3)+x-0xc00000]
            elif opcode in (0xad,0x4d):
                p=read(2)
                value=int.from_bytes(mem[p:p+size],"little")
            else:
                value=read(size)
            a = (a ^ value if opcode in (0x4d,0x49) else value)&mask
            zero=a==0
        elif opcode==0x8d:
            p=read(2)
            mem[p:p+size]=a.to_bytes(size,"little")
        elif opcode in (0x4e,0x6e):
            assert bits==8
            p=read(2)
            value=mem[p]
            mem[p]=(value>>1)|(0x80 if opcode==0x6e and carry else 0)
            carry=bool(value&1)
        elif opcode==0xa2:
            x=read(2)
        elif opcode==0xda:
            push16(x)
        elif opcode==0xfa:
            x=pop16()
        elif opcode in (0xe8,0xca):
            x=(x+(1 if opcode==0xe8 else -1))&0xffff
            zero=x==0
        elif opcode==0xe0:
            zero=x==read(2)
        elif opcode in (0xd0,0x90):
            rel=read()
            if not (zero if opcode==0xd0 else carry):
                pc+=rel if rel<128 else rel-256
        elif opcode in (0xc2,0xe2):
            assert read()==0x20
            bits=16 if opcode==0xc2 else 8
            a &= (1<<bits)-1
        elif opcode==0xc9:
            expected=read(size)
            assert bits==16
            comparisons.append((address,a,expected))
            zero=a==expected
        elif opcode in (0x20,0x4c):
            target=read(2)
            if opcode==0x20:
                push16((pc-1)&0xffff)
            pc=(pc&0xff0000)|target
        elif opcode==0x60:
            pc=(pc&0xff0000)|(pop16()+1)
        else:
            raise AssertionError(f"unexpected opcode {opcode:02X} at {address:06X}")
    raise AssertionError("self-test exceeded instruction budget")

with ZipFile(previous) as archive:
    old=archive.read("sd2snes/m3nu.bin")
dst, trace=run(old)
assert dst==fail and len(trace)==1 and trace[0][1:]==(0xc6d9,0xc5d9), trace
print(f"D20 control: CMP @{trace[0][0]:06X} C6D9 vs C5D9, branches to FAIL")
dst, trace=run((snes/"m3nu.bin").read_bytes())
assert dst==ok and [t[1:] for t in trace]==[(want&0xffff,want&0xffff),(want>>16,want>>16)],trace
for address, actual, expected in trace:
    print(f"D21 CMP @{address:06X}: {actual:04X} == {expected:04X}")
print(f"D21 raw CRC {want:08X}, reaches d1_next @{dst:06X}: PASS (isolated opcode harness)")
