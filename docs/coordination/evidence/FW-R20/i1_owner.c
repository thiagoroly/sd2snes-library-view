#include "config.h"
#include "i1_owner.h"
#include "memory.h"
#include "snes.h"
#include "fpga_spi.h"
#include "crc32.h"
#include "module.h"
#include "usbinterface.h"
#include "radio.h"
#include "msu1.h"
#include "gameinfo.h"
#include "timer.h"
#include "i1_manifest.h"
extern int sd_offload,ff_sd_offload;
extern int i1_sd_quiesce(void);
extern int i1_usb_offline_verified(void);
static uint32_t generation;
static uint8_t menu_owner,armed,offline_boot,prepared;
static uint32_t cookie,restaged_generation;
static uint8_t audio_stopped;
void i1_owner_restage_begin(void){i1_owner_disarm();restaged_generation=0;audio_stopped=0;}
void i1_owner_restage_end(int ok){if(ok && menu_owner && !get_snes_reset())restaged_generation=generation;}
void i1_owner_audio_stopped(void){audio_stopped=1;}
static uint32_t armed_generation;
void i1_owner_offline_boot(void){offline_boot=1;}
void i1_owner_disarm(void){armed=0;prepared=0;armed_generation=0;}
void i1_owner_native_command(uint8_t cmd){i1_owner_disarm();audio_stopped=0;if(cmd!=SNES_CMD_SYSINFO)restaged_generation=0;}
void i1_owner_mapper_change(void){i1_owner_invalidate();}
void i1_owner_invalidate(void){menu_owner=0;restaged_generation=0;audio_stopped=0;i1_owner_disarm();}
void i1_owner_menu_loaded(void){
 i1_owner_invalidate();
 if(generation!=UINT32_MAX){generation++;menu_owner=1;}
}
static int quiet(void){
#if I1_MANIFEST_APPROVED
 if(!i1_usb_offline_verified()||!offline_boot||!menu_owner||!generation||restaged_generation!=generation||!audio_stopped||get_snes_reset()||module_live()||
 radio_active()||menu_music_active()||menu_music_locked()||menu_sfx_active()||
 gameinfo_crc_on||sd_offload||ff_sd_offload||usbint_cmd_pending()||usbint_server_busy()||usbint_server_dat())return 0;
 if((current_features&(FEAT_CMD_UNLOCK|FEAT_2100_LIMIT_NONE))!=(FEAT_CMD_UNLOCK|FEAT_2100_LIMIT_NONE))return 0;
 /* F1 bit15 = SD DMA active. Bit14 is DAC pointer bit8, NOT idle. */
 return !(fpga_status() & 0x8000u);
#else
 return 0;
#endif
}
static int verify(void){
#if I1_MANIFEST_APPROVED
 uint8_t b[64];uint32_t g=generation, end=0;
 if(!quiet())return 0;
 for(unsigned j=0;j<I1_RANGE_COUNT;j++){
  uint32_t off=i1_ranges[j].offset,n=i1_ranges[j].size,crc=crc32_init();
  if(!n||off<end||off>=458752u||n>458752u-off)return 0;
  end=off+n;
  while(n){uint16_t k=n>64?64:(uint16_t)n;if(sram_readblock(b,SRAM_MENU_ADDR+off,k)!=k)return 0;
   for(unsigned i=0;i<k;i++)crc=crc32_update(crc,b[i]);
   off+=k;n-=k;
   if(get_snes_reset())return 0;
  }
  if(crc32_finalize(crc)!=i1_ranges[j].crc)return 0;
 }
 return I1_RANGE_COUNT>0 && g==generation && quiet();
#else
 return 0;
#endif
}
/* PREPARED only during a successful fresh SI2 publication. Exit commits arm. */
int i1_owner_can_publish(void){
 i1_owner_disarm();
 if(snes_get_mcu_cmd()!=SNES_CMD_SYSINFO||!i1_sd_quiesce()||!verify()||
    snes_get_mcu_cmd()!=SNES_CMD_SYSINFO)return 0;
 prepared=1;armed_generation=generation;return 1;
}
void i1_owner_sysinfo_exit(void){
 if(!prepared||armed_generation!=generation||get_snes_reset()||
    snes_get_mcu_cmd()!=MCU_CMD_RDY||!quiet()||cookie==UINT32_MAX){
  i1_owner_disarm();return;
 }
 prepared=0;armed=1;cookie++;
}
int i1_owner_acquire(uint32_t *epoch,uint32_t *token){
 uint32_t g=generation,c=cookie;
 int eligible=armed&&armed_generation==g&&c;
 i1_owner_disarm(); /* consume before any possible failure */
 if(!eligible||snes_get_mcu_cmd()!=0x5b||!quiet()||
    !i1_sd_quiesce()||!verify()||g!=generation||
    snes_get_mcu_cmd()!=0x5b||get_snes_reset())return 0;
 *epoch=g;*token=c;return 1;
}
