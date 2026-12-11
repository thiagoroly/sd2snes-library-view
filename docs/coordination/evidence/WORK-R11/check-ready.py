"""Compile the real D2 readiness predicate with controlled owner/CRC/reset inputs."""
from pathlib import Path
import subprocess
import sys
import tempfile

source = (Path(sys.argv[1]) / "src/bramdiag.c").read_text()
start = source.index("static int bramdiag_ready(void)")
end = source.index("\nvolatile uint8_t bramdiag_offline;", start)
code = r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
static int bramdiag_pair=1, sd_offload, ff_sd_offload, digest_ok=1;
static unsigned owners, resets, calls;
static int get_snes_reset(void) { return !!(owners&1) || resets; }
static int module_live(void) { return !!(owners&2); }
static int radio_active(void) { return !!(owners&4); }
static int menu_music_active(void) { return !!(owners&8); }
static int menu_music_locked(void) { return !!(owners&16); }
static int menu_sfx_active(void) { return !!(owners&32); }
static int bramdiag_check_menu(uint32_t size) {
 assert(size==458752);
 if(resets==0 && digest_ok==2) resets=1;
 calls++;
 return digest_ok;
}
''' + source[start:end] + r'''
int main(void) {
 assert(bramdiag_ready() && calls==1);
 for(owners=1;owners<64;owners++) assert(!bramdiag_ready());
 owners=0;
 sd_offload=1; assert(!bramdiag_ready()); sd_offload=0;
 ff_sd_offload=1; assert(!bramdiag_ready()); ff_sd_offload=0;
 bramdiag_pair=0; assert(!bramdiag_ready()); bramdiag_pair=1;
 assert(calls==1);
 digest_ok=0; assert(!bramdiag_ready() && calls==2);
 digest_ok=2; assert(!bramdiag_ready() && calls==3 && resets);
 puts("PASS D2 readiness: 63 owner masks, 2 offload flags, no pair, CRC mismatch, reset during CRC, positive");
}
'''
with tempfile.TemporaryDirectory() as d:
    runner=Path(d)/"verify"
    subprocess.run(["cc","-xc","-std=c11","-Wall","-Wextra","-Werror","-pedantic",
                    "-fsanitize=address,undefined","-no-pie","-o",str(runner),"-"],
                   input=code,text=True,check=True)
    subprocess.run([runner],check=True)
