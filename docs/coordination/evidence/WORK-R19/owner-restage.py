"""Exercise the actual C owner, sealed SysInfo and extracted fileman_bank with host stubs."""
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
    fileman=(source / "fileman.c").read_text()
    begin=fileman.index("void fileman_bank(void)")
    end=fileman.index("\nstatic void fm_stat_error",begin)
    (root / "restage.c").write_text(fileman[begin:end])
    (root / "test.c").write_text(r'''
#include <assert.h>
#include <setjmp.h>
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
volatile uint8_t i1_offline;
static jmp_buf done;
static int services, sleeps, terminal, unexpected_command;
static int open_fail, seek_fail, short_read, close_fail, wrong_tell, close_count;
static unsigned restage_size=0x70000;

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
static void snes_set_mcu_cmd(uint8_t value){cmd=value;}
static void snes_set_snes_cmd(uint8_t value){
  assert(value==MCU_CMD_RDY && !cmd && !ram[64]);
  cmd=unexpected_command?4:0x5b;
}
static uint8_t fpga_sfx_status(void){return sfx?2:0;}

static void menu_sfx_stop(void){}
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
static void usbint_handler(void){++services;}
static void netblk_host_watch(void){++services;}
static void sleep_ms(unsigned n){
  assert(n==1 && i1_offline);
  if(++sleeps==3 && cmd==3) {
    assert(ram[64]==0x53 && !services);
    cmd=MCU_CMD_RDY;
    if(reset_on_delay)reset=1;
  }
  if(sleeps>6)longjmp(done,1);
}

#define FR_OK 0
#define FA_READ 1
#define MENU_FILENAME "/sd2snes/m3nu.bin"
static int file_res,file_handle;
static void file_open(const uint8_t *path,int mode){
  assert(!strcmp((const char *)path,MENU_FILENAME) && mode==FA_READ);
  file_res=open_fail;
}
static void file_close(void){++close_count;file_res=close_fail;}
#define f_size(f) (restage_size)
#define f_tell(f) (restage_size-(unsigned)wrong_tell)
static int f_lseek(int *file,unsigned off){
  assert(file==&file_handle && off==0x30000);return seek_fail;
}
static int psram_stream(int *file,unsigned addr,unsigned len,void (*pump)(void)){
  assert(file==&file_handle && addr==0x30000 && len && !pump);return !short_read;
}


#include "i1_owner.c"
#include "sysloop.c"
#include "restage.c"
void library_i1_enter(void){
  uint32_t e=0,t=0;
  assert(i1_owner_acquire(&e,&t) && e && t);
  ++terminal;
  longjmp(done,1);
}

static int enter(uint32_t *e,uint32_t *t){cmd=0x5b;return i1_owner_acquire(e,t);}
static void arm(void){
  fileman_bank();
  i1_owner_set_audio_stopped(1);
  cmd=3; assert(i1_owner_can_publish());
  cmd=MCU_CMD_RDY; assert(i1_owner_sysinfo_exit());
}
static void sealed(void){
  cmd=3;sleeps=services=delays=0;
  if(!setjmp(done))sysinfo_loop();
  assert(!services && !ram[64]);
}
#define BAD_RESTAGE(flag) do { flag=1; fileman_bank(); assert(!i1_owner_restage_ready()); flag=0; } while(0)
int main(void){
  uint32_t e=0,t=0;
  i1_owner_offline_boot(); i1_owner_menu_loaded();
  BAD_RESTAGE(open_fail); BAD_RESTAGE(seek_fail); BAD_RESTAGE(short_read);
  BAD_RESTAGE(close_fail); BAD_RESTAGE(wrong_tell);
  restage_size=0x70001; fileman_bank(); assert(!i1_owner_restage_ready());restage_size=0x70000;
  fileman_bank(); assert(i1_owner_restage_ready());
  i1_owner_native_command(4); assert(!i1_owner_restage_ready());
  fileman_bank(); cmd=3; assert(!i1_owner_can_publish());
  i1_owner_set_audio_stopped(1);
  sfx=1; assert(!i1_owner_can_publish()); sfx=0;
  fpga=0x8000; assert(!i1_owner_can_publish());
  fpga=0x4000; assert(i1_owner_can_publish());
  cmd=MCU_CMD_RDY; assert(i1_owner_sysinfo_exit()); assert(enter(&e,&t));
  assert(!enter(&e,&t));
  fpga=0;
  arm(); fileman_bank(); assert(!enter(&e,&t));
  arm(); reset=1; assert(!enter(&e,&t)); reset=0;

  fileman_bank(); i1_owner_native_command(3); sealed();
  assert(positive==1 && passes==1 && terminal==1 && !enter(&e,&t));
  fileman_bank(); change_on_id=1; sealed();
  assert(positive==1 && terminal==1 && !enter(&e,&t)); change_on_id=0;
  fileman_bank(); reset_on_delay=1; sealed();
  assert(positive==2 && terminal==1 && !enter(&e,&t)); reset=reset_on_delay=0;
  fileman_bank(); unexpected_command=1; sealed();
  assert(positive==3 && terminal==1 && !enter(&e,&t));
  puts("PASS actual restage: open, seek, short stream, tell, length, close, native invalidation");
  puts("PASS owner: stop required, audio restart refused, busy bit15, pointer bit14 allowed, reset and consume");
  puts("PASS actual sealed SysInfo: one stable marker, zero services, clear before ready, HELLO only, late/foreign/reset refusal");
}
''')
    subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror",
                    "-fsanitize=undefined", "test.c", "-o", "owner-test"],
                   cwd=root, check=True)
    subprocess.run([str(root / "owner-test")], check=True)
