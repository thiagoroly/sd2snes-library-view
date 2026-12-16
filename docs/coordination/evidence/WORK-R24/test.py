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
cpu=cpu.replace('ranges.sort()',"""
watch=symbols("i2-watch")
panel=symbols("i2-panel")
ranges.extend([(watch["r24_watch"],watch["r24_watch_end"],"watch and glyphs","resident"),
               (panel["r24_init"],panel["r24_panel_end"],"panel","resident")])
ranges.sort()""").replace('(0xc0,0xc1)','(0xc0,0xc1,0xc2)')
cpu=cpu.replace('elif code==0x8a:', 'elif code==0x8b:push(dbr,1)\n        elif code==0x8a:')
for signature in ('def load(address,n):','def store(address,value,n):'):
    cpu=cpu.replace(signature,signature+'\n        if 0xfb1<=address<=0xfb6:address+=0x7e0000')
cpu=cpu.replace('        here=pc',"""        if getattr(box,'stuck',False):
            if pc in (resident['i1_rwloop'],labels['i1_wait_loop']):x=y=1
            if pc==resident['i1_rpoll']:y=1;ram[wram["i1_budget"]]=1
        here=pc""")
env={}
sys.argv=[str(src),*map(str,(active,locked,out,E,tmp/'coverage.json'))]
exec(compile(cpu,src,'exec'),env)
subprocess.run([sys.executable,E/'FW-R21/gen-manifest.py',active/'menu.bin',active/'m3nu.bin',tmp/'coverage.json',tmp/'i1_manifest.candidate.h'],check=True)
(tmp/'shim.h').write_text((old/'shim.h').read_text()+'\nvoid snes_reset(int);\n')
j=(old/'joint.c').read_text().replace('I1B8-01','I2D4-24').replace('  assert(sealed && a==','  if(!sealed){memcpy(p,mem+a,n);return;}\n  assert(sealed && a==')
j=j.replace('  if(sealed) assert','  if(sealed&&!reset) assert').replace('  assert(!fence && a>=0x2a04 && a+n<=0x2a10);','  assert(!fence || reset);')
j=j.replace('static void service', (here/'devices.inc').read_text()+'\nstatic void service')
j=j.replace('sysinfo_loop();','sysinfo_loop();if(restored){assert(!reset && !mem[ACK]&&!mem[CMD]);sealed=0;}').replace('  mode=fail;', '  ovl_recheck();i2_fresh=restored=0;mode=fail;')
j=j.replace('disk_reads,reset}', 'disk_reads,reset,restored,ticks}')
j=j.replace('  if(mem[a]==0x19)fence=1;', '  if(mem[a]==0x19||mem[a]==0x1e)fence=1;')
j=j.replace("snes_set_mcu_cmd(0);snes_set_snes_cmd(0x55);","i2_native_ready();").replace("assert(!fence || reset);","assert(!fence || reset || (a==ACK && !sealed));")
j=j[:j.index("int sysinfo_open(void)")] + j[j.index("static void yield(void)"):]
exec((here/"real.py").read_text())
j=j.replace("#include \"real.inc\"", (here/"real.inc").read_text()).replace("assert(!reset && !mem[ACK]","assert(reset && i1_offline && !mem[ACK]").replace("  if(sealed&&!reset) assert","  if(sealed&&!reset) assert")
j=j.replace('mode==11 && !reset','mode==11 && mem[CMD]==80 && !reset')
j=j.replace("static uint32_t ticks, stream_addr;", """static uint32_t ticks, stream_addr, ms_part,lag[2];
void fat_latency(void){ticks+=lag[1];lag[1]=0;}
void inject_ticks(unsigned n){ticks+=n;}
void latency(unsigned fm,unsigned si){lag[0]=fm;lag[1]=si;}
static void elapsed(unsigned ms){ms_part+=ms;ticks+=ms_part/10;ms_part%=10;}""").replace("ticks+=ms;yield();","elapsed(ms);yield();").replace("stream_addr=ticks=0;","stream_addr=ticks=ms_part=0;latency(0,0);").replace("return !sd_offload","return (mode!=54||reset) && !sd_offload")
j=j.replace("++disk_reads;", """++disk_reads;
  if(!reset && mem[CMD]==80 && lag[0]){
    unsigned cost=lag[0]<3?lag[0]:3;lag[0]-=cost;ticks+=cost;
  }""")
j=j.replace("if(mode==6)", """if(mode>=60 && mode<72){
    const unsigned a[]={0xc0fc36,0xc0fea6,0xc19f24,0xc19f27,0xc1c2a1,0xc1c2b7,
      0xc1fedf,0xc1ffb1,0xc2fe96,0xc2ffa0,0xc56616,0xc57d93};
    mem[a[mode-60]]^=1;
  }
  if(mode==6)""")
j=j.replace('memcpy(mem+a,p,n);\n}\nvoid snescmd_writebyte','memcpy(mem+a,p,n);if(mode==55 && a==0x2a04 && n==12 && mem[CMD]==3)mem[a]=1;\n}\nvoid snescmd_writebyte')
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
if os.getenv("REVIEW24"):
    source=Path("src/i1_manifest.h").read_text()
    assert "#define I2_REVIEW_R24 0xebca7c2du" in source and "#define I1_MANIFEST_APPROVED 0" in source
    assert source[source.index("/* candidate"):]==(tmp/'i1_manifest.candidate.h').read_text().split("#define I1_MANIFEST_APPROVED 0\n")[1]
    setup=setup.replace('manifest=(here/"i1_manifest.candidate.h").read_text()', 'manifest=(root/"src/i1_manifest.h").read_text()')
    setup=setup.replace('p.write_text(p.read_text().replace("#if I1_MANIFEST_APPROVED","#if defined(I2_HOST_TEST)"))','assert "I2_PAIR_VERIFIED" in p.read_text()')
    print("R24 review source and separate I2 guard, no owner bypass",flush=True)
fixture=tmp/'input'
sys.argv=['setup','.',str(active),str(E),str(fixture)]
exec(setup,{"generate":generate,'__file__':str(tmp/'setup.py'),'__name__':'setup'})
entry=lambda name,c,n:struct.pack("<11sB14xHI",name,32,c,n)
add_overlays()
jrun=(old/'joint-run.py').read_text().replace('si+152','si+523')
exec(jrun[jrun.index('lib=C.CDLL'):jrun.index('for mode,file')])
exec(jrun[jrun.index('original='):jrun.index('for mode,case')])
lib.view.restype=C.c_void_p
base=lib.view()
env["slice_rom"]=lambda start,end,image=env["rom"]: C.string_at(base+start,end-start) if image is env["rom"] else original(start,end,image)
exec((here/"native.py").read_text())
exec((here/'cases.py').read_text())
