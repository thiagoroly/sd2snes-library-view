"""Extract the real D24 setter and SPI writer and capture their wire bytes."""
from pathlib import Path
import re
import subprocess
import sys
import tempfile

root = Path(sys.argv[1])
spi = (root / "src/fpga_spi.c").read_text()
header = (root / "src/fpga_spi.h").read_text()
boot = (root / "src/bramdiag.c").read_text()

def definition(name):
    return re.search(rf"^void {name}\([^\n]+\{{\n.*?^\}}", spi, re.M | re.S)[0]

def macro(name):
    return re.search(rf"^#define {name}[^\n]*", header, re.M)[0]

feature = re.search(r"fpga_set_features\(([^;]+)\);", boot)[1]
test = '''
#include <stdint.h>
#include <stdio.h>
#include <assert.h>
static struct { uint8_t bus_compat; } CFG;
static uint16_t current_features;
static uint8_t wire[3];
static unsigned count, active;
static void select_spi(void) { assert(!active); active=1; count=0; }
static void release_spi(void) { assert(active && count==3); active=0; }
static void send_spi(uint8_t v) { assert(active && count<3); wire[count++]=v; }
#define FPGA_SELECT() select_spi()
#define FPGA_DESELECT() release_spi()
#define FPGA_TX_BYTE(v) send_spi(v)
'''
for name in ("FEAT_2100_LIMIT","FEAT_2100_LIMIT_NONE","FEAT_CMD_UNLOCK","FEAT_BUSCOMPAT","FPGA_CMD_SETFEATURE"):
    test += macro(name)+"\n"
test += definition("fpga_cmd16")+"\n"+definition("fpga_set_features")+"\n"
test += """
int main(void) {
 fpga_set_features(BOOT_WORD);
 assert(current_features==0x07a0 && wire[0]==0xed && wire[1]==0x07 && wire[2]==0xa0);
 puts("CFG.bus_compat=0: SPI ED 07 A0; limit=15, command unlock=1, optional bits=0");
 CFG.bus_compat=1;
 fpga_set_features(BOOT_WORD);
 assert(current_features==0x27a0 && wire[0]==0xed && wire[1]==0x27 && wire[2]==0xa0);
 puts("CFG.bus_compat=1 (counterfactual): SPI ED 27 A0");
}
""".replace("BOOT_WORD",feature)
with tempfile.TemporaryDirectory() as directory:
    binary=Path(directory)/"test"
    subprocess.run(["cc","-xc","-std=c11","-Wall","-Wextra","-Werror","-o",str(binary),"-"],
                   input=test,text=True,check=True)
    subprocess.run([binary],check=True)
