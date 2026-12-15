#include "snes9x.h"
#include "memmap.h"
#include "libretro.h"
#include <cstring>
static unsigned char *bus;
static int (*command)(unsigned);
static unsigned buttons;
static unsigned terminal,late;
extern "C" unsigned retro_i2_resume(){terminal=0;return late;}
static bool env(unsigned c,void *d){
 if(c==RETRO_ENVIRONMENT_SET_PIXEL_FORMAT||c==RETRO_ENVIRONMENT_SET_SUPPORT_NO_GAME)return true;
 return false;
}
static unsigned short screen[512*512];
static unsigned hash,colors,w,h;
static void video(const void *p,unsigned width,unsigned height,size_t pitch){
 if(!p)return;
 w=width;h=height;hash=2166136261U;colors=0;
 for(unsigned j=0;j<h;j++)for(unsigned i=0;i<w;i++){
  unsigned v=((const unsigned short*)((const char*)p+j*pitch))[i];
  screen[j*w+i]=v;
  colors+=v!=0;hash=(hash^v)*16777619;
 }
}
static void sound(int16_t,int16_t){}
static size_t audio(const int16_t*,size_t n){return n;}
static void poll(){}
static int16_t pad(unsigned port,unsigned dev,unsigned idx,unsigned id){
 return !port&&id<16&&((buttons>>id)&1);
}
extern "C" {
uint8 __real_S9xGetPPU(uint16);
void __real_S9xSetPPU(uint8,uint16);
uint8 __wrap_S9xGetPPU(uint16 a){
 if(bus&&a>=0x2a00&&a<0x3000){late+=terminal;return bus[a];}
 return __real_S9xGetPPU(a);
}
void __wrap_S9xSetPPU(uint8 b,uint16 a){
 if(bus&&a>=0x2a00&&a<0x3000){
  late+=terminal;
  if(a==0x2a00&&b==91&&bus[0x2a04]==30)terminal=1;
  bus[a]=b;
  if(a==0x2a00&&b)command(b);
  return;
 }
 __real_S9xSetPPU(b,a);
}
int retro_i2_start(unsigned char *m,int (*cb)(unsigned)){
 retro_set_environment(env);retro_set_video_refresh(video);
 retro_set_audio_sample(sound);retro_set_audio_sample_batch(audio);
 retro_set_input_poll(poll);retro_set_input_state(pad);
 retro_init();
 struct retro_game_info info={"menu.sfc",m+0xc00000,0x400000,0};
 if(!retro_load_game(&info))return 0;
 bus=m;command=cb;
 for(int i=0;i<4096;i++){
  int bank=i>>4;
  if(bank>=192||((bank&127)<64&&(i&15)>=8)){
   Memory.Map[i]=Memory.WriteMap[i]=bus+((192+(bank&63))<<16);
  }
 }
 retro_reset();
 return 1;
}
unsigned retro_i2_frame(unsigned mask){buttons=mask;retro_run();return Registers.PBPC;}
unsigned char *retro_i2_vram(){return Memory.VRAM;}
unsigned char *retro_i2_ram(){return Memory.RAM;}
unsigned short *retro_i2_screen(){return screen;}
unsigned retro_i2_width(){return w;}
unsigned retro_i2_height(){return h;}
unsigned retro_i2_hash(){return hash;}
unsigned retro_i2_pixels(){return colors;}
}
