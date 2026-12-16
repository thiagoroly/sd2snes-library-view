"""Run in the isolated R24 tree. Cross-check actual linked data and admission."""
from pathlib import Path
import struct,zlib,subprocess,re
a=Path("src/obj-mk3-stm32")
elf=a/'sd2snes.elf'
fw=(a/'firmware.stm').read_bytes()
rom=Path('snes/m3nu.bin').read_bytes()
assert zlib.crc32(rom)==0xebca7c2d
assert struct.pack('<I',zlib.crc32(rom)) in fw
assert all(b'3.0.1-I2D4-24\0' in b and b'3.0.1-I1B8-01\0' not in b for b in [rom,fw])
symbols=subprocess.check_output(['arm-none-eabi-nm',elf],text=True)
assert 'inhibit' not in symbols
for line in symbols.splitlines():
    if re.search(r' (i1_ranges|i1_boot_verify|library_i1_enter|i2_\w+|__stack|__bss_end__|ovl_depth)$',line):print(line)
table=b''
for off,n in ((0xfc36,0x271),(0x19f24,4),(0x1c2a1,23),(0x1fedf,211),(0x2fe96,267),(0x56616,0x177e)):
    crc=zlib.crc32(rom[off:off+n])
    print(f'offset {off:06X} bytes {n} CRC32 {crc:08X}')
    table+=struct.pack('<III',off,n,crc)
assert fw.count(table)==1
print('PASS unique range table, full CRC, I2 pair ID, no sizing inhibit')
code=subprocess.check_output(['arm-none-eabi-objdump','-d',elf],text=True)
for func,targets in [('main',{'i1_boot_verify':2,'library_i1_enter':1,'verify.lto_priv.0':1,'i2_profile_error':1}),('library_i1_enter',{'verify.lto_priv.0':1,'i2_drained':1,'i1_boot_verify':3,'theme_apply':1,'theme_font_edges':1,'theme_font_file':1,'i2_matches':3})]:
    body=code.split(' <'+func+'>:\n')[1].split('\n\n')[0]
    for name,count in targets.items():
        calls=[l for l in body.splitlines() if l.endswith('<'+name+'>') and 'bl' in l]
        assert len(calls)>=count,(name,calls)
        print(*[func+' '+l for l in calls],sep='\n')
    if func!='main':assert '<cfg_save>' not in body
src=Path('src/i1_owner.c').read_text()
guard=src[src.index('#if defined(LIBRARY_I2) && I1_MANIFEST_APPROVED'):src.index('static uint32_t generation;')]
h=Path('src/i1_manifest.h').read_text()
for name,flags,header,ok in [('review',['LIBRARY_I2','LIBRARY_I1','CONFIG_MK3_STM32'],h,True),('I1 only',['LIBRARY_I1','CONFIG_MK3_STM32'],h,False),('wrong target',['LIBRARY_I2','LIBRARY_I1'],h,False),('approved I1',['LIBRARY_I2','LIBRARY_I1','CONFIG_MK3_STM32'],h.replace('I1_MANIFEST_APPROVED 0','I1_MANIFEST_APPROVED 1'),False),('other CRC',['LIBRARY_I2','LIBRARY_I1','CONFIG_MK3_STM32'],h.replace('I1_BOOT_IMAGE_CRC 0xebca7c2du','I1_BOOT_IMAGE_CRC 1'),False)]:
    p=subprocess.run(['arm-none-eabi-gcc','-E','-x','c',*['-D'+f for f in flags],'-'],input=header+'\n'+guard,text=True,capture_output=True)
    assert (p.returncode==0)==ok,(name,p.stderr)
    print('PASS preprocessor',name,'allow' if ok else 'reject')
# Linked ends are exclusive. Verify the previous 256-byte tail before the new objects,
# the individual allocations and the 64-byte guard after them, even with zero glyphs.
for name,first,last,limit in [('watch','r24_watch','r24_watch_end',216),('panel','r24_init','r24_panel_end',280)]:
    symbols={k:int(a,16) for a,k in re.findall(r'^([0-9A-F]{6}) (\w+)$',Path('snes/i2-'+name+'.map').read_text(),re.M)}
    start,end=symbols[first],symbols[last]
    stop=(start&0xff0000)+65536
    assert stop-start>=256 and 0<end-start<=limit and stop-end>=64
    assert not any(rom[end-0xc00000:stop-0xc00000])
    print(name,'before',stop-start,'used',end-start,'after',stop-end)
