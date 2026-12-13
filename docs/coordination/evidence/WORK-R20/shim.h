#ifndef JOINT_SHIM_H
#define JOINT_SHIM_H
#include <stdint.h>
#include <stddef.h>
#include "ff.h"
#include "sysinfo.h"
#define LIBRARY_I1 1
#define CONFIG_MK3_STM32 1
#define SRAM_MENU_ADDR 0xc00000
#define SRAM_SYSINFO_ADDR 0xff1200
#define MCU_CMD_RDY 0x55
#define SNES_CMD_SYSINFO 3
#define SNESCMD_MCU_PARAM 0x2a04
#define FEAT_CMD_UNLOCK 1
#define FEAT_2100_LIMIT_NONE 2
#define MENU_FILENAME "/sd2snes/m3nu.bin"
extern uint32_t current_features;
extern int gameinfo_crc_on;
extern FIL file_handle;
extern FRESULT file_res;
extern uint8_t file_buf[512];
uint8_t snes_get_mcu_cmd(void),get_snes_reset(void);
void snes_set_mcu_cmd(uint8_t),snes_set_snes_cmd(uint8_t),echo_mcu_cmd(void);
void snescmd_readblock(void*,uint16_t,uint16_t);
void snescmd_writeblock(void*,uint16_t,uint16_t);
void snescmd_writebyte(uint8_t,uint16_t);
uint16_t sram_readblock(void*,uint32_t,uint16_t),sram_writeblock(void*,uint32_t,uint16_t);
uint8_t sram_readbyte(uint32_t);
void sram_writebyte(uint8_t,uint32_t);
uint32_t getticks(void);
uint16_t fpga_status(void);
uint8_t fpga_sfx_status(void);
int module_live(void),radio_active(void),menu_music_active(void),menu_music_locked(void),menu_sfx_active(void);
void delay_ms(unsigned),sleep_ms(unsigned),menu_sfx_stop(void),usbint_handler(void),netblk_host_watch(void);
int usbint_cmd_pending(void),usbint_server_busy(void),usbint_server_dat(void);
void file_open(const uint8_t*,BYTE),file_close(void);
int psram_stream(FIL*,uint32_t,uint32_t,void(*)(void));
#endif
