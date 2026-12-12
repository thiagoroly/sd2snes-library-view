/* I1 experimental only. Native startup remains authoritative. */
#include "config.h"
#ifndef CONFIG_MK3_STM32
#error I1 STM32 only
#endif
#include "snes.h"
#include "memory.h"
#include "fpga_spi.h"
#include "module.h"
#include "radio.h"
#include "msu1.h"
#include "gameinfo.h"
#include "usbinterface.h"
#include "timer.h"
#include "i1_backend.h"
#include "i1_owner.h"
extern int sd_offload,ff_sd_offload;
volatile uint8_t i1_offline;
static int quiet(void){
 return !get_snes_reset() && !module_live() && !radio_active() &&
 !menu_music_active() && !menu_music_locked() && !menu_sfx_active() &&
 !gameinfo_crc_on && !sd_offload && !ff_sd_offload && !usbint_cmd_pending() &&
 (current_features & (FEAT_CMD_UNLOCK|FEAT_2100_LIMIT_NONE)) ==
 (FEAT_CMD_UNLOCK|FEAT_2100_LIMIT_NONE);
}
static void terminal(void) __attribute__((noreturn));
static void terminal(void){i1_owner_disarm();i1_wire_stop();for(;;)sleep_ms(1);}
void library_i1_enter(void){
 uint8_t req[12],reply[12];uint32_t epoch=0,token=0;
 i1_wire_init();
 /* Owner must prove immutable executable ranges, fresh SI2 admission,
    native mapper lifetime, offline ingress and drained SD/DAC/IRQ.
    No fallback to native dispatcher after attempting admission. */
 if(!quiet()||!i1_owner_acquire(&epoch,&token)||!epoch||!token||!quiet())terminal();
 i1_offline=1;
 for(;;){
  if(get_snes_reset())terminal();
  uint8_t cmd=snes_get_mcu_cmd();
  if(!cmd){if(get_snes_reset()||!i1_wire_pump()||get_snes_reset())terminal();sleep_ms(1);continue;}
  if(cmd!=0x5b)terminal();
  snescmd_readblock(req,SNESCMD_MCU_PARAM,12);
  if(get_snes_reset()||snes_get_mcu_cmd()!=0x5b)terminal();
  if(get_snes_reset())terminal();
  int z=i1_wire_exchange(req,reply,epoch,token);
  if(get_snes_reset()||!z)terminal();
  if(z==2){snes_set_mcu_cmd(0);terminal();}
  snescmd_writeblock(reply+1,SNESCMD_MCU_PARAM+1,11);
  if(get_snes_reset())terminal();
  snescmd_writebyte(reply[0],SNESCMD_MCU_PARAM);
  snes_set_mcu_cmd(0);
  if(get_snes_reset())terminal();
  snes_set_snes_cmd(MCU_CMD_RDY);
  if(get_snes_reset()||!i1_wire_pump()||get_snes_reset())terminal();
 }
}
