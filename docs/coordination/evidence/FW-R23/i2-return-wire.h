/* Exact candidate return envelope; standalone core for integration into i1_wire.c.
 * The caller must supply actual consumed CLOSE, checked f_close and drain results.
 * No reset or reload is performed by this core. */
#ifndef I2_RETURN_WIRE_H
#define I2_RETURN_WIRE_H
#include <stdint.h>
#include <string.h>
typedef struct {uint32_t token,nonce,context,ticket,epoch;} i2_identity;
typedef struct {
 i2_identity id; uint32_t since; uint8_t seq,phase,used,record[24];
} i2_return_wire;
enum {I2_READY=1,I2_UPLOAD,I2_ACKED,I2_COMMITTED,I2_FAILED};
static inline uint32_t i2_rd(const uint8_t *p){
 return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
static inline void i2_wr(uint8_t *p,uint32_t v){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(v>>(8*i));}
static inline int i2_lock(i2_return_wire *s){s->phase=I2_FAILED;return 0;}
static inline int i2_start(i2_return_wire *s,i2_identity id,uint8_t seq,uint32_t now,int negotiated,int closed,int drained){
 memset(s,0,sizeof *s);
 if(!negotiated||!closed||!drained||!id.token||!id.nonce||!id.context||!id.ticket||!id.epoch)return i2_lock(s);
 s->id=id;s->seq=seq;s->since=now;s->phase=I2_READY;return 1;
}
static inline int i2_expired(i2_return_wire *s,uint32_t now){
 if((s->phase==I2_UPLOAD||s->phase==I2_ACKED)&&(uint32_t)(now-s->since)>=500u){i2_lock(s);return 1;}return 0;
}
/* 0 terminal refusal, 1 reply, 2 one-way COMMIT (no reply). */
static inline int i2_return_exchange(i2_return_wire *s,const uint8_t in[12],uint8_t out[12],uint32_t now,int drained,int reset){
 unsigned op=in[0],off=(unsigned)in[2]|(unsigned)in[3]<<8;
 if(reset||!drained||i2_expired(s,now)||in[1]!=s->seq)return i2_lock(s);
 if(op!=0x1c&&(i2_rd(in+4)!=s->id.token||i2_rd(in+8)!=s->id.ticket))return i2_lock(s);
 if(op==0x1b&&s->phase==I2_READY&&!off){s->phase=I2_UPLOAD;s->used=0;}
 else if(op==0x1c&&s->phase==I2_UPLOAD&&off==s->used&&off<24){memcpy(s->record+off,in+4,8);s->used+=8;}
 else if(op==0x1d&&s->phase==I2_UPLOAD&&off==24&&s->used==24){
  const uint8_t *p=s->record;
  if(i2_rd(p)!=s->id.token||i2_rd(p+4)!=s->id.nonce||i2_rd(p+8)!=s->id.context||
     i2_rd(p+12)!=s->id.ticket||i2_rd(p+16)!=s->id.epoch||i2_rd(p+20))return i2_lock(s);
  s->phase=I2_ACKED;
 }else if(op==0x1e&&s->phase==I2_ACKED&&!off){s->phase=I2_COMMITTED;return 2;}
 else return i2_lock(s);
 memset(out,0,12);out[0]=0xa5;memcpy(out+1,in+1,3);
 if(op==0x1b)memcpy(out+4,in+4,8);
 if(op==0x1d){memcpy(out+4,"RTA1",4);i2_wr(out+8,s->id.epoch);}
 s->seq++;s->since=now;return 1;
}
#endif
