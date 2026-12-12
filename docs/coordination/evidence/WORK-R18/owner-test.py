"""Exercise the actual C owner and SysInfo loop with a synthetic host-only range."""
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

source = Path(sys.argv[1]).resolve() / "src"
with TemporaryDirectory() as temp:
    root = Path(temp)
    for name in ("i1_owner.c", "i1_owner.h", "sysloop.c"):
        shutil.copyfile(source / name, root / name)
    for name in ("config", "memory", "snes", "fpga_spi", "crc32", "module",
                 "usbinterface", "radio", "msu1", "gameinfo", "timer", "sysinfo",
                 "netblk", "i1_manifest"):
        (root / (name + ".h")).touch()
    (root / "test.c").write_text(r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define LIBRARY_I1
#define I1_MANIFEST_APPROVED 1
#define I1_RANGE_COUNT 2
#define SRAM_MENU_ADDR 0
#define SRAM_SYSINFO_ADDR 64
#define SNES_CMD_SYSINFO 3
#define MCU_CMD_RDY 0x55
#define SYSINFO_MAGIC0 0x53
#define SYSINFO_MAGIC1 0x49
#define SYSINFO_VERSION 2
#define SYSINFO_FLAG_NOOVL 128
#define SYSINFO_FLAG_SD_GONE 1
#define SYSINFO_FLAG_FS_BUSY 2
#define FEAT_CMD_UNLOCK 1
#define FEAT_2100_LIMIT_NONE 2

static struct { uint32_t offset, size, crc; } i1_ranges[] = {{0,2,3},{3,1,4}};
typedef struct { unsigned char header[4]; char fw_str[24]; } sysinfo_blk_t;
static uint8_t ram[128]={1,2,3,4}, cmd, reset, flags;
static uint32_t current_features=3;
static uint16_t fpga;
static int menu_music, sfx, music_lock, module, radio, usb_bad, usb_pending;
static int usb_busy, usb_data, sd_bad, sd_offload, ff_sd_offload, gameinfo_crc_on;
static int delays, passes, positive, leave_after=1, change_on_id, reset_on_read;
static int reset_on_delay;

static uint8_t snes_get_mcu_cmd(void){return cmd;}
static int get_snes_reset(void){return reset;}
static int module_live(void){return module;}
static int radio_active(void){return radio;}
static int menu_music_active(void){return menu_music;}
static int menu_music_locked(void){return music_lock;}
static int menu_sfx_active(void){return sfx;}
static int usbint_cmd_pending(void){return usb_pending;}
static int usbint_server_busy(void){return usb_busy;}
static int usbint_server_dat(void){return usb_data;}
static uint16_t fpga_status(void){return fpga;}
int i1_usb_offline_verified(void){return !usb_bad;}
int i1_sd_quiesce(void){return !sd_bad;}
static uint32_t crc32_init(void){return 0;}
static uint32_t crc32_update(uint32_t acc,uint8_t byte){return acc+byte;}
static uint32_t crc32_finalize(uint32_t acc){return acc;}

static int sram_readblock(void *a,uint32_t off,uint16_t n){
  memcpy(a,ram+off,n);
  if(reset_on_read) reset=1;
  return n;
}
static uint8_t sram_readbyte(uint32_t off){return ram[off];}
static void sram_writeblock(const void *a,uint32_t off,uint16_t n){
  memcpy(ram+off,a,n);
  if(change_on_id) cmd=MCU_CMD_RDY;
}
static void sram_writebyte(uint8_t b,uint32_t off){
  ram[off]=b;
  if(off==64 && b==SYSINFO_MAGIC0){
    assert(ram[65]==SYSINFO_MAGIC1);
    assert(!memcmp(ram+68,"3.0.1-I1B8-01",13));
    ++positive;
  }
}
static void echo_mcu_cmd(void){}
static void menu_sfx_stop(void){sfx=0;}
static int sysinfo_open(void){return 1;}
static int sysinfo_pass(int measured){
  ++passes;
  memcpy(ram+64,"SI\2\0native",11);
  ram[67]=flags;
  return measured;
}
static void delay_ms(int n){
  assert(n==100);
  if(++delays==leave_after) cmd=MCU_CMD_RDY;
  if(reset_on_delay) reset=1;
}
static void usbint_handler(void){}
static void netblk_host_watch(void){}

#include "i1_owner.c"
#include "sysloop.c"

static int enter(uint32_t *e,uint32_t *t){cmd=0x5b;return i1_owner_acquire(e,t);}
static void arm(void){
  cmd=3; assert(i1_owner_can_publish());
  cmd=MCU_CMD_RDY; i1_owner_sysinfo_exit();
}
#define BLOCK(variable) do { variable=1; cmd=3; assert(!i1_owner_can_publish()); \
                             variable=0; assert(!enter(&e,&t)); } while(0)

int main(void){
  uint32_t e=0,t=0,prev;
  i1_owner_offline_boot();
  i1_owner_menu_loaded();
  assert(!enter(&e,&t));
  arm();
  assert(enter(&e,&t) && e==1 && t==1);
  assert(!enter(&e,&t));

  arm(); prev=t; ram[1]^=1;
  assert(!enter(&e,&t) && t==prev);
  ram[1]^=1; assert(!enter(&e,&t));
  arm(); sd_bad=1; assert(!enter(&e,&t));
  sd_bad=0; assert(!enter(&e,&t));
  arm(); i1_owner_native_command(4); assert(!enter(&e,&t));
  arm(); i1_owner_disarm(); assert(!enter(&e,&t)); /* FM restage entry hook */
  arm(); i1_owner_mapper_change(); assert(!enter(&e,&t));
  i1_owner_menu_loaded(); arm(); assert(enter(&e,&t) && e==2 && t>prev);

  BLOCK(module); BLOCK(radio); BLOCK(usb_bad); BLOCK(usb_busy); BLOCK(usb_pending);
  BLOCK(usb_data); BLOCK(sd_offload); BLOCK(ff_sd_offload); BLOCK(menu_music);
  BLOCK(sfx); BLOCK(music_lock); BLOCK(gameinfo_crc_on); BLOCK(reset); BLOCK(reset_on_read);
  reset=0;
  for(fpga=0x4000;fpga;fpga<<=1){cmd=3;assert(!i1_owner_can_publish());}
  i1_ranges[1].offset=1;
  cmd=3; assert(!i1_owner_can_publish()); i1_ranges[1].offset=3;
  arm(); cmd=4; assert(!i1_owner_acquire(&e,&t)); assert(!enter(&e,&t));
  cmd=3; assert(i1_owner_can_publish()); cmd=4; i1_owner_sysinfo_exit(); assert(!enter(&e,&t));

  cmd=3; leave_after=3; sysinfo_loop();
  assert(passes==1 && delays==3 && positive==1 && enter(&e,&t));
  assert(!enter(&e,&t));
  cmd=3; delays=0; leave_after=1; change_on_id=1; sysinfo_loop();
  assert(!ram[64] && positive==1 && !enter(&e,&t));
  change_on_id=0; cmd=3; delays=0; reset_on_delay=1; sysinfo_loop();
  assert(!enter(&e,&t)); reset=reset_on_delay=0;
  flags=SYSINFO_FLAG_FS_BUSY; cmd=3; delays=0; sysinfo_loop();
  assert(positive==2 && !enter(&e,&t));

  puts("PASS: actual owner and loop, synthetic range and host stubs");
  puts("PASS: repeat poll, one-use, fresh generation/cookie, invalidation, corrupt/overlap,");
  puts("      owner busy flags, missed publication/exit and reset during CRC/after publication");
}
''')
    subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror",
                    "-fsanitize=undefined", "test.c", "-o", "owner-test"],
                   cwd=root, check=True)
    subprocess.run([str(root / "owner-test")], check=True)
