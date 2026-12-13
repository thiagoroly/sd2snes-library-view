/* Cooperative MCU on a host stack. Production owner, sysloop, BRAM session,
   reader and FatFs are linked; only devices/native SysInfo fields are modeled. */
#include <assert.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <ucontext.h>
#include "shim.h"
#include "diskio.h"
#include "i1_owner.h"
#include "i1_manifest.h"

#define CMD 0x2a00
#define ACK 0x2a02
static uint8_t mem[0x1000000], mcu_stack[1<<20];
static ucontext_t driver, mcu;
static FILE *image;
static FATFS fs;
static int mode, reset, sealed, ended, ready, hello, frames, fence, disk_reads, injected;
static uint32_t ticks, stream_addr;
int sd_offload, ff_sd_offload, sd_offload_partial;
uint16_t sd_offload_partial_start, sd_offload_partial_end;
uint32_t current_features=3;
int gameinfo_crc_on;
FIL file_handle;
FRESULT file_res;
uint8_t file_buf[512];

int dirindex_find(const char *path,uint32_t *cluster,uint32_t *size) {
  (void)path;(void)cluster;(void)size;return -1;
}
DWORD get_fattime(void){return 0;}
int vsnprintf_hexup(char *b,size_t n,const char *fmt,va_list args){return vsnprintf(b,n,fmt,args);}
DSTATUS disk_initialize(BYTE d){return d?STA_NOINIT:0;}
DSTATUS disk_status(BYTE d){return disk_initialize(d);}
DRESULT disk_read(BYTE d,BYTE *b,DWORD s,UINT n){
  assert(!d && n);++disk_reads;
  if((mode==4 && reset && stream_addr>SRAM_MENU_ADDR) ||
     (mode==11 && !reset && !sealed && file_handle.fptr>=0x30000 && n))return RES_ERROR;
  return fseek(image,(long)s*512,SEEK_SET)||fread(b,512,n,image)!=n?RES_ERROR:RES_OK;
}
DRESULT disk_write(BYTE d,const BYTE *b,DWORD s,UINT n){
  (void)d;(void)b;(void)s;(void)n;abort();
}
DRESULT disk_ioctl(BYTE d,BYTE c,void *p){(void)p;return !d&&c==CTRL_SYNC?RES_OK:RES_PARERR;}

void file_open(const uint8_t *p,BYTE m){file_res=f_open(&file_handle,(const TCHAR*)p,m);}
void file_close(void){file_res=f_close(&file_handle);if(mode==5 && reset)file_res=FR_DISK_ERR;}
static FRESULT host_seek(FIL *fp,DWORD offset){
  if(mode==3 && reset)return FR_DISK_ERR;
  return f_lseek(fp,offset);
}
uint16_t sram_readblock(void *p,uint32_t a,uint16_t n){
  if(mode==10 && !reset && a>=SRAM_MENU_ADDR && !sealed && mem[CMD]==3 && !injected){
    mem[0xc56616]^=1;injected=1;
  }
  memcpy(p,mem+a,n);
  return n;
}
uint16_t sram_writeblock(void *p,uint32_t a,uint16_t n){
  if(sealed) assert(a==SRAM_SYSINFO_ADDR || a==SRAM_SYSINFO_ADDR+1 ||
                    a==SRAM_SYSINFO_ADDR+offsetof(sysinfo_blk_t,fw_str));
  memcpy(mem+a,p,n);
  if(mode==16 && a==SRAM_SYSINFO_ADDR+offsetof(sysinfo_blk_t,fw_str))reset=1;
  return n;
}
uint8_t sram_readbyte(uint32_t a){return mem[a];}
void sram_writebyte(uint8_t v,uint32_t a){
  if(a==SRAM_SYSINFO_ADDR && v=='S' &&
     !memcmp(mem+a+offsetof(sysinfo_blk_t,fw_str),"3.0.1-I1B8-01",13)){
    assert(i1_offline&&!sealed&&mem[CMD]==3&&mem[ACK]==3);
    sealed=1;
    if(mode==17)mem[a+offsetof(sysinfo_blk_t,fw_str)] ^= 1;
  }
  mem[a]=v;
}
uint8_t snes_get_mcu_cmd(void){return mem[CMD];}
uint8_t get_snes_reset(void){return reset;}
void snes_set_mcu_cmd(uint8_t v){
  if(!v && sealed && !hello && mode==9)reset=1;
  mem[CMD]=v;
}
void snes_set_snes_cmd(uint8_t v){
  if(v==0x55 && sealed){assert(!mem[CMD]&&!reset&&!fence);++ready;}
  mem[ACK]=v;
}
void echo_mcu_cmd(void){snes_set_snes_cmd(mem[CMD]);}
void snescmd_readblock(void *p,uint16_t a,uint16_t n){
  assert(sealed && a==0x2a04 && n==12 && !fence);
  memcpy(p,mem+a,n);++frames;
  if(mem[a]==0x10)++hello;
  if(mem[a]==0x19)fence=1;
}
void snescmd_writeblock(void *p,uint16_t a,uint16_t n){
  assert(!fence && a>=0x2a04 && a+n<=0x2a10);
  memcpy(mem+a,p,n);
}
void snescmd_writebyte(uint8_t v,uint16_t a){snescmd_writeblock(&v,a,1);}
uint32_t getticks(void){return ticks;}
uint16_t fpga_status(void){return mode==8 && !reset?0x8000:0;}
uint8_t fpga_sfx_status(void){return mode==12?2:0;}
int i1_usb_offline_verified(void){return 1;}
int i1_sd_quiesce(void){return !sd_offload&&!ff_sd_offload;}
int module_live(void){return 0;}
int radio_active(void){return 0;}
int menu_music_active(void){return 0;}
int menu_music_locked(void){return 0;}
int menu_sfx_active(void){return 0;}
void menu_sfx_stop(void){}
void usbint_handler(void){assert(!sealed);}
int usbint_cmd_pending(void){return 0;}
int usbint_server_busy(void){return 0;}
int usbint_server_dat(void){return 0;}
void netblk_host_watch(void){assert(!sealed);}
int sysinfo_open(void){return 1;}
int sysinfo_pass(int m){
  sysinfo_blk_t b={.magic={'S','I'},.version=2,.fw_str="native"};
  assert(!sealed);
  sram_writeblock(&b,SRAM_SYSINFO_ADDR,sizeof b);
  return m;
}
static void yield(void){assert(!swapcontext(&mcu,&driver));}
void sleep_ms(unsigned ms){ticks+=ms;yield();}
void delay_ms(unsigned ms){sleep_ms(ms);}
typedef struct { uint8_t *filename, flags; uint32_t base_addr,filesize,file_offset; } load_ctx_t;
static struct {int mapper_id,bsx_baseunit;uint32_t offset,load_address,romsize_bytes;} romprops;
static int ips_recore_active,ips_recore_skip_restream;
int sd_offload_tgt,newcard;
static uint8_t load_stream_res;
#define LOADROM_WAIT_SNES 4
#define LOADROM_WITH_COMBO 8
#define SRAM_BSX_BIOS_ADDR 0x880000
static void set_mcu_addr(uint32_t addr){stream_addr=addr;}
static void nes_dbg_log(const char *message){(void)message;}
static void uart_putc(int v){(void)v;}
static UINT file_read(void){
  UINT n=0;
  file_res=f_read(&file_handle,file_buf,sizeof file_buf,&n);
  if(!file_res && n){sram_writeblock(file_buf,stream_addr,n);stream_addr+=n;}
  ff_sd_offload=0;return n;
}
#define f_lseek host_seek
#include "load-stream.inc"
#undef f_lseek
#include "restage.inc"

static void service(void) {
  while(!ended){
    uint8_t c=mem[CMD];
    if(c==0x50){
      assert(!sealed&&mem[0x2a0c]==1);
      i1_owner_native_command(c);
      fileman_bank();
      if(mode==13)i1_owner_mapper_change();
      snes_set_mcu_cmd(0);snes_set_snes_cmd(0x55);
    }else if(c==3){
      assert(!sealed);i1_owner_native_command(c);sysinfo_loop();
      snes_set_mcu_cmd(0);snes_set_snes_cmd(0x55);
    }else assert(!c || sealed);
    yield();
  }
}
int joint_open(const char *path,int fail){
  mode=fail;reset=1;sealed=ended=ready=hello=frames=fence=disk_reads=injected=0;
  sd_offload=ff_sd_offload=0;i1_offline=0;stream_addr=ticks=0;
  if(image)fclose(image);
  image=fopen(path,"rb");assert(image);
  memset(mem,0,sizeof mem);
  i1_owner_invalidate();i1_owner_offline_boot();
  assert(f_mount(&fs,"0:",1)==FR_OK);
  uint8_t name[]=MENU_FILENAME;
  load_ctx_t c={.filename=name,.base_addr=SRAM_MENU_ADDR,.filesize=0x70000};
  assert(i1_boot_menu_path(name));
  load_stream(&c);
  if(load_stream_res)return -1;
  if(!i1_boot_verify(0))return -2;
  if(mode==6)mem[0xc0fc36]^=1;   /* protected byte, after full CRC */
  if(mode==7)mem[0xc10000]^=1;   /* known mutable font byte */
  if(mode==14)reset=0;
  i1_owner_mapper_change();     /* same invalidation boundary as set_mapper(7) */
  if(!i1_boot_verify(1))return -3;
  i1_owner_menu_loaded();
  reset=0;
  mem[0xffaa00]='F';mem[0xffaa01]='C';mem[0xffaa02]=1;mem[ACK]=0x55;
  assert(!getcontext(&mcu));
  mcu.uc_stack.ss_sp=mcu_stack;mcu.uc_stack.ss_size=sizeof mcu_stack;
  mcu.uc_link=NULL;makecontext(&mcu,service,0);
  return 0;
}
void joint_step(void){assert(!swapcontext(&driver,&mcu));}
unsigned joint_read(unsigned a){assert(a<sizeof mem);return mem[a];}
void joint_write(unsigned a,unsigned v){
  assert(a<sizeof mem);
  mem[a]=(uint8_t)((mode==15 && a==CMD && v==MCU_CMD_RDY)?4:v);
}
int joint_reacquire(void){
  uint32_t epoch=0,token=0;
  return i1_owner_acquire(&epoch,&token);
}
unsigned joint_counter(unsigned n){
  const unsigned counters[]={sealed,ready,hello,frames,fence,disk_reads,reset};
  assert(n<sizeof counters/sizeof *counters);return counters[n];
}
