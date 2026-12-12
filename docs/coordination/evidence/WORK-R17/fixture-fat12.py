#!/usr/bin/env python3
"""Make deterministic independent FAT12 images; four-title idx supplied unchanged.
No filesystem library used for directory entry construction. Synthetic files empty.
"""
import struct, sys, pathlib
def make(idx,dirty,crowded=False):
    image=bytearray(1474560)
    def put(off,fmt,*v):struct.pack_into("<"+fmt,image,off,*v)
    image[:3]=b"\xeb\x3c\x90";image[3:11]=b"LMR14   "
    put(11,"HBHBHHBHHHII",512,1,1,2,224,2880,0xf0,9,18,2,0,0)
    image[54:62]=b"FAT12   "  # FatFs R0.11 checks BS_FilSysType at mount.
    image[510:512]=b"\x55\xaa"
    fat=bytearray(9*512);fat[:3]=b"\xf0\xff\xff"
    def link(c,v):
        k=c+c//2
        x=int.from_bytes(fat[k:k+2],"little")
        x=(x&0x000f)|(v<<4) if c&1 else (x&0xf000)|v
        fat[k:k+2]=x.to_bytes(2,"little")
    def sfn(n,attr=0x20,cluster=0,size=0,nt=0):
        assert len(n)==11
        x=bytearray(32);x[:11]=n;x[11]=attr;x[12]=nt
        struct.pack_into("<HI",x,26,cluster,size)
        return bytes(x)
    def lfn(name,short):
        data=list(struct.unpack("<"+"H"*(len(name.encode("utf-16le"))//2),name.encode("utf-16le")))+[0]
        while len(data)%13:data.append(0xffff)
        chk=0
        for c in short:chk=((chk>>1)|((chk&1)<<7));chk=(chk+c)&255
        result=[]
        for i in range(len(data)//13,0,-1):
            x=bytearray(32);x[0]=i|(0x40 if i==len(data)//13 else 0);x[11]=15;x[13]=chk
            for k,v in zip((1,3,5,7,9,14,16,18,20,22,24,28,30),data[(i-1)*13:i*13]):struct.pack_into("<H",x,k,v)
            result.append(bytes(x))
        return b"".join(result)
    def entry(name,short,attr=0x20,cluster=0,size=0):
        return lfn(name,short)+sfn(short,attr,cluster,size)
    def cluster(c,data):
        assert len(data)<=512
        o=(33+c-2)*512;image[o:o+len(data)]=data
    root=sfn(b"I1         ",0x10,2)+sfn(b"SD2SNES    ",0x10,3,nt=8)
    if crowded:
        root+=b"".join(sfn(f"F{i:07d}".encode()+b"BIN") for i in range(65))
    image[19*512:19*512+len(root)]=root
    for c in (2,3,4,6):link(c,0xfff)
    link(5,6)
    files=entry("Alfa.sfc",b"ALFA    SFC")+entry("Café.sfc",b"CAFE    SFC")
    files+=sfn(b"PLAIN   SFC")+entry("Nested Folder",b"NESTED~1   ",0x10,4)
    files+=entry("Japanese日本.sfc",b"JAPANE~1SFC")
    cluster(2,files)
    cluster(4,entry("Inner.sfc",b"INNER   SFC"))
    meta=entry("library.idx",b"LIBRARY IDX",cluster=5,size=len(idx))
    if dirty:meta+=entry("library.dirty",b"LIBRAR~1DIR")
    cluster(3,meta);cluster(5,idx[:512]);cluster(6,idx[512:])
    image[512:512+len(fat)]=fat;image[10*512:10*512+len(fat)]=fat
    return image
if __name__=="__main__":
    idx=pathlib.Path(sys.argv[1]).read_bytes();assert len(idx)==564
    out=pathlib.Path(sys.argv[2]);out.mkdir(exist_ok=False)
    for dirty in (False,True):
        (out/("dirty.img" if dirty else "clean.img")).write_bytes(make(idx,dirty))
    (out/"crowded.img").write_bytes(make(idx,False,True))
