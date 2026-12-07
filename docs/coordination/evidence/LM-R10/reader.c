/* Host-only cooperative v1 validation; no malloc. */
#include <stdint.h>
#include <stddef.h>
#include <string.h>
typedef enum { BUSY, DONE, BAD, UNSUPPORTED, IO, LIMIT, CANCELLED, STALE } result;
typedef size_t (*read_fn)(void *,uint32_t,void *,size_t);
typedef struct {read_fn read;void *ctx;uint32_t size,base,used;uint8_t buf[512];int valid;uint64_t reads,bytes;} cache;
typedef struct {cache *c;uint32_t epoch,n,records,strings,pos,i,last,off[8],cp,min;unsigned phase,j,k,idx;uint8_t raw[48],prev;int grouped,valid;result state;uint64_t steps,ceiling;} reader;
static uint16_t u16(const uint8_t *b){return (uint16_t)(b[0]|(uint16_t)b[1]<<8);}
static uint32_t u32(const uint8_t *b){return (uint32_t)b[0]|(uint32_t)b[1]<<8|(uint32_t)b[2]<<16|(uint32_t)b[3]<<24;}
/* A miss consumes one IO credit; a hit consumes no IO credit. */
static result byte(cache *c,uint32_t p,uint8_t *b,unsigned *io){
 if(p>=c->size)return BAD;
 if(!c->valid||p<c->base||p-c->base>=c->used){
  uint32_t base=p&~UINT32_C(511),n=c->size-base;if(n>512)n=512;
  if(!*io)return BUSY;
  --*io;c->valid=0;c->reads++;c->bytes+=n;
  if(c->read(c->ctx,base,c->buf,n)!=n)return IO;
  c->base=base;c->used=n;c->valid=1;
 }*b=c->buf[p-c->base];return DONE;
}
static void begin(reader *r,cache *c,uint32_t epoch,uint64_t ceiling){
 memset(r,0,sizeof *r);r->c=c;r->epoch=epoch;r->ceiling=ceiling;r->grouped=1;r->state=BUSY;c->valid=0;
}
static result fail(reader *r,result s){r->valid=0;r->state=s;r->c->valid=0;return s;}
static result utf(reader *r,uint8_t b){
 if(r->k){if((b&192)!=128)return BAD;r->cp=(r->cp<<6)|(b&63);if(--r->k==0&&(r->cp<r->min||r->cp>0x10ffff||(r->cp>=0xd800&&r->cp<=0xdfff)))return BAD;return DONE;}
 if(b<128)return DONE;
 if(b>=194&&b<=223){r->k=1;r->cp=b&31;r->min=128;}
 else if(b>=224&&b<=239){r->k=2;r->cp=b&15;r->min=2048;}
 else if(b>=240&&b<=244){r->k=3;r->cp=b&7;r->min=65536;}else return BAD;
 return DONE;
}
/* One step consumes <=cpu successful byte/state transitions, <=io cache misses.
 * Callback must itself be bounded by platform; this is not a timing guarantee. */
static result tick(reader *r,uint32_t epoch,unsigned cpu,unsigned io,int cancel){
 if(cancel)return fail(r,CANCELLED);
 if(epoch!=r->epoch)return fail(r,STALE);
 if(r->state!=BUSY)return r->state;
 while(cpu--){
  uint8_t b;result z;uint32_t p=0;
  if(r->phase==2&&r->i==r->n){r->valid=1;r->state=DONE;return DONE;}
  if(r->steps>=r->ceiling)return fail(r,LIMIT);
  switch(r->phase){
   case 0: p=r->idx;break;
   case 1: p=r->pos;break;
   case 2: if(r->i==r->n){r->valid=1;r->state=DONE;return DONE;}p=r->records+r->i*48u+r->idx;break;
   case 3: p=r->strings+r->off[r->j]-(r->off[r->j]!=0);break;
   case 4: p=r->strings+r->off[r->j];break;
   default:return fail(r,BAD);
  }
  z=byte(r->c,p,&b,&io);if(z==BUSY)return BUSY;if(z!=DONE)return fail(r,z);r->steps++;
  switch(r->phase){
   case 0:
    r->raw[r->idx++]=b;if(r->idx==32){
     uint8_t *h=r->raw;if(memcmp(h,"S2LIBIDX",8))return fail(r,BAD);
     if(u16(h+8)!=1||u16(h+10)!=32||u16(h+12)!=48||u16(h+14))return fail(r,UNSUPPORTED);
     r->n=u32(h+16);r->records=u32(h+20);r->strings=u32(h+24);
     if(u32(h+28)!=r->c->size||r->records<32||r->strings<r->records||r->strings>=r->c->size||r->n>(r->strings-r->records)/48u)return fail(r,BAD);
     r->phase=1;r->pos=r->strings;
    }break;
   case 1:
    if(r->pos==r->strings&&b)return fail(r,BAD);
    if(utf(r,b)!=DONE)return fail(r,BAD);
    r->pos++;if(r->pos==r->c->size){if(b||r->k)return fail(r,BAD);r->phase=2;r->idx=0;}break;
   case 2:
    r->raw[r->idx++]=b;if(r->idx==48){unsigned j;uint32_t g=u32(r->raw+32);
     if(r->raw[39]>2||(r->raw[39]==1&&r->raw[38]==255)||(r->raw[39]==2&&r->raw[38]!=255))return fail(r,BAD);
     if(r->raw[40]&254)return fail(r,UNSUPPORTED);
     if(r->i&&g<r->last)r->grouped=0;
     r->last=g;
     for(j=0;j<8;j++){r->off[j]=u32(r->raw+4*j);if(r->off[j]>=r->c->size-r->strings)return fail(r,BAD);}
     r->j=0;r->phase=3;
    }break;
   case 3:
    if(b)return fail(r,BAD);
    if(r->j==1)r->phase=4;else if(++r->j==8){r->phase=2;r->idx=0;r->i++;}
    break;
   case 4:
    if(!b)return fail(r,BAD);
    if(++r->j==8){r->phase=2;r->idx=0;r->i++;}else r->phase=3;
    break;
  }
 }
 return BUSY;
}
/* Whole string table already validated; boundary previous NUL proves start.
 * No repeated UTF8 scan per string reference. Snapshot must be immutable. */
