from pathlib import Path
import hashlib,subprocess,re
for folder,k in [('../r21-up',1),('../review23',2),('.',2)]:
    root=Path(folder)
    arm=root/'src/obj-mk3-stm32'
    rom=(root/'snes/m3nu.bin').read_bytes()
    print(folder)
    for b in [rom,(arm/'firmware.stm').read_bytes()]:
        print(len(b),hashlib.sha256(b).hexdigest())
    for name in ['memtest','resident','client','watch','panel']:
        path=root/f'snes/i{1 if name=="memtest" else k}-{name}.map'
        if not path.exists():continue
        for a,s in re.findall(r'^([A-F0-9]{6}) (\w+)$',path.read_text(),re.M):
            if s not in 'show_memtest i1_resident i1_candidate i1_rpoll i1_rwait i1_rgate i1_rid i1_rmarker i1_rfail i1_rspin i1_entry i1_show i1_stop i2_cap i2_spin i1_nmi_volume r24_init r24_draw r24_watch r24_reason i1_wait_loop'.split():continue
            pos=int(a,16)-0xc00000
            print(a,s,rom[pos:pos+(4 if s=='show_memtest' else 32)].hex(' '))
    dis=subprocess.check_output(['arm-none-eabi-objdump','-d',arm/'sd2snes.elf'],text=True)
    func=None
    for line in dis.splitlines():
        if re.match('^[0-9a-f]+ <',line):func=line.split('<')[1].split('>')[0]
        if func not in ('main','library_i1_enter','fileman_bank','i2_profile_error','sysinfo_loop'):continue
        if re.search(r'#500\b|#499\b|<((i1_boot_verify|verify|library_i1_enter|i2_profile_error|i2_report|i2_browser_ready|sysinfo_open|sysinfo_pass|fileman_bank|i1_sd_quiesce|i2_drained|psram_stream_buf|sleep_ms)(\.[^>+]*)?)>$',line):
            print(func,line)
