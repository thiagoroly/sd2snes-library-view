def part(name,a,b):
    s=Path('src',name).read_text()
    return s[s.index(a):s.index(b,s.index(a)+len(a))]
obj=Path(os.getenv("ARM23","../w24/src/obj-mk3-stm32"))
fw=(obj/'firmware.stm').read_bytes()
def generate(src):
    import shutil
    def defines(file,prefixes):
        return ''.join(l+'\n' for l in Path('src',file).read_text().splitlines() if l.startswith(tuple('#define '+p for p in prefixes)))
    (src/'si.inc').write_text(
        defines('netblk.h',['NB_HS_','NB_HOST ' ,'NB_HOST_LEN '])+
        defines('memmap.h',['SRAM_SNES_STATUS_ADDR ','SRAM_NETBLK_ADDR ','MENU_ADDR_SYSINFO_CAPS ','MENU_CAP_MAGIC','MENU_CAP_SYSINFO_VER '])+
        part('snes.h','typedef struct __attribute__ ((__packed__)) _snes_status','} snes_status_t;')+'} snes_status_t;\nsnes_status_t STS;\n'+
        part('snes.c','void status_save_from_menu()', '\n}')+'\n}\n'+
        part('sgb.h','enum { SGB_BIOS_CHECK',';')+';\n'+
        part('sysinfo.c','static uint32_t sd_tacc_max','/* the measured SNES')+
        part('sysinfo.c','static int write_sysinfo(int sd_measured);','static void write_sysinfo_legacy(void) {')+
        'static void write_sysinfo_legacy(void){abort();}\n'+
        'static void si_setstr'+Path('src/sysinfo.c').read_text().split('static void si_setstr',1)[1])
    for name,needle,i in [('restage','i1_owner_restage_end(',0)]:
        p=src/(name+'.inc')
        assert p.read_text().count(needle)==1
        p.write_text(p.read_text().replace(needle,f'inject_ticks(lag[{i}]);'+needle))
    p=src/'ff.c'
    body=p.read_text()
    pos=body.index('{',body.index('FRESULT f_getfree ('))+1
    p.write_text(body[:pos]+'extern void fat_latency(void);fat_latency();'+body[pos:])
    shutil.copyfile(here/'sys.inc'  ,src/'sys.inc')
    (src/'ovl_stub.c').write_text(part('ovl_stub.c','int ovl_enter(', '/* the overlays'))
    for f in 'cfg.h theme.h ovl.c ovl.h filetypes.h fontname.h fontname.c themereg.c'.split():
        shutil.copyfile(Path('src',f),src/f)
    (src/'id.inc').write_text('const char fwhdr[16]={'+','.join(map(str,fw[:16]))+'};')
    (src/'writers.inc').write_text(part('snes.h','typedef struct __attribute__ ((__packed__)) _mcu_status','} mcu_status_t;')+'} mcu_status_t;\nmcu_status_t STM;\n'+
        part('cfg.c','void cfg_load_to_menu()', '/* dump binary')+
        part('snes.c','void status_load_to_menu()', 'void status_save_from_menu')+
        part('fileman.c','uint16_t fm_clip_count;', 'void fileman_forget(')+
        part('theme.c','static const char GFXPTR_MAGIC','/* theme_open and')+
        part('theme.c','void __attribute__((noinline)) theme_apply','static void theme_set_str'))
    (src/'scan.inc').write_text(part('filetypes.c','static int has_sd2snes','static uint8_t msu_probe_walk(DIR *dir, uint32_t self);')+
        part('filetypes.c','static int dirent_shown(', 'uint8_t dir_may_open_as_msu(')+
        part('filetypes.c','SNES_FTYPE determine_filetype(', 'int get_num_dirent(')+
        Path('src/filetypes.c').read_text().split('void make_filesize_string(')[-1].join(['void make_filesize_string(','\n'])+
        part('main.c','void menu_cmd_readdir(', '#ifdef GBC_WEDGE_DIAG'))
def add_overlays():
    for file in fixture.glob('*.img'):
        image=bytearray(file.read_bytes())
        cluster=920
        for item in sorted(obj.glob('ovl?.stm')):
            b=item.read_bytes()
            assert b[4:8]==fw[12:16]
            p=next(i for i in range(34*512,35*512,32) if not image[i])
            image[p:p+32]=entry(item.stem.upper().encode().ljust(8)+b'STM',cluster,len(b))
            for start in range(0,len(b),512):
                for off in (512,5120):
                    k=off+cluster+cluster//2
                    x=int.from_bytes(image[k:k+2],'little')
                    v=0xfff if start+512>=len(b) else cluster+1
                    image[k:k+2]=((x&15)|(v<<4) if cluster&1 else (x&0xf000)|v).to_bytes(2,'little')
                a=(31+cluster)*512
                image[a:a+512]=b[start:start+512].ljust(512,b'\0')
                cluster+=1
        file.write_bytes(image)
    for name,off in [('bad-crc',100),('bad-id',4)]:
        image=bytearray((fixture/'card.img').read_bytes())
        image[(31+920)*512+off]^=1
        (fixture/(name+'.img')).write_bytes(image)
