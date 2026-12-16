#define fatfs fs
#define DEVICE_NAME "STM32 host"
#define CONFIG_VERSION "3.0.1"
volatile enum diskstates disk_state=DISK_OK;
static uint8_t cid[16];
#define sdn_getcid() cid
#define sdn_gettacc(a,b) ((void)0)
#define sdn_tacc_restart() ((void)0)
#define get_snes_sysclk() (-1)
#define get_cic_state() 0
#define get_cic_statefriendlyname(x) "host"
#define sgb_bios_state() SGB_BIOS_MISSING
#define usbint_server_card_busy() 0
#define sram_hexdump(a,b) ((void)0)
#define sysinfo_open host_ovl_open
#define sysinfo_pass host_ovl_pass
#include "si.inc"
#undef sysinfo_open
#undef sysinfo_pass
#undef fatfs
int sysinfo_open(void){
 assert(!sealed&&ovl_enter(1));
 int result=host_ovl_open();
 ovl_depth--;
 return mode==52?0:result;
}
int sysinfo_pass(int m){
 assert(!sealed&&ovl_enter(1));
 int result=host_ovl_pass(m);if(mode==53)mem[SRAM_SYSINFO_ADDR+3]|=SYSINFO_FLAG_FS_BUSY;
 ovl_depth--;
 return mode==52?0:result;
}
