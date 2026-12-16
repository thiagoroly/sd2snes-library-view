#include <strings.h>
#include "cfg.h"
#include "theme.h"
#include "filetypes.h"
#include "fontname.h"
#include "crc32.h"
#include "ovl.h"
#include "psram_io.h"
#include "id.inc"
#define OVL_END ((uintptr_t)ptrcache+sizeof ptrcache)
#define OVL_BUILT 0x73
uint32_t ptrcache[4096];
static void module_gate(int c){assert(!module_live());}
#include "ovl.c"
#define SRAM_THEME_BG_ADDR 0xfa9000
#define SRAM_FONT_ORIG_ADDR 0xfa8000
#define SRAM_MENU_CFG_ADDR 0xff0100
#define SRAM_MCU_STATUS_ADDR 0xff1100
#define SRAM_FM_CLIPINFO_ADDR 0xffaa00
#define FM_CLIPINFO_LEN 8
#define FM_VERSION 1
#define FM_CLIP_NONE 0
#define SRAM_DIR_ADDR 0xdb0000
#define SRAM_DIR_STRINGS_END 0xe00000
cfg_t CFG={.brightness_limit=15,.onboarding_version=5};
uint8_t file_lfn[256];
void sram_writelong(uint32_t v,uint32_t a){memcpy(mem+a,&v,4);}
uint32_t sram_readlong(uint32_t a){uint32_t v;memcpy(&v,mem+a,4);return v;}
void sram_readstrn(void *p,uint32_t a,int n){strncpy(p,(char*)mem+a,n);}
void sort_dir(uint32_t a,int n){abort();}
void menu_sfx_pump(void){}
void manual_invalidate_resident(void){}
void uart_puts_hex(char *s){}
void snescmd_writeshort(uint16_t v,uint16_t a){memcpy(mem+a,&v,2);}
uint32_t snescmd_readlong(uint16_t a){return sram_readlong(a);}
void snescmd_readstrn(void *p,uint16_t a,int n){sram_readstrn(p,a,n);}
void snes_get_filepath(uint8_t*p,int n){sram_readstrn(p,sram_readlong(0x2a04)&0xffffff,n);}
static void i2_native_ready(void);
#define theme_apply host_theme_apply
#define theme_font_file host_theme_font_file
#define theme_font_edges host_theme_font_edges
#include "writers.inc"
#include "ovl_stub.c"
#undef theme_apply
#undef theme_font_file
#undef theme_font_edges
#define CALL_HOST(name) void name(void){assert(reset&&i1_offline&&!ovl_depth&&ovl_enter(1));host_##name();assert(ovl_depth==1&&reset);ovl_depth--;}
CALL_HOST(theme_apply)
CALL_HOST(theme_font_file)
CALL_HOST(theme_font_edges)
void swap_media(const char *path){assert(!reset && !sealed && ovl_cur==1);fclose(image);image=fopen(path,"rb");assert(image);}
#include "sys.inc"
#define printf(...) ((void)0)
#include "scan.inc"
#undef printf
int root_request(void){
 if(!restored||reset||mem[CMD]!=10||mem[ACK]||i1_offline)return -1;
 assert(sram_readlong(SRAM_SCRATCHPAD)==0x12345678);
 echo_mcu_cmd();
 menu_cmd_readdir();
 int n=mem[0x2a04]+256*mem[0x2a05];
 i2_native_ready();
 return n;
}
int gameinfo_font_cp(uint32_t cp,uint8_t*out){abort();}
void prompt(int tour,int clock){
 CFG.onboarding_version=tour;
 STM.rtc_valid=CFG.ask_clock_on_boot=clock;
}
void custom(int variant){
 CFG.skin_name[0]=variant==1?'/':0;
 CFG.font_name[0]=variant==2?'/':0;
 CFG.text_outline_mode=variant==3?TEXT_EDGE_OFF:0;
 CFG.text_antialias_mode=variant==4?TEXT_EDGE_OFF:0;
}
