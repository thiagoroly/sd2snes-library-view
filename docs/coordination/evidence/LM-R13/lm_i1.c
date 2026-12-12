#include "lm_i1.h"
#include "../LM-R12/adapter.c"
static adapter instance;
static uint8_t backing[1434];
static lm_stat stat_cb;
static void *stat_ctx;
static unsigned admitted,terminal;
static availability bridge_stat(void *ctx,const uint8_t *path){
 enum lm_availability z;(void)ctx;z=stat_cb(stat_ctx,path);
 return z==LM_PRESENT?PRESENT:z==LM_MISSING?MISSING:STAT_IO;
}
void lm_i1_stop(void){
 admitted=terminal=0;instance.active=instance.ready=0;instance.len=0;
 instance.r.valid=instance.c.valid=0;instance.nc=0;
 instance.c.read=NULL;instance.available=NULL;instance.now=NULL;
 stat_cb=NULL;stat_ctx=NULL;memset(backing,0,sizeof backing);
}
int lm_i1_init(lm_read read,void*fc,uint32_t size,lm_stat stat,void*sc,lm_clock clock,void*cc,uint32_t epoch,uint32_t token,uint32_t nonce){
 if(admitted||!stat)return LM_LOCK;
 stat_cb=stat;stat_ctx=sc;
 if(!init_i1(&instance,read,fc,size,bridge_stat,NULL,clock,cc,epoch,token,nonce,backing,sizeof backing)){lm_i1_stop();return LM_LOCK;}
 admitted=1;terminal=0;return LM_PENDING;
}
static int publish(result z){
 if(z==BUSY)return LM_PENDING;
 if(!reply_i1(&instance)){lm_i1_stop();return LM_LOCK;}
 terminal=1;return LM_TERMINAL;
}
int lm_i1_start(const uint8_t raw[48],uint32_t assigned,uint32_t epoch){
 result z;uint32_t previous=instance.last;
 if(!admitted||!raw||epoch!=instance.epoch||instance.active){lm_i1_stop();return LM_LOCK;}
 if(u32(raw+8)<=previous){lm_i1_stop();return LM_LOCK;}
 terminal=0;
 z=submit_i1(&instance,raw,assigned);
 if(z!=BUSY&&(instance.last!=u32(raw+8)||!instance.len||instance.source!=u32(raw+8))){lm_i1_stop();return LM_LOCK;}
 return publish(z);
}
int lm_i1_step(uint32_t epoch,unsigned cpu,unsigned io){
 if(!admitted||epoch!=instance.epoch){lm_i1_stop();return LM_LOCK;}
 if(terminal)return LM_TERMINAL;
 if(!instance.active){lm_i1_stop();return LM_LOCK;}
 return publish(tick_i1(&instance,epoch,cpu,io,0));
}
const uint8_t *lm_i1_output(size_t *length){
 if(!length)return NULL;
 *length=0;if(!admitted||!terminal)return NULL;
 *length=reply_i1(&instance);return *length?backing:NULL;
}
size_t lm_i1_storage_bytes(void){return sizeof instance+sizeof backing+sizeof stat_cb+sizeof stat_ctx+sizeof admitted+sizeof terminal;}
