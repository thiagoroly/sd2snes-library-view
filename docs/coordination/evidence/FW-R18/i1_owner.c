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
static uint8_t menu_owner,armed,offline_boot;
static uint32_t armed_generation;
void i1_owner_offline_boot(void){offline_boot=1;}
void i1_owner_disarm(void){armed=0;armed_generation=0;}
void i1_owner_native_command(uint8_t cmd){(void)cmd;i1_owner_disarm();}
void i1_owner_mapper_change(void){i1_owner_invalidate();}
void i1_owner_invalidate(void){menu_owner=0;i1_owner_disarm();}
void i1_owner_menu_loaded(void){
 i1_owner_invalidate();
 if(generation!=UINT32_MAX){generation++;menu_owner=1;}
}
static int verify(void){
#if I1_MANIFEST_APPROVED
 uint8_t b[64];
 if(!i1_usb_offline_verified()||!offline_boot||!menu_owner||!generation||get_snes_reset()||module_live()||
 radio_active()||menu_music_active()||menu_music_locked()||menu_sfx_active()||
 gameinfo_crc_on||sd_offload||ff_sd_offload||usbint_cmd_pending()||usbint_server_busy()||usbint_server_dat())return 0;
 if((current_features&(FEAT_CMD_UNLOCK|FEAT_2100_LIMIT_NONE))!=(FEAT_CMD_UNLOCK|FEAT_2100_LIMIT_NONE))return 0;
 for(unsigned j=0;j<I1_RANGE_COUNT;j++){
  uint32_t off=i1_ranges[j].offset,n=i1_ranges[j].size,crc=crc32_init();
  if(!n||off>=458752u||n>458752u-off)return 0;
  while(n){uint16_t k=n>64?64:(uint16_t)n;if(sram_readblock(b,SRAM_MENU_ADDR+off,k)!=k)return 0;
   for(unsigned i=0;i<k;i++)crc=crc32_update(crc,b[i]);
   off+=k;n-=k;
   if(get_snes_reset())return 0;
  }
  if(crc32_finalize(crc)!=i1_ranges[j].crc)return 0;
 }
 return I1_RANGE_COUNT>0 && !get_snes_reset();
#else
 return 0;
#endif
}
int i1_owner_can_publish(void){i1_owner_disarm();if(!verify())return 0;armed_generation=generation;armed=1;return 1;}
int i1_owner_acquire(uint32_t *epoch,uint32_t *token){
 if(!armed||armed_generation!=generation||!verify()||!i1_sd_quiesce()||get_snes_reset()){i1_owner_disarm();return 0;}
 i1_owner_disarm();*epoch=generation;*token=generation;return 1;
}
