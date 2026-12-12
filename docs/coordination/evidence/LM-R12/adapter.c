/* I1 logical adapter. Single owner, immutable grouped v1, no PICK/loader.
 * Include as one translation unit; callback file and clock supplied by owner.
 * Output buffer exclusive until codec END; do not alias adapter or cache. */
#include "pipeline.c"
typedef uint64_t (*clock_fn)(void*);
typedef struct {
 cache c;reader r;pipeline p;
 uint8_t req[48],*out;size_t cap,len;
 uint32_t epoch,token,nonce,last,context,assigned,source,next_id,ids[2];
 cursor curs[2];unsigned nc,phase,project,idx,field,n,lossy;
 uint32_t pos;uint64_t start_us,open_steps,scan_steps,reads0,bytes0,stat_calls,elapsed_us,projection_steps;
 stat_fn available;void *ac;clock_fn now;void *clockctx;
 result state;unsigned active,ready;
} adapter;
static void w32(uint8_t*p,uint32_t v){unsigned i;for(i=0;i<4;i++)p[i]=(uint8_t)(v>>(8*i));}
static uint64_t timestamp(adapter*a){return a->now?a->now(a->clockctx):0;}
static availability counted(void*v,const uint8_t*p){adapter*a=v;a->stat_calls++;return a->available(a->ac,p);}
static void header(adapter*a,unsigned state,unsigned count,unsigned type){
 uint8_t*b=a->out;memset(b,0,64);b[0]='L';b[1]='B';b[2]=3;b[3]=(uint8_t)state;b[4]=a->req[0];b[5]=(uint8_t)count;
 w32(b+8,a->token);w32(b+12,a->nonce);w32(b+16,a->source);w32(b+20,a->assigned);memcpy(b+24,a->req+16,8);
 w32(b+32,UINT32_MAX);w32(b+36,UINT32_MAX);b[44]=a->req[3];b[45]=a->req[1];b[46]=a->req[2];b[47]=(uint8_t)type;memcpy(b+48,a->req+28,13);
}
static result finish_i1(adapter*a,result z){
 unsigned wire=z==DONE?3:z==STALE?7:z==CANCELLED?8:z==IO?6:z==LIMIT?9:z==UNSUPPORTED?9:5;
 if(z!=DONE){header(a,wire,0,3);a->len=64;a->nc=0;a->ready=0;a->c.valid=0;a->r.valid=0;}
 a->state=z;a->active=0;a->elapsed_us=timestamp(a)-a->start_us;return z;
}
static int init_i1(adapter*a,read_fn read,void*file,uint32_t size,stat_fn stat,void*sc,clock_fn clock,void*cc,uint32_t epoch,uint32_t token,uint32_t nonce,uint8_t*out,size_t cap){
 if(!a||!read||!stat||!epoch||!token||!nonce||!out||cap<1434)return 0;
 memset(a,0,sizeof *a);a->c.read=read;a->c.ctx=file;a->c.size=size;a->available=stat;a->ac=sc;a->now=clock;a->clockctx=cc;a->epoch=epoch;a->token=token;a->nonce=nonce;a->out=out;a->cap=cap;a->next_id=1;return 1;
}
/* req is exact original 48 bytes, assigned is codec-assigned context.
 * Caller already validated BRAM framing and consumed previous reply.
 * Only the current page's cursors retained; return to titles via fresh query.
 */
static result submit_i1(adapter*a,const uint8_t*q,uint32_t assigned){
 unsigned i,n=0;uint32_t ctx=u32(q+12),id=u32(q+16),ticket=u32(q+8);cursor c,*cp=NULL;
 if(a->active)return BAD;
 if(u32(q+4)!=a->token||u32(q+24)!=a->nonce||!ticket||ticket<=a->last||!assigned)return STALE;
 while(n<13&&q[28+n]){if(q[28+n]<32||q[28+n]>126)return BAD;n++;}
 if(n==13)return BAD;
 for(i=28+n;i<48;i++)if(q[i])return BAD;
 if(q[0]<1||q[0]>2||!q[1]||q[1]>10||q[2]||id==UINT32_MAX||(q[0]==1&&(q[3]||u32(q+20)))||(q[0]==2&&!(q[3]==2||(q[3]==1&&u32(q+20)))))return UNSUPPORTED;
 if(ctx){if(ctx!=assigned||assigned!=a->context)return STALE;
  if(q[0]!=a->req[0]||q[1]!=a->req[1]||q[3]!=a->req[3]||memcmp(q+20,a->req+20,4)||memcmp(q+28,a->req+28,13))return STALE;
  for(i=0;i<a->nc;i++)if(a->ids[i]==id){c=a->curs[i];cp=&c;break;}
  if(!cp)return STALE;
 }else{
  if(id||assigned!=a->context+1||!assigned)return STALE;
  if(q[0]==2){int found=0;if(a->state!=DONE||a->req[0]!=1||memcmp(q+28,a->req+28,13))return STALE;
   for(i=0;i<a->p.count;i++){const uint8_t*b=a->out+64+137*i;if(b[136]==q[3]&&u32(b+132)==u32(q+20))found=1;}if(!found)return STALE;}
 }
 memcpy(a->req,q,48);a->last=ticket;a->source=ticket;a->assigned=assigned;a->context=assigned;a->len=0;a->nc=0;a->active=1;a->state=BUSY;
 a->start_us=timestamp(a);a->reads0=a->c.reads;a->bytes0=a->c.bytes;a->stat_calls=0;a->open_steps=0;a->scan_steps=0;a->phase=0;a->project=0;a->idx=0;a->field=0;a->lossy=0;a->projection_steps=0;
 if(!a->ready){begin(&a->r,&a->c,a->epoch,UINT64_C(4000000));return BUSY;}
 {result z=start_view(&a->p,&a->r,a->epoch,assigned,q[0]-1,q[3],u32(q+20),q+28,q[0]==1?n:0,q[1],UINT64_C(8000000),counted,a,NULL,NULL,cp);if(z!=BUSY)return finish_i1(a,z);}
 a->phase=1;return BUSY;
}
/* Projection is bounded and resumable; display-only replacement '?'.
 * Path conversion in pipeline is exact CP1252, not this display projection.
 * Description = actual release label (fallback region if empty). */
static result tick_i1(adapter*a,uint32_t epoch,unsigned cpu,unsigned io,int cancel){
 result z;if(!a->active)return a->state;
 if(cancel||epoch!=a->epoch)return finish_i1(a,cancel?CANCELLED:STALE);
 if(!cpu)return BUSY;
 if(a->phase==0){
  z=tick(&a->r,epoch,cpu,io,0);a->open_steps=a->r.steps;if(z==BUSY)return BUSY;if(z!=DONE)return finish_i1(a,z);
  if(!a->r.grouped)return finish_i1(a,LIMIT);
  a->ready=1;z=start_view(&a->p,&a->r,epoch,a->assigned,a->req[0]-1,a->req[3],u32(a->req+20),a->req+28,a->req[0]==1?(unsigned)strlen((char*)a->req+28):0,a->req[1],UINT64_C(8000000),counted,a,NULL,NULL,NULL);
  if(z!=BUSY)return finish_i1(a,z);
  a->phase=1;return BUSY;
 }
 if(a->phase==1){
  z=pump(&a->p,epoch,cpu,io,0);a->scan_steps=a->p.steps;if(z==BUSY)return BUSY;if(z!=DONE)return finish_i1(a,z);
  if(a->p.count>10||64+137*a->p.count>a->cap)return finish_i1(a,LIMIT);
  memset(a->out,0,64+137*a->p.count);a->phase=2;a->project=0;a->idx=0;return BUSY;
 }
 while(cpu--){
  uint8_t b,*dest;uint32_t at;row *rr;
  if(a->project==a->p.count){
   unsigned i;header(a,3,a->p.count,1);w32(a->out+40,a->p.total);
   for(i=0;i<a->p.issued_count;i++){uint32_t id;if(a->next_id==UINT32_MAX)return finish_i1(a,LIMIT);id=a->next_id++;a->ids[a->nc]=id;a->curs[a->nc++]=a->p.issued[i];if(a->p.issued[i].reverse){a->out[6]|=4;w32(a->out+36,id);}else{a->out[6]|=1;w32(a->out+32,id);}}
   a->len=64+137*a->p.count;return finish_i1(a,DONE);
  }
  if(a->projection_steps>=UINT64_C(4000000))return finish_i1(a,LIMIT);
  rr=&a->p.rows[a->project];dest=a->out+64+137*a->project;
  if(a->field==0){
   at=a->r.records+rr->ordinal*48+a->idx;z=byte(&a->c,at,&b,&io);if(z==BUSY)return BUSY;if(z!=DONE)return finish_i1(a,z);a->projection_steps++;a->p.raw[a->idx++]=b;
   if(a->idx==48){uint32_t g=u32(a->p.raw+32);w32(dest+128,rr->ordinal);w32(dest+132,a->req[0]==2?rr->ordinal:g?g:rr->ordinal);dest[136]=(uint8_t)(a->req[0]==2?3:g?1:2);a->field=1;a->pos=a->r.strings+rr->title;a->n=0;a->r.k=0;}
  }else{
   unsigned prior=a->r.k;z=byte(&a->c,a->pos,&b,&io);if(z==BUSY)return BUSY;if(z!=DONE)return finish_i1(a,z);a->pos++;a->projection_steps++;
   if(!b&&!prior){
    if(a->field==1){if(!dest[0])return finish_i1(a,BAD);a->field=2;a->n=0;a->pos=a->r.strings+u32(a->p.raw+28);if(!u32(a->p.raw+28))a->pos=a->r.strings+u32(a->p.raw+24);}
    else{a->field=0;a->idx=0;a->project++;}continue;
   }
   if(utf(&a->r,b)!=DONE)return finish_i1(a,BAD);
   if(!a->r.k){int v=cp1252(prior||b>=128?a->r.cp:b);unsigned max=a->field==1?47:79,offset=a->field==1?0:48;if(v<32||v==127){v='?';a->lossy++;}if(a->n<max)dest[offset+a->n++]=(uint8_t)v;else a->lossy++;}
  }
 }
 return BUSY;
}
/* Only call after DONE or terminal error. Buffer frozen until END. */
static size_t reply_i1(const adapter*a){return a->active?0:a->len;}
