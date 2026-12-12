/* UI-R17 dynamic BRAM8 client reference, C99, no allocation or hardware assumptions.
 * io callback must enforce exclusive owner, CMD0/RDY55, bounded wait, marker last.
 * FENCE callback must emit only and never read; result is local emission, not receipt.
 * This is host reference, not 65816 native entry. */
#include <stdint.h>
#include <stddef.h>
#include <string.h>
typedef int (*ui_io)(void *,const uint8_t[12],uint8_t[12],int);
typedef struct { ui_io io; void *ctx; uint32_t nonce,token,ticket,context,crc;
 uint16_t sent,replies,bytes,size; uint8_t seq,count,state,more,locked,terminal;
 uint8_t req[12],rep[12],q[48],page[1434]; } ui;
static uint32_t u32(const uint8_t *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static void w32(uint8_t *p,uint32_t v){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(v>>(8*i));}
static int zeros(const uint8_t*p,size_t n){while(n--)if(*p++)return 0;return 1;}
static uint32_t crc32_ui(const uint8_t*p,size_t n){uint32_t c=~0u;while(n--){c^=*p++;for(unsigned j=0;j<8;j++)c=(c>>1)^((c&1)?0xedb88320u:0);}return ~c;}
static int fail(ui*s){s->locked=1;s->count=0;return 0;}
static int field(const uint8_t*p,size_t n,int nonempty){
 if(nonempty&&!p[0])return 0;
 for(size_t i=0;i<n;i++){unsigned c=p[i];if(!c)return zeros(p+i,n-i);
 if(c<32||c==127||(c>=128&&c<160&&(c==129||c==141||c==143||c==144||c==157)))return 0;}
 return 0;
}
static int validate(ui*s,int close){
 const uint8_t*b=s->page;size_t n=s->size;
 if(n<64||n>1434||b[0]!=76||b[1]!=66||b[2]!=3||b[4]!=(close?5:1)||u32(b+8)!=s->token||u32(b+12)!=s->nonce||u32(b+16)!=s->ticket||!zeros(b+24,8)||b[44]||b[45]!=(close?0:10)||b[46]||!zeros(b+48,16))return 0;
 uint32_t ctx=u32(b+20),next=u32(b+32),prev=u32(b+36),total=u32(b+40);unsigned count=b[5];
 if(!ctx||(close&&ctx!=s->context)||prev!=UINT32_MAX||b[3]!=s->state)return 0;
 if(b[3]!=3){
  if(close||!(b[3]==4||b[3]==5||b[3]==6||b[3]==7||b[3]==8||b[3]==9||b[3]==11)||n!=64||b[47]!=3||count||b[6]||next!=UINT32_MAX||total)return 0;
  s->context=ctx;s->count=0;return 2;
 }
 if(close)return n==64&&b[47]==3&&!count&&!b[6]&&!b[7]&&next==UINT32_MAX&&!total;
 if(b[47]!=1||count>10||n!=64+137*count||b[7]||(b[6]&~1u)||((next!=UINT32_MAX)!=!!b[6])||(b[6]&&count!=10))return 0;
 if(total!=UINT32_MAX&&(total<count||((total>count)!=!!b[6])))return 0;
 for(unsigned i=0;i<count;i++){const uint8_t*r=b+64+137*i;uint32_t ord=u32(r+128),key=u32(r+132);unsigned k=r[136];
 if(!field(r,48,1)||!field(r+48,80,0)||!((k==1&&key)||(k==2&&key==ord)))return 0;
 for(unsigned j=0;j<i;j++){const uint8_t*t=b+64+137*j;if(u32(t+128)==ord||(t[136]==k&&u32(t+132)==key))return 0;}}
 s->context=ctx;s->count=(uint8_t)count;s->more=b[6];return 1;
}
static int x(ui*s,unsigned op,unsigned off,const uint8_t*p,int fence){
 if(s->locked||s->terminal)return 0;
 s->req[0]=(uint8_t)op;s->req[1]=s->seq;s->req[2]=(uint8_t)off;s->req[3]=(uint8_t)(off>>8);memcpy(s->req+4,p,8);
 s->sent++;if(fence){s->terminal=1;return s->io(s->ctx,s->req,0,1)==1;}
 if(s->io(s->ctx,s->req,s->rep,0)!=1||s->rep[0]!=0xa5||memcmp(s->req+1,s->rep+1,3))return fail(s);
 s->seq++;s->replies++;return 1;
}
static void pair(ui*s,uint8_t p[8]){w32(p,s->token);w32(p+4,s->ticket);}
static int hello(ui*s){uint8_t p[8];w32(p,s->nonce);memcpy(p+4,"LBR1",4);if(!s->nonce||!x(s,16,0,p,0)||u32(s->rep+4)!=s->nonce||!(s->token=u32(s->rep+8)))return fail(s);return 1;}
static int job(ui*s,int close){
 uint8_t p[8],state,type;unsigned off,sz,k;
 if(s->locked||s->terminal||s->ticket==UINT32_MAX)return 0;
 s->ticket++;memset(s->q,0,48);s->q[0]=close?5:1;s->q[1]=close?0:10;w32(s->q+4,s->token);w32(s->q+8,s->ticket);w32(s->q+12,close?s->context:0);w32(s->q+24,s->nonce);
 w32(p,s->token);p[4]=48;p[5]=0;p[6]=1;p[7]=0;
 if(!x(s,17,0,p,0)||memcmp(s->rep+4,p,8))return fail(s);
 for(off=0;off<48;off+=8)if(!x(s,18,off,s->q+off,0)||!zeros(s->rep+4,8))return fail(s);
 pair(s,p);if(!x(s,19,48,p,0))return fail(s);
 for(unsigned poll=0;;poll++){
 if(u32(s->rep+4)!=s->ticket||!zeros(s->rep+9,3))return fail(s);
 state=s->rep[8];if(state!=2)break;
 if(poll>=4096||!x(s,24,0,p,0))return fail(s);}
 if(!(state==3||state==4||state==5||state==6||state==7||state==8||state==9||state==11))return fail(s);
 s->state=state;
 if(!x(s,20,0,p,0)||s->rep[7]||u32(s->rep+8)!=s->ticket)return fail(s);
 sz=s->rep[4]+256u*s->rep[5];type=s->rep[6];
 if(sz<64||sz>1434||(close||state!=3?(sz!=64||type!=3):(type!=1||(sz-64)%137)))return fail(s);
 s->size=(uint16_t)sz;
 for(off=0;off<sz;off+=k){k=sz-off<8?sz-off:8;if(!x(s,21,off,p,0)||!zeros(s->rep+4+k,8-k))return fail(s);memcpy(s->page+off,s->rep+4,k);s->bytes+=(uint16_t)k;}
 if(s->page[47]!=type)return fail(s);
 int valid=validate(s,close);if(!valid)return fail(s);
 if(!close)s->crc=crc32_ui(s->page,sz);
 if(!x(s,22,sz,p,0)||memcmp(s->rep+4,p,8))return fail(s);
 return valid;
}
static int finish(ui*s){uint8_t p[8];pair(s,p);return x(s,25,0,p,1);}
