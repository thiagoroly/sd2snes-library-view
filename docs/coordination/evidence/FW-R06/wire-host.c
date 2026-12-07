/* FW-R06 host-only candidate. R05 header is frozen. No hardware calls. */
#include "../FW-R05/library_abi_candidate.h"
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <assert.h>

static uint32_t rd(const uint8_t *b,size_t o){
 return (uint32_t)b[o]|((uint32_t)b[o+1]<<8)|((uint32_t)b[o+2]<<16)|((uint32_t)b[o+3]<<24);
}
static void wr(uint8_t *b,size_t o,uint32_t v){
 for(unsigned i=0;i<4;i++) b[o+i]=(uint8_t)(v>>(8*i));
}
static bool query_ok(const uint8_t *q){
 size_t i=0;
 while(i<LB_QUERY_BYTES && q[i]){if(i>=LB_QUERY_MAX||q[i]<32||q[i]>126)return false;i++;}
 if(i==LB_QUERY_BYTES)return false;
 for(;i<LB_QUERY_BYTES;i++)if(q[i])return false;
 return true;
}
enum actor { UI, MCU };
static bool allowed(enum actor a,unsigned o,bool arm){
 if(o>=LB_BYTES)return false;
 if(a==UI)return (o>=32&&o<96)||(o>=124&&o<128)||(o>=140&&o<144)||(o>=164&&o<168)||(o>=172&&o<176)||(arm&&(o<2||o==31));
 if(a!=MCU)return false;
 return o<32||(o>=128&&o<133)||(o>=136&&o<140)||(o>=144&&o<163)||(o>=168&&o<172)||(o>=176&&o<180);
}
typedef struct {
 uint32_t token,nonce,ticket,context,cursor,key,lease;
 uint8_t op,seq,kind,limit,sort,query[48];
} Req;
static bool page_op(uint8_t op){return op==LB_TITLES||op==LB_RELEASES;}
static bool request_ok(const uint8_t *b,size_t n,uint32_t ctl,const Req *r){
 if(n!=LB_BYTES||!r||!r->token||!r->nonce||!r->ticket||r->op<1||r->op>7)return false;
 /* tag candidate not approved; caller must already identify LB channel */
 if((ctl>>16)!=0x4c42u||(uint8_t)ctl!=r->op||(uint8_t)(ctl>>8)!=r->seq)return false;
 if(rd(b,32)!=r->token||rd(b,124)!=r->nonce||rd(b,140)!=r->ticket||rd(b,164)!=r->context||rd(b,172)!=r->lease||rd(b,36)!=r->cursor||rd(b,40)!=r->key||b[44]!=r->kind||b[45]!=r->limit||b[46]!=r->sort||b[47]||memcmp(b+48,r->query,48)||!query_ok(r->query))return false;
 if(r->sort!=0)return false;
 if(page_op(r->op)){
  if(!r->limit||r->limit>32||r->cursor==LB_UNKNOWN||(!r->context&&r->cursor)||r->lease)return false;
  if(r->op==LB_TITLES)return r->kind==0&&r->key==0;
  return (r->kind==LB_GROUP&&r->key!=0)||r->kind==LB_SINGLE;
 }
 if(r->op==LB_PICK)return r->context&&r->kind==LB_RELEASE&&!r->lease&&r->limit>=1&&r->limit<=32;
 if(r->op==LB_ACQUIRE)return r->context&&!r->lease;
 if(r->op==LB_RELEASE_LEASE)return r->context&&r->lease;
 return !r->lease;
}
static bool reply_ok(const uint8_t *b,size_t n,const Req *r){
 if(n!=LB_BYTES||!r||!r->token||!r->nonce||!r->ticket||r->op<1||r->op>7||!query_ok(r->query))return false;
 if(b[0]!='L'||b[1]!='B'||b[2]!=2||b[31]!=1||b[4]!=r->seq||b[132]!=r->op||rd(b,8)!=r->token||rd(b,128)!=r->nonce||rd(b,144)!=r->ticket||rd(b,20)!=r->cursor||rd(b,24)!=r->key||b[28]!=r->kind||b[148]!=r->limit||b[149]!=r->sort||memcmp(b+150,r->query,13)||b[7]||b[30]==0||b[30]>32)return false;
 uint32_t ctx=rd(b,168),lease=rd(b,176),prev=rd(b,136),next=rd(b,16),total=rd(b,12);
 unsigned state=b[3],count=b[5],flags=b[6];
 if(r->context?ctx!=r->context:(!page_op(r->op)&&ctx!=0))return false;
 if(state==LB_DONE){
  if(page_op(r->op)||r->op==LB_ACQUIRE){
   /* ACQUIRE page grant only; PICK grant variant is unresolved, fail closed. */
   return ctx&&r->limit&&r->limit<=32&&count<=r->limit&&count<=b[30]&&!(flags&~5u)&&((next!=LB_UNKNOWN)==!!(flags&1))&&((prev!=LB_UNKNOWN)==!!(flags&4))&&(count||!flags)&&(total==LB_UNKNOWN||total>=count)&&(r->op==LB_ACQUIRE?lease!=0:lease==0);
  }
  if(r->op==LB_PICK)return ctx&&count==0&&flags==LB_PICK_OK&&prev==LB_UNKNOWN&&next==LB_UNKNOWN&&!lease;
  if(r->op==LB_RELEASE_LEASE)return count==0&&!flags&&!lease&&prev==LB_UNKNOWN&&next==LB_UNKNOWN;
  return false; /* CLOSE is transport ACK + revocation, not DONE */
 }
 if(count||flags||lease||prev!=LB_UNKNOWN||next!=LB_UNKNOWN)return false;
 if(state==LB_CANCELLED)return r->op==LB_CANCEL;
 return state==LB_NOINDEX||state==LB_BAD||state==LB_IO||state==LB_STALE||state==LB_UNSUPPORTED||state==LB_GONE;
}
typedef struct {uint32_t token,context,key; uint8_t op,kind,limit,sort,query[48];} Context;
static bool bound(const Context *c,const Req *r){
 return c->token==r->token&&c->context==r->context&&c->key==r->key&&c->op==r->op&&c->kind==r->kind&&c->limit==r->limit&&c->sort==r->sort&&!memcmp(c->query,r->query,48);
}
/* Host lifecycle oracle: caller must supply proven CPU quiescence, not just timer expiry. */
typedef struct {uint32_t epoch,job,lease,stage; bool menu,owner,pending,closed,staged; } Life;
static bool grant(Life *l,uint32_t id){if(!l->menu||!l->owner||l->pending||l->lease||!id||l->job)return false;l->lease=id;return true;}
static bool can_read(const Life *l,uint32_t id){return l->menu&&l->owner&&id&&l->lease==id;}
static bool handoff(Life *l,bool quiescent){
 if(l->lease&&!quiescent){l->pending=true;return false;}
 l->lease=0;l->job=0;l->stage=0;l->staged=false;l->closed=false;l->owner=false;l->menu=false;l->pending=false;l->epoch++;return true;
}
static bool release(Life *l,uint32_t id){if(!can_read(l,id))return false;l->lease=0;if(l->pending){(void)handoff(l,false);return false;}return true;}
static bool publish(const Life *l,uint32_t epoch,uint32_t job){return l->menu&&l->owner&&!l->pending&&!l->lease&&job&&l->epoch==epoch&&l->job==job;}
static bool close_pick(Life *l,uint32_t ticket){if(!l->menu||!l->owner||l->pending||l->lease||l->job||!ticket||!l->staged||l->stage!=ticket)return false;l->owner=false;l->closed=true;l->epoch++;return true;}
static bool consume(Life *l,uint32_t ticket){if(!l->menu||!l->closed||!l->staged||!ticket||l->stage!=ticket)return false;l->staged=false;l->stage=0;l->closed=false;return true;}
static unsigned checks;
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);return 1;}checks++;}while(0)
int main(void){
 uint8_t b[256]={0};Req r={.token=0x12345678,.nonce=9,.ticket=257,.context=5,.op=1,.seq=1,.limit=10};
 wr(b,32,r.token);wr(b,124,r.nonce);wr(b,140,r.ticket);wr(b,164,r.context);b[45]=10;
 uint32_t ctl=0x4c420101u;
 CHECK(request_ok(b,sizeof b,ctl,&r));CHECK(!request_ok(b,255,ctl,&r));CHECK(!request_ok(b,sizeof b,ctl^1,&r));b[47]=1;CHECK(!request_ok(b,sizeof b,ctl,&r));b[47]=0;
 b[60]='x';CHECK(!request_ok(b,sizeof b,ctl,&r));b[60]=0;
 CHECK(b[32]==0x78&&b[35]==0x12);
 b[0]='L';b[1]='B';b[2]=2;b[3]=3;b[4]=1;b[5]=10;b[30]=32;b[31]=1;b[132]=1;b[148]=10;wr(b,8,r.token);wr(b,128,r.nonce);wr(b,144,r.ticket);wr(b,168,r.context);wr(b,12,LB_UNKNOWN);wr(b,16,LB_UNKNOWN);wr(b,136,LB_UNKNOWN);
 CHECK(reply_ok(b,sizeof b,&r));CHECK(!reply_ok(b,255,&r));
 unsigned bad[]={0,2,4,7,8,20,24,28,31,128,132,144,148,149,150,168,176};
 for(size_t i=0;i<sizeof bad/sizeof bad[0];i++){b[bad[i]]^=1;CHECK(!reply_ok(b,sizeof b,&r));b[bad[i]]^=1;}
 b[5]=11;CHECK(!reply_ok(b,sizeof b,&r));b[5]=255;CHECK(!reply_ok(b,sizeof b,&r));b[5]=0;b[6]=1;wr(b,16,1);CHECK(!reply_ok(b,sizeof b,&r));b[5]=10;CHECK(reply_ok(b,sizeof b,&r));b[6]=2;CHECK(!reply_ok(b,sizeof b,&r));
 b[6]=0;wr(b,16,LB_UNKNOWN);b[3]=2;CHECK(!reply_ok(b,sizeof b,&r));b[3]=3;
 for(unsigned i=0;i<256;i++)CHECK(!(allowed(UI,i,false)&&allowed(MCU,i,false)));
 CHECK(allowed(UI,31,true)&&!allowed(UI,31,false));CHECK(!allowed(MCU,96,false)&&!allowed(UI,96,false));CHECK(!allowed(MCU,256,false));
 Context c={.token=r.token,.context=r.context,.op=r.op,.kind=r.kind,.limit=r.limit};CHECK(bound(&c,&r));r.limit=9;CHECK(!bound(&c,&r));r.limit=10;r.key=1;CHECK(!bound(&c,&r));r.key=0;
 Life l={.epoch=1,.menu=true,.owner=true,.job=3};CHECK(publish(&l,1,3));CHECK(!publish(&l,1,2));l.job=0;CHECK(grant(&l,7));CHECK(can_read(&l,7));CHECK(!handoff(&l,false));CHECK(can_read(&l,7));CHECK(!grant(&l,8));CHECK(!release(&l,8));CHECK(!release(&l,7));CHECK(!can_read(&l,7));CHECK(!publish(&l,1,3));
 l=(Life){.epoch=2,.menu=true,.owner=true};CHECK(grant(&l,4));CHECK(!handoff(&l,false));CHECK(handoff(&l,true));CHECK(!can_read(&l,4));
 l=(Life){.epoch=3,.menu=true,.owner=true,.staged=true,.stage=10};CHECK(!close_pick(&l,9));CHECK(close_pick(&l,10));CHECK(consume(&l,10));CHECK(!consume(&l,10));
 l=(Life){.epoch=4,.menu=true,.owner=true,.staged=true,.stage=11};CHECK(close_pick(&l,11));CHECK(handoff(&l,false));CHECK(!consume(&l,11));
 printf("PASS %u checks\n",checks);return 0;
}
