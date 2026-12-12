/* FW-R11 bounded codec core, UI-R09/C09. Not production firmware. */
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
enum {HELLO=0x10,BEGIN=0x11,WRITE=0x12,COMMIT=0x13,BEGIN_READ=0x14,READ=0x15,END=0x16,ABORT=0x17,POLL=0x18,FENCE=0x19,OK=0xa5,ERR=0x5a};
enum {IDLE=1,BUSY=2,DONE=3,BAD=5,STALE=7,CANCELLED=8, PAGE=1,PATH=2,CONTROL=3, QSIZE=48,HSIZE=64,MAX=1434};
typedef struct {uint8_t op,limit,sort,kind,q[13];uint32_t token,ticket,context,cursor,key,nonce;} Query;
typedef struct {bool valid;Query q;uint32_t id;} Context;
typedef struct {uint32_t epoch,token,nonce,last,source,context_id;uint8_t seq,state;bool live,writing,reading,outstanding,consumed,closing,aborted;size_t w,r,total;uint8_t req[48],header[64];Query q;Context ctx[2];uint32_t members[10],stage_ticket,stage_context,stage_epoch,stage_ordinal;bool stage,stage_consumed;uint8_t *backing;size_t capacity;} Session;
static uint32_t rd(const uint8_t *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static unsigned rd16(const uint8_t *p){return (unsigned)p[0]|(unsigned)p[1]<<8;}
static void wr(uint8_t *p,uint32_t x){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(x>>(8*i));}
static void wr16(uint8_t *p,unsigned x){p[0]=(uint8_t)x;p[1]=(uint8_t)(x>>8);}
static bool zero(const uint8_t *p,size_t n){for(size_t i=0;i<n;i++)if(p[i])return false;return true;}
static bool query(const uint8_t *p){size_t i=0;while(i<13&&p[i]){if(p[i]<32||p[i]>126)return false;i++;}return i<13&&zero(p+i,13-i);}
static bool decode(const uint8_t *b,size_t n,Query *q){
 if(n!=48||!query(b+28)||!zero(b+41,7))return false;
 *q=(Query){.op=b[0],.limit=b[1],.sort=b[2],.kind=b[3],.token=rd(b+4),.ticket=rd(b+8),.context=rd(b+12),.cursor=rd(b+16),.key=rd(b+20),.nonce=rd(b+24)};
 memcpy(q->q,b+28,13);
 if(!q->token||!q->ticket||!q->nonce||q->sort||q->cursor==UINT32_MAX||q->op<1||q->op>5)return false;
 if(q->op<=2){if(!q->limit||q->limit>10||(!q->context&&q->cursor))return false;return q->op==1?(!q->kind&&!q->key):((q->kind==1&&q->key)||q->kind==2);}
 if(q->op==3)return q->context&&q->kind==3&&!q->cursor&&!q->limit;
 return !q->limit&&!q->cursor&&!q->kind&&!q->key;
}
static bool same_context(const Context *c,const Query *q){return c->valid&&c->id==q->context&&c->q.op==q->op&&c->q.kind==q->kind&&c->q.key==q->key&&c->q.limit==q->limit&&c->q.sort==q->sort&&!memcmp(c->q.q,q->q,13);}
static bool path_ok(const uint8_t *p,size_t n){
 if(n!=256||p[0]!='/'||!p[1])return false;
 size_t start=1;unsigned depth=0;
 for(size_t i=1;i<n;i++){unsigned c=p[i];if(!c||c=='/'){
  size_t len=i-start;if(!len||p[i-1]=='.'||p[i-1]==' '||++depth>25)return false;
  if(depth==1&&len==7){bool same=true;const char *name="sd2snes";for(size_t j=0;j<len;j++){unsigned x=p[start+j];if(x>=65&&x<=90)x+=32;if(x!=(unsigned char)name[j])same=false;}if(same)return false;}
  if(!c)return zero(p+i+1,n-i-1);
  start=i+1;
 }else if(c<32||c==127||c==0x81||c==0x8d||c==0x8f||c==0x90||c==0x9d||strchr("\\:*?\"<>|",(int)c))return false;}
 return false;
}
static bool string_ok(const uint8_t *p,size_t n){const uint8_t *z=memchr(p,0,n);return z&&zero(z,(size_t)(p+n-z));}
static bool rows_ok(const uint8_t *p,unsigned count,unsigned view){
 for(unsigned i=0;i<count;i++){const uint8_t *a=p+i*137;uint32_t ord=rd(a+128),key=rd(a+132);unsigned kind=a[136];
 if(!a[0]||!string_ok(a,48)||!string_ok(a+48,80))return false;
 if(view==1? !((kind==1&&key)||(kind==2&&key==ord)) : !(kind==3&&key==ord))return false;
 for(unsigned j=0;j<i;j++){const uint8_t *b=p+j*137;if(rd(b+128)==ord||(b[136]==kind&&rd(b+132)==key))return false;}
 }return true;
}
static bool header_ok(const uint8_t *b,size_t n,const Query *q,uint32_t assigned){
 if(n<64||n>MAX||b[0]!='L'||b[1]!='B'||b[2]!=3||b[4]!=q->op||rd(b+8)!=q->token||rd(b+12)!=q->nonce||rd(b+16)!=q->ticket||rd(b+20)!=assigned||rd(b+24)!=q->cursor||rd(b+28)!=q->key||b[44]!=q->kind||b[45]!=q->limit||b[46]!=q->sort||memcmp(b+48,q->q,13)||!zero(b+61,3))return false;
 unsigned count=b[5],flags=b[6],type=b[47],state=b[3];uint32_t next=rd(b+32),prev=rd(b+36),total=rd(b+40);
 if(state==DONE&&q->op<=2)return type==PAGE&&assigned&&count<=q->limit&&count<=10&&!(flags&~5u)&&((next!=UINT32_MAX)==!!(flags&1))&&((prev!=UINT32_MAX)==!!(flags&4))&&(count||!flags)&&(total==UINT32_MAX||total>=count)&&n==64+137u*count&&rows_ok(b+64,count,q->op);
 if(state==DONE&&q->op==3)return type==PATH&&assigned&&count==0&&flags==2&&next==UINT32_MAX&&prev==UINT32_MAX&&total==0&&n==320&&path_ok(b+64,256);
 return type==CONTROL&&!count&&!flags&&next==UINT32_MAX&&prev==UINT32_MAX&&n==64&&(state==BAD||state==STALE||state==CANCELLED||state==4||state==6||state==9||state==11||(state==DONE&&q->op>=4));
}
static bool complete(Session *s,uint32_t epoch,uint32_t ticket,const uint8_t *b,size_t n){
 if(!s->live||s->aborted||s->state!=BUSY||s->epoch!=epoch||s->source!=ticket||!header_ok(b,n,&s->q,s->q.context))return false;
 if(!s->backing||n-64>s->capacity)return false;
 memcpy(s->header,b,64);memcpy(s->backing,b+64,n-64);s->total=n;s->state=b[3];
 if(s->q.op==2&&s->state==DONE)for(unsigned j=0;j<b[5];j++)s->members[j]=rd(b+64+j*137+128);
 if(s->q.op==3&&s->state==DONE){s->stage=true;s->stage_consumed=false;s->stage_ticket=ticket;s->stage_context=s->q.context;s->stage_epoch=epoch;s->stage_ordinal=s->q.key;}
 return true;
}
static void envelope(uint8_t *o,const uint8_t *i,bool ok){memset(o,0,12);o[0]=ok?OK:ERR;memcpy(o+1,i+1,3);}
static bool accepted(const uint8_t *i,const uint8_t *o){return o[0]==OK&&memcmp(i+1,o+1,3)==0;}
static bool pair(const Session *s,const uint8_t *i){return rd(i+4)==s->token&&rd(i+8)==s->source&&s->source!=0;}
/* Caller supplies positive firmware compatibility and native gate; no physical proof. */
static bool exchange(Session *s,const uint8_t *i,size_t n,uint8_t *o,size_t out,uint32_t epoch,uint32_t newtoken,bool compatible){
 if(n!=12||out!=12)return false;
 /* Invalid requests leave the previous outstanding reply untouched. */unsigned op=i[0],off=rd16(i+2);
 if(op==HELLO){
  if(!compatible||s->live||s->outstanding||s->stage||!epoch||epoch<s->epoch||!newtoken||newtoken<=s->token||i[1]||off||!rd(i+4)||memcmp(i+8,"LBR1",4))return false;
  uint8_t *backing=s->backing;size_t capacity=s->capacity;
  *s=(Session){.backing=backing,.capacity=capacity,.epoch=epoch,.token=newtoken,.nonce=rd(i+4),.seq=1,.live=true,.state=IDLE,.outstanding=true};envelope(o,i,true);wr(o+4,s->nonce);wr(o+8,s->token);return true;
 }
 if(!s->live||epoch!=s->epoch||i[1]!=s->seq||op<BEGIN||op>FENCE)return false;
 /* A new valid command is proof previous reply consumed under cooperative UI. */
 switch(op){
 case BEGIN: if((s->total&&!s->consumed)||s->writing||s->reading||s->state==BUSY||s->closing||s->aborted||off||rd(i+4)!=s->token||rd16(i+8)!=48||i[10]!=1||i[11])return false;s->writing=true;s->w=0;memset(s->req,0,48);break;
 case WRITE: if(!s->writing||off!=s->w||s->w>=48)return false;memcpy(s->req+s->w,i+4,8);s->w+=8;break;
 case COMMIT:{Query q;if(!s->writing||off!=48||s->w!=48||!decode(s->req,48,&q)||q.token!=s->token||q.nonce!=s->nonce||q.ticket<=s->last||rd(i+4)!=q.token||rd(i+8)!=q.ticket)return false;
  if(q.op==3||q.op==4)return false;
  if(q.op<=2){if(q.op==2&&!q.context){if(!s->consumed||s->q.op!=1||s->state!=DONE||s->header[47]!=PAGE)return false;bool found=false;for(unsigned j=0;j<s->header[5];j++){const uint8_t *row=s->backing+j*137;if(row[136]==q.kind&&rd(row+132)==q.key)found=true;}if(!found)return false;}unsigned k=q.op-1;if(q.context){if(!same_context(&s->ctx[k],&q))return false;}else{if(s->context_id==UINT32_MAX)return false;q.context=++s->context_id;s->ctx[k]=(Context){.valid=true,.q=q,.id=q.context};if(k==0)s->ctx[1].valid=false;}}
  else if(q.op==3){if(!s->consumed||s->q.op!=2||s->state!=DONE||s->header[47]!=PAGE||q.context!=s->q.context||memcmp(q.q,s->q.q,13))return false;bool found=false;for(unsigned j=0;j<s->header[5];j++)if(s->members[j]==q.key)found=true;if(!found)return false;}
  else if(q.op==4)return false; /* BUSY cancellation uses ABORT */
  else if(!s->consumed||q.context!=s->q.context||memcmp(q.q,s->q.q,13)|| (s->stage&&(s->q.op!=3||s->state!=DONE||s->stage_ticket!=s->source||s->stage_context!=q.context||s->stage_epoch!=epoch)))return false;
  if(q.op!=5){s->stage=false;s->stage_consumed=false;}
  s->q=q;s->last=q.ticket;s->source=q.ticket;s->writing=false;s->consumed=false;s->state=BUSY;s->total=0;break;}
 case POLL: if(off||!pair(s,i)||s->writing||s->reading)return false;break;
 case BEGIN_READ: if(off||!pair(s,i)||s->writing||s->reading||s->consumed||s->state==BUSY||!s->total)return false;s->reading=true;s->r=0;break;
 case READ: if(!s->reading||!pair(s,i)||off!=s->r||s->r>=s->total)return false;break;
 case END: if(!s->reading||!pair(s,i)||off!=s->total||s->r!=s->total)return false;s->reading=false;s->consumed=true;if(s->q.op==5){s->closing=true;if(s->state!=DONE)s->stage=false;}break;
 case ABORT: if(s->closing||s->aborted||off||rd(i+4)!=s->token||rd(i+8)!=s->source)return false;s->writing=false;s->reading=false;s->consumed=false;s->aborted=true;s->stage=false;s->state=CANCELLED;s->total=0;break;
 case FENCE: if(off||rd(i+4)!=s->token||rd(i+8)!=s->source||s->writing||s->reading||(!s->closing&&!s->aborted))return false;s->outstanding=false;s->live=false;/* one-way, no reply publication in hardware */return true;
 default:return false;
 }
 envelope(o,i,true);
 if(op==BEGIN||op==END||op==ABORT)memcpy(o+4,i+4,8);
 if(op==COMMIT||op==POLL){wr(o+4,s->source);o[8]=s->state;}
 if(op==BEGIN_READ){wr16(o+4,(unsigned)s->total);o[6]=s->header[47];wr(o+8,s->source);}
 if(op==READ){size_t k=s->total-s->r;if(k>8)k=8;for(size_t j=0;j<k;j++){size_t pos=s->r+j;o[4+j]=pos<64?s->header[pos]:s->backing[pos-64];}s->r+=k;}
 s->seq++;s->outstanding=true;return true;
}

/* I1 backend contract: synchronous bounded step, no writes to SD.
 * completion buffer is separate from backing; caller owns both.
 * backend returns 0 pending, 1 terminal, -1 failure. */
typedef int (*i1_step)(void *ctx,const Query *q,uint8_t *result,size_t cap,size_t *length);
typedef void (*i1_stop)(void *ctx);
typedef struct {Session wire;void *ctx;i1_step step;i1_stop stop;uint8_t *result;size_t cap;bool stopped;} I1;
static void i1_shutdown(I1 *a){if(!a->stopped){a->stop(a->ctx);a->stopped=true;}}
static bool i1_pump(I1 *a){
 if(a->stopped||a->wire.state!=BUSY)return true;
 size_t n=0;int rc=a->step(a->ctx,&a->wire.q,a->result,a->cap,&n);
 if(rc==0)return true;
 if(rc!=1||n>a->cap||!complete(&a->wire,a->wire.epoch,a->wire.source,a->result,n)){i1_shutdown(a);return false;}
 return true;
}
static int i1_exchange(I1 *a,const uint8_t in[12],uint8_t out[12],uint32_t epoch,uint32_t token){
 if(a->stopped && in[0]!=FENCE)return 0;
 if(!exchange(&a->wire,in,12,out,12,epoch,token,true)){i1_shutdown(a);return 0;}
 if(in[0]==ABORT||in[0]==FENCE)i1_shutdown(a);
 return in[0]==FENCE?2:1;
}
