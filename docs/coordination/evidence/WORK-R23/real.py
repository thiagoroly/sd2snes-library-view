def part(name,a,b):
    s=Path('src',name).read_text()
    return s[s.index(a):s.index(b,s.index(a)+len(a))]
obj=Path(os.getenv("ARM23","../measure23/src/obj-mk3-stm32"))
fw=(obj/'firmware.stm').read_bytes()
def generate(src):
    import shutil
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
