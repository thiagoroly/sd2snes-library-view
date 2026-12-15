static int restored;
int failclose(void){return mode==31 && sealed;}
void snes_reset(int x){reset=x && mode!=32;if(!x&&mode==37)mem[CMD]=10;if(!x&&mode==35)mem[ACK]=85;}
#define SNES_RELEASE_RESET_DELAY_US 2
#define delay_us(us) do{if(mode==38)reset=1;}while(0)
#define SNES_RESET_PULSELEN_MS 20
#define SRAM_SCRATCHPAD 0xffff00
#define SRAM_OVL_STATUS_ADDR 0xff07ea
#define SRAM_PAD1_ID_ADDR 0xff07fe
#define SRAM_CMD_ADDR 0xff1000
#define SNESCMD_SFX_MAILBOX 0x2be0
#define SNESCMD_MENU_HANDOFF 0x2be1
#define SNESCMD_BOOT_INTRO 0x2be2
#define SNESCMD_BOOT_CLIP 0x2be3
#define SNESCMD_MCU_CMD CMD
#define SNESCMD_SNES_CMD ACK
static uint8_t snescmd_readbyte(uint16_t a){return mem[a];}
static void set_rom_mask(uint32_t m){assert(m==0x3fffff);}
static void set_mapper(int m){assert(m==7&&reset);i1_owner_mapper_change();}
static void fpga_write_cheat(int i,int v){}
static void dac_pause(void){}
static void dac_reset(int v){}
static void sram_memset(uint32_t a,int n,int v){memset(mem+a,v,n);}
static void i1_boot_refuse(const char *s){reset=1;restored=0;for(;;)yield();}
#define delay_ms(n) (ticks+=(n))
#include "real.inc"
#define i2_restore restore_body
#include "i2_restore.inc"
#undef i2_restore
#undef delay_ms
int i2_restore(void){return restored=restore_body();}
void expire(void){ticks+=500;}
void reset_now(void){reset=1;}
void late(void){sd_offload=1;}
void resume_native(void){
 assert(restored&&!reset&&fence&&!sealed&&!mem[CMD]&&mem[ACK]==85);
 fence=restored=hello=frames=ready=0;
}
void *view(void){return mem;}
/* Mutate only wire inputs in the refusal test. */
#include "i1_backend.h"
int abort_then_return(uint32_t epoch,uint32_t token,uint8_t seq){
 uint8_t in[12]={0x17,seq},out[12];
 memcpy(in+4,&token,4);
 if(i1_wire_exchange(in,out,epoch,token)!=1||out[0]!=0xa5)return 0;
 in[0]=0x1b;in[1]++;in[8]=1;
 return i1_wire_exchange(in,out,epoch,token)==0;
}
