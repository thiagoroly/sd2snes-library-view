"""Exercise exact C readiness/allowlist bodies with synthetic ownership inputs."""
from pathlib import Path
import re
import subprocess
import sys
import tempfile

root = Path(sys.argv[1])
source = (root / "src/bramdiag.c").read_text()
header = (root / "src/snes.h").read_text()
gates = source[source.index("int bramdiag_native_allowed"):source.index("uint8_t bramdiag_pair;")]
names = set(re.findall(r"SNES_CMD_\w+", gates))
denied = ["LOAD_LANG", "LOAD_MENU_SPC", "SAVE_CFG", "LOAD_AUTOBOOT", "RADIO", "LINK_GAME"]
names.update("SNES_CMD_" + name for name in denied)
defines = "\n".join(re.search(rf"^#define\s+{name}\s+\(0x[0-9a-fA-F]+\)", header, re.M)[0]
                    for name in sorted(names))
code = '''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
static uint8_t bramdiag_pair = 1;
static unsigned owners, digest_reads;
static int sd_offload, ff_sd_offload, digest_ok = 1;
static int get_snes_reset(void) {return !!(owners&1);}
static int module_live(void) {return !!(owners&2);}
static int radio_active(void) {return !!(owners&4);}
static int menu_music_active(void) {return !!(owners&8);}
static int menu_music_locked(void) {return !!(owners&16);}
static int menu_sfx_active(void) {return !!(owners&32);}
static int bramdiag_check_menu(uint32_t bytes) {
    assert(bytes==458752);
    digest_reads++;
    return digest_ok;
}
''' + defines + "\n" + gates + '''
int main(void) {
    assert(bramdiag_ready() && digest_reads==1);
    for (owners=1; owners<64; owners++) assert(!bramdiag_ready());
    owners=0;
    sd_offload=1; assert(!bramdiag_ready()); sd_offload=0;
    ff_sd_offload=1; assert(!bramdiag_ready()); ff_sd_offload=0;
    bramdiag_pair=0; assert(!bramdiag_ready()); bramdiag_pair=1;
    assert(digest_reads==1);
    digest_ok=0; assert(!bramdiag_ready() && digest_reads==2);
    unsigned count=0;
    for (unsigned cmd=0;cmd<256;cmd++) count+=(unsigned)bramdiag_native_allowed((uint8_t)cmd);
    assert(count==7);
''' + "\n".join(f"    assert(!bramdiag_native_allowed(SNES_CMD_{name}));" for name in denied) + '''
    puts("PASS readiness: positive, 63 owner masks, 2 offloads, missing pair, digest mismatch");
    puts("PASS allowlist: 256 values, 7 allow; explicitly rejected boot and ingress commands");
}
'''
with tempfile.TemporaryDirectory() as directory:
    runner = Path(directory) / "runner"
    subprocess.run(["cc","-xc","-std=c11","-Wall","-Wextra","-Werror","-pedantic",
                    "-fsanitize=address,undefined","-no-pie","-o",str(runner),"-"],
                   input=code, text=True, check=True)
    subprocess.run([runner],check=True)
