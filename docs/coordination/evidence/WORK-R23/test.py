"""Run from clean patched tree. args: locked/snes out/snes fresh-temp-dir"""
from pathlib import Path
import sys,subprocess,struct,os,ctypes as C
here=Path(__file__).resolve().parent
E=here.parent
old=E/'WORK-R20'
active=Path('snes').resolve()
locked,out,tmp=map(Path,sys.argv[1:])
tmp=tmp.resolve()
tmp.mkdir()
src=E/'WORK-R19/linked-local.py'
cpu=src.read_text().split('\nfor case in ("locked"',1)[0].replace('i1-resident','i2-resident').replace('i1-client','i2-client')
cpu=cpu.replace('labels["i1_stop"],','resident["i2_spin"],labels["i1_stop"],').replace('if code in amap:', '''if code==0x89:
            zero=not (a&fetch(size)&mask)
        elif code==0x2e:
            dst=addr("abs");v=load(dst,size)*2+carry
            carry=v>mask;store(dst,v&mask,size);nz(v,bits)
        elif code==0x8a:
            a=(a&~mask)|(x&mask);nz(a,bits)
        elif code in amap:''')
cpu=cpu.replace("2200000","5500000").replace('"instruction budget exhausted"','(hex(pc),box.ops[-10:],len(box.ops),box.pages)')
cpu=cpu.replace("elif code==0x8a:", "elif code==0x98:a=y;nz(a,16)\n        elif code==0xa8:y=a;nz(y,16)\n        elif code==0x8a:")
env={}
sys.argv=[str(src),*map(str,(active,locked,out,E,tmp/'coverage.json'))]
exec(compile(cpu,src,'exec'),env)
subprocess.run([sys.executable,E/'FW-R21/gen-manifest.py',active/'menu.bin',active/'m3nu.bin',tmp/'coverage.json',tmp/'i1_manifest.candidate.h'],check=True)
(tmp/'shim.h').write_text((old/'shim.h').read_text()+'\nvoid snes_reset(int);\n')
j=(old/'joint.c').read_text().replace('I1B8','I2B8').replace('  assert(sealed && a==','  if(!sealed){memcpy(p,mem+a,n);return;}\n  assert(sealed && a==')
j=j.replace('  if(sealed) assert','  if(sealed&&!reset) assert').replace('  assert(!fence && a>=0x2a04 && a+n<=0x2a10);','  assert(!fence || reset);')
j=j.replace('static void service', (here/'devices.inc').read_text()+'\nstatic void service')
j=j.replace('sysinfo_loop();','sysinfo_loop();if(restored){assert(!reset && !mem[ACK]&&!mem[CMD]);sealed=0;}').replace('  mode=fail;', '  ovl_recheck();i2_fresh=restored=0;mode=fail;')
j=j.replace('disk_reads,reset}', 'disk_reads,reset,restored,ticks}')
j=j.replace('  if(mem[a]==0x19)fence=1;', '  if(mem[a]==0x19||mem[a]==0x1e)fence=1;')
j=j.replace("snes_set_mcu_cmd(0);snes_set_snes_cmd(0x55);","i2_native_ready();").replace("assert(!fence || reset);","assert(!fence || reset || (a==ACK && !sealed));")
j=j[:j.index("int sysinfo_open(void)")] + j[j.index("static void yield(void)"):]
exec((here/"real.py").read_text())
j=j.replace("#include \"real.inc\"", (here/"real.inc").read_text()).replace("assert(!reset && !mem[ACK]","assert(reset && i1_offline && !mem[ACK]").replace("  if(sealed&&!reset) assert","  if(sealed&&!reset) assert")
(tmp/'joint.c').write_text(j)
setup=(old/'joint-setup.py').read_text().replace('manifest.replace("I1_MANIFEST_APPROVED 0","I1_MANIFEST_APPROVED 1")','manifest').replace('"-D_XOPEN_SOURCE=700"','"-D_XOPEN_SOURCE=700","-DLIBRARY_I2","-DI2_HOST_TEST","-fshort-enums"')
setup=setup.replace("i1_owner.c i1_owner.h","i1_owner.c i1_owner.h i2.inc i2-return-wire.h i2_restore.inc").replace('"joint.c",*','"joint.c","themereg.c","fontname.c",*').replace('subprocess.run(["cc"','generate(src)\nsubprocess.run(["cc"')
setup=setup.replace('subprocess.run(["cc"', '''p=src/'i1_owner.c'
p.write_text(p.read_text().replace("#if I1_MANIFEST_APPROVED","#if defined(I2_HOST_TEST)"))
p=src/'i2_restore.inc'
p.write_text(p.read_text().replace("I2_WRITE(theme_font_edges());","I2_WRITE(theme_font_edges());if(mode==33)mem[0xc0fc36]^=1;if(mode==34)reset=0;"))
p.write_text(p.read_text().replace("I2_WRITE(fileman_publish());","I2_WRITE(fileman_publish());if(mode==43)mem[SRAM_SCRATCHPAD]^=1;if(mode==44)mem[SRAM_OVL_STATUS_ADDR]=1;if(mode==39)mem[SRAM_MENU_CFG_ADDR]^=1;if(mode==40)mem[0xc00080]^=1;if(mode==41)mem[SRAM_MCU_STATUS_ADDR]^=1;if(mode==42)mem[SRAM_FM_CLIPINFO_ADDR]^=1;"))
p=src/'ff.c'
s=p.read_text();a=s.index('{',s.index('FRESULT f_close ('))+1
p.write_text(s[:a]+'extern int failclose(void);if(failclose())return FR_DISK_ERR;'+s[a:])
subprocess.run(["cc"''')
if os.getenv("REVIEW23"):
    source=Path("src/i1_manifest.h").read_text()
    assert "#define I2_REVIEW_R23 0x81986ee3u" in source and "#define I1_MANIFEST_APPROVED 0" in source
    assert source[source.index("/* candidate"):]==(tmp/'i1_manifest.candidate.h').read_text().split("#define I1_MANIFEST_APPROVED 0\n")[1]
    setup=setup.replace('manifest=(here/"i1_manifest.candidate.h").read_text()', 'manifest=(root/"src/i1_manifest.h").read_text()')
    setup=setup.replace('p.write_text(p.read_text().replace("#if I1_MANIFEST_APPROVED","#if defined(I2_HOST_TEST)"))','assert "I2_PAIR_VERIFIED" in p.read_text()')
    print("R23 review source and separate I2 guard, no owner bypass",flush=True)
fixture=tmp/'input'
sys.argv=['setup','.',str(active),str(E),str(fixture)]
exec(setup,{"generate":generate,'__file__':str(tmp/'setup.py'),'__name__':'setup'})
entry=lambda name,c,n:struct.pack("<11sB14xHI",name,32,c,n)
add_overlays()
jrun=(old/'joint-run.py').read_text()
exec(jrun[jrun.index('lib=C.CDLL'):jrun.index('for mode,file')])
exec(jrun[jrun.index('original='):jrun.index('for mode,case')])
lib.view.restype=C.c_void_p
base=lib.view()
env["slice_rom"]=lambda start,end,image=env["rom"]: C.string_at(base+start,end-start) if image is env["rom"] else original(start,end,image)
exec((here/"native.py").read_text())
exec((here/'cases.py').read_text())
