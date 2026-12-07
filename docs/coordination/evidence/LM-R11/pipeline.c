/* LM-R11 host candidate, host only. No heap, no FAST.
 * Reader and scan share immutable snapshot/cache; callback IO may block.
 * Titles are compared incrementally from source bytes, never truncated.
 */
#include "reader.c"
typedef enum { PRESENT, MISSING, STAT_IO } availability;
typedef availability (*stat_fn)(void*,const uint8_t*);
typedef result (*perm_fn)(void*,uint32_t,uint32_t*);
typedef struct {uint32_t ordinal,group,title;uint8_t kind,rev,region;} candidate;
typedef struct {uint32_t ordinal,title;uint8_t kind,rev,region;} row;
typedef struct {uint32_t epoch,context,anchor;uint64_t ticket;uint8_t reverse,limit;} cursor;
typedef struct {
 reader *r;stat_fn stat;void *sc;perm_fn perm;void *pc;
 uint32_t epoch,context,i,ord,lastg,lastord,pos,other,total;
 uint64_t steps,ceiling,ticket;
 unsigned phase,idx,pathlen,qn,matched,slot,count,limit,reverse,anchored,anchor_seen,have,pathbad,more;
 uint8_t raw[48],path[255],query[12],lhs;
 candidate cur,best,emit;
 row rows[33],anchor;
 unsigned view,keykind;uint32_t key;
 uint64_t page_id,stage_id;
 cursor issued[2];unsigned issued_count;
 result state;
} pipeline;
static unsigned fold(unsigned c){return c>=65&&c<=90?c+32:c;}
static int cp1252(uint32_t c){
 static const uint16_t ext[]={0x20ac,0,0x201a,0x192,0x201e,0x2026,0x2020,0x2021,0x2c6,0x2030,0x160,0x2039,0x152,0,0x17d,0,0,0x2018,0x2019,0x201c,0x201d,0x2022,0x2013,0x2014,0x2dc,0x2122,0x161,0x203a,0x153,0,0x17e,0x178};
 unsigned i;if(c<128||(c>=160&&c<=255))return (int)c;for(i=0;i<32;i++)if(ext[i]&&c==ext[i])return 128+(int)i;return -1;
}
static int equal_ascii(const uint8_t*p,size_t n,const char*s){size_t i;if(n!=strlen(s))return 0;for(i=0;i<n;i++)if(fold(p[i])!=(unsigned char)s[i])return 0;return 1;}
/* Fixed 254-byte bound; FAT actual canonical identity still external. */
static int path_ok(const uint8_t*p){
 size_t a=0,i,j,k;static const char*exts[]={"sfc","smc","swc","fig","sfrom","bs","st","sgb","gb","gbc","nes","sms","a26","fds"};
 for(i=0;;i++){unsigned c=p[i];if(c&&c!='/'&&(c<32||c==127||strchr("\\:<>\"|?*",(int)c)))return 0;
 if(!c||c=='/'){size_t n=i-a;if(!n||p[i-1]=='.'||p[i-1]==' '||(!a&&equal_ascii(p+a,n,"sd2snes")))return 0;
 for(k=0;k<n&&p[a+k]!='.';k++){} if(equal_ascii(p+a,k,"con")||equal_ascii(p+a,k,"prn")||equal_ascii(p+a,k,"aux")||equal_ascii(p+a,k,"nul")||(k==4&&(equal_ascii(p+a,3,"com")||equal_ascii(p+a,3,"lpt"))&&p[a+3]>='1'&&p[a+3]<='9'))return 0;
 if(!c){for(j=i;j>a&&p[j-1]!='.';j--){} if(j==a||j==i)return 0;for(k=0;k<sizeof exts/sizeof exts[0];k++)if(equal_ascii(p+j,i-j,exts[k]))return 1;return 0;}a=i+1;}}
}
static int better(candidate a,candidate b){unsigned ak=a.kind==1?0:a.kind==2?1:2,bk=b.kind==1?0:b.kind==2?1:2;if(a.region!=b.region)return a.region>b.region;if(ak!=bk)return ak<bk;if(a.kind==1&&a.rev!=b.rev)return a.rev>b.rev;return a.ordinal<b.ordinal;}
enum { NEXT, RECORD, BOUNDARY, PATH, STAT, REGION, QUERY, ANCHOR_A, ANCHOR_B, INSERT_A, INSERT_B, COMMIT };
static result stop(pipeline*p,result z){p->state=z;p->count=0;p->total=0;p->issued_count=0;if(p->stage_id!=UINT64_MAX)p->stage_id++;p->r->c->valid=0;return z;}
static int cursor_eq(cursor a,cursor b){return a.epoch==b.epoch&&a.context==b.context&&a.anchor==b.anchor&&a.ticket==b.ticket&&a.reverse==b.reverse&&a.limit==b.limit;}
/* Internal session owns stored cursors. New context must use fresh ID.
 * Query is compared bytewise on navigation, not only by context ID. */
static result start_view(pipeline*p,reader*r,uint32_t epoch,uint32_t context,unsigned view,unsigned keykind,uint32_t key,const uint8_t*q,unsigned qn,unsigned limit,uint64_t ceiling,stat_fn stat,void*sc,perm_fn perm,void*pc,const cursor*request){
 unsigned i;row anchor={0};unsigned found=0;uint64_t ticket=p->ticket,page_id=p->page_id,stage_id=p->stage_id;
 if(page_id==UINT64_MAX||stage_id==UINT64_MAX)return LIMIT;
 if(view>1||(view==0&&(keykind||key))||(view==1&&(keykind<1||keykind>2||(keykind==1&&!key)||(keykind==2&&key>=r->n)||qn)))return BAD;
 if(!r->valid||r->epoch!=epoch||!epoch||!context||!stat||!limit||limit>32||qn>12||(qn&&!q))return BAD;
 for(i=0;i<qn;i++)if(q[i]<32||q[i]>126)return BAD;
 if(!view&&!r->grouped&&!perm)return LIMIT;
 if(request){
  if(p->state!=DONE||p->r!=r||p->epoch!=epoch||p->context!=context||p->view!=view||p->keykind!=keykind||p->key!=key||p->limit!=limit||p->qn!=qn||(qn&&memcmp(p->query,q,qn))||p->stat!=stat||p->sc!=sc||p->perm!=perm||p->pc!=pc)return STALE;
  for(i=0;i<p->issued_count;i++)if(cursor_eq(*request,p->issued[i]))found=1;
  if(!found)return STALE;
  for(i=0;i<p->count;i++)if(p->rows[i].ordinal==request->anchor){anchor=p->rows[i];found=2;}
  if(found!=2)return STALE;
 }
 {uint8_t qq[12]={0};cursor req={0};if(qn)memcpy(qq,q,qn);if(request)req=*request;
 memset(p,0,sizeof *p);p->r=r;p->epoch=epoch;p->context=context;p->view=view;p->keykind=keykind;p->key=key;p->limit=limit;p->ceiling=ceiling;p->stat=stat;p->sc=sc;p->perm=perm;p->pc=pc;p->qn=qn;memcpy(p->query,qq,qn);p->ticket=ticket;p->page_id=page_id+1;p->stage_id=stage_id+1;p->state=BUSY;
 if(request){p->anchored=1;p->reverse=req.reverse;p->anchor=anchor;}}
 return BUSY;
}
static result start(pipeline*p,reader*r,uint32_t epoch,uint32_t context,const uint8_t*q,unsigned qn,unsigned limit,uint64_t ceiling,stat_fn stat,void*sc,perm_fn perm,void*pc,const cursor*request){
 return start_view(p,r,epoch,context,0,0,0,q,qn,limit,ceiling,stat,sc,perm,pc,request);
}
static row compact(candidate c){return (row){c.ordinal,c.title,c.kind,c.rev,c.region};}
static int release_cmp(candidate a,row b){candidate t={b.ordinal,0,b.title,b.kind,b.rev,b.region};return better(a,t)?-1:better(t,a)?1:0;}
static void prepare_emit(pipeline*p){p->emit=p->best;p->have=0;p->pos=p->r->strings+p->emit.title;p->matched=0;p->phase=QUERY;}
static void after_emit(pipeline*p){p->phase=p->i==p->r->n?COMMIT:p->view?NEXT:PATH;p->pos=p->r->strings+u32(p->raw);p->pathlen=0;p->pathbad=0;p->r->k=0;}
static void begin_insert(pipeline*p){p->slot=0;p->pos=p->r->strings+p->emit.title;p->other=p->count?p->r->strings+p->rows[0].title:0;p->phase=INSERT_A;}
static void accept_query(pipeline*p){
 p->total++;if(p->anchored&&p->emit.ordinal==p->anchor.ordinal){p->anchor_seen=1;after_emit(p);return;}
 if(p->anchored){p->pos=p->r->strings+p->emit.title;p->other=p->r->strings+p->anchor.title;p->phase=ANCHOR_A;}else begin_insert(p);
}
static int ordcmp(uint32_t a,uint32_t b){return a<b?-1:a>b?1:0;}
static void compare_done(pipeline*p,int cmp,int anchor){
 if(anchor){if(p->reverse?cmp<0:cmp>0)begin_insert(p);else after_emit(p);return;}
 if(p->reverse?cmp>0:cmp<0){
  unsigned j,cap=p->limit+1;if(p->count<cap)p->count++;
  for(j=p->count-1;j>p->slot;j--)p->rows[j]=p->rows[j-1];
  p->rows[p->slot]=compact(p->emit);after_emit(p);
 }else{p->slot++;p->pos=p->r->strings+p->emit.title;p->other=p->slot<p->count?p->r->strings+p->rows[p->slot].title:0;p->phase=INSERT_A;}
}
/* All actual cache misses, permutation and stat calls consume IO credits.
 * One transition may do fixed bounded work (<=254-byte path check or <=33 shifts).
 * No external emit/finish API; output authorized only by DONE. */
static result pump(pipeline*p,uint32_t epoch,unsigned cpu,unsigned io,int cancel){
 if(cancel)return stop(p,CANCELLED);
 if(epoch!=p->epoch||!p->r->valid||p->r->epoch!=epoch)return stop(p,STALE);
 if(p->state!=BUSY)return p->state;
 while(cpu--){
  reader*r=p->r;uint8_t b;result z;uint32_t at=0;int need=0;
  if(p->phase==COMMIT){
   unsigned i;if(p->anchored&&!p->anchor_seen)return stop(p,STALE);
   p->more=p->count>p->limit;if(p->more)p->count--;
   if(p->reverse)for(i=0;i<p->count/2;i++){row a=p->rows[i];p->rows[i]=p->rows[p->count-1-i];p->rows[p->count-1-i]=a;}
   if(p->ticket>UINT64_MAX-2)return stop(p,LIMIT);
   if(p->count&&(p->reverse?p->more:p->anchored))p->issued[p->issued_count++]=(cursor){epoch,p->context,p->rows[0].ordinal,++p->ticket,1,(uint8_t)p->limit};
   if(p->count&&(p->reverse?p->anchored:p->more))p->issued[p->issued_count++]=(cursor){epoch,p->context,p->rows[p->count-1].ordinal,++p->ticket,0,(uint8_t)p->limit};
   p->state=DONE;return DONE;
  }
  if(p->steps>=p->ceiling)return stop(p,LIMIT);
  switch(p->phase){
   case RECORD:at=r->records+p->ord*48u+p->idx;need=1;break;
   case PATH:case QUERY:case ANCHOR_A:case INSERT_A:at=p->pos;need=1;break;
   case REGION:at=r->strings+u32(p->raw+24);need=1;break;
   case ANCHOR_B:case INSERT_B:at=p->other;need=1;break;
   default:break;
  }
  if(p->phase==INSERT_A&&p->slot>=p->count){
   if(p->count<p->limit+1)p->rows[p->count++]=compact(p->emit);
   after_emit(p);p->steps++;continue;
  }
  if(p->view&&(p->phase==ANCHOR_A||p->phase==INSERT_A)){int a=p->phase==ANCHOR_A;compare_done(p,release_cmp(p->emit,a?p->anchor:p->rows[p->slot]),a);p->steps++;continue;}
  if(need){z=byte(r->c,at,&b,&io);if(z==BUSY)return BUSY;if(z!=DONE)return stop(p,z);}
  switch(p->phase){
   case NEXT:
    if(p->i==r->n){if(p->have)prepare_emit(p);else p->phase=COMMIT;break;}
    p->ord=p->i;if(p->perm&&!p->view){if(!io)return BUSY;io--;z=p->perm(p->pc,p->i,&p->ord);if(z!=DONE)return stop(p,z==BUSY?IO:z);}
    if(p->ord>=r->n)return stop(p,BAD);
    p->idx=0;p->phase=RECORD;break;
   case RECORD:
    p->raw[p->idx++]=b;if(p->idx==48){p->cur=(candidate){p->ord,u32(p->raw+32),u32(p->raw+4),p->raw[39],p->raw[38],0};p->phase=BOUNDARY;}break;
   case BOUNDARY:
    if(p->view){if((p->keykind==1&&p->cur.group!=p->key)||(p->keykind==2&&(p->cur.group||p->ord!=p->key))){p->i++;p->phase=NEXT;break;}p->pos=r->strings+u32(p->raw);p->pathlen=0;p->pathbad=0;r->k=0;p->phase=PATH;break;}
    if(p->i&&(p->cur.group<p->lastg||(p->cur.group==p->lastg&&p->ord<=p->lastord)))return stop(p,BAD);
    if(p->have&&(!p->cur.group||p->cur.group!=p->lastg)){prepare_emit(p);break;}
    after_emit(p);break;
   case PATH:
    p->pos++;if(!b&&!r->k){p->path[p->pathlen]=0;p->phase=STAT;break;}
    {unsigned prior=r->k;if(utf(r,b)!=DONE)return stop(p,BAD);if(!r->k){int v=cp1252(prior||b>=128?r->cp:b);if(v<0||p->pathlen==254)p->pathbad=1;else p->path[p->pathlen++]=(uint8_t)v;}}
    break;
   case STAT:
    if(p->pathbad||!path_ok(p->path)){p->lastg=p->cur.group;p->lastord=p->ord;p->i++;p->phase=NEXT;break;}
    if(!io)return BUSY;
    io--;{availability a=p->stat(p->sc,p->path);if(a==STAT_IO)return stop(p,IO);if(a==MISSING){p->lastg=p->cur.group;p->lastord=p->ord;p->i++;p->phase=NEXT;break;}if(a!=PRESENT)return stop(p,IO);}
    p->phase=REGION;break;
   case REGION:
    p->cur.region=b!=0;if(p->view){p->i++;p->emit=p->cur;accept_query(p);break;}if(!p->have||better(p->cur,p->best)){p->best=p->cur;p->have=1;}
    p->lastg=p->cur.group;p->lastord=p->ord;p->i++;p->phase=NEXT;break;
   case QUERY:
    /* Bounded substring window: KMP prefix fallback recomputed on <=12 bytes. */
    if(!p->qn||p->matched==p->qn){accept_query(p);break;}
    if(!b){after_emit(p);break;}
    {unsigned k=p->matched;while(k&&fold(b)!=fold(p->query[k])){unsigned n=k-1;for(;n;n--){unsigned j;for(j=0;j<n&&fold(p->query[j])==fold(p->query[k-n+j]);j++);if(j==n)break;}k=n;}if(fold(b)==fold(p->query[k]))k++;p->matched=k;p->pos++;if(k==p->qn)accept_query(p);}
    break;
   case ANCHOR_A:case INSERT_A:p->lhs=b;p->phase=p->phase==ANCHOR_A?ANCHOR_B:INSERT_B;break;
   case ANCHOR_B:case INSERT_B:
    {int a=p->phase==ANCHOR_B;unsigned x=fold(p->lhs),y=fold(b);if(x!=y||!x){int cmp=x<y?-1:x>y?1:ordcmp(p->emit.ordinal,a?p->anchor.ordinal:p->rows[p->slot].ordinal);compare_done(p,cmp,a);}else{p->pos++;p->other++;p->phase=a?ANCHOR_A:INSERT_A;}}break;
   default:return stop(p,BAD);
  }
  p->steps++;
 }
 return BUSY;
}


/* Stage is a view over page-owned raw/path scratch, never a second path buffer.
 * Single-threaded owner; caller must not interleave pump and pick callbacks.
 * Every successful start_view changes page_id and stage_id. */
typedef struct {
 pipeline *owner;reader*r;uint32_t epoch,context,key,ord,pos;
 uint64_t page_id,stage_id,steps,ceiling;
 row expected;unsigned keykind,phase,idx,n,bad;result state;
} pick;
static int live(const pick*k){
 const pipeline*p=k->owner;
 return p&&p->state==DONE&&p->view==1&&p->r==k->r&&p->r->valid&&p->r->epoch==k->epoch&&p->epoch==k->epoch&&p->context==k->context&&p->keykind==k->keykind&&p->key==k->key&&p->page_id==k->page_id&&p->stage_id==k->stage_id;
}
static result pick_stop(pick*k,result z){
 if(live(k)){k->owner->path[0]=0;k->owner->r->c->valid=0;if(k->owner->stage_id!=UINT64_MAX)k->owner->stage_id++;}
 k->state=z;return z;
}
static result pick_begin(pick*k,pipeline*p,uint32_t epoch,uint32_t ordinal,uint64_t ceiling){
 unsigned i;memset(k,0,sizeof *k);k->state=BAD;
 if(p->state!=DONE||p->view!=1||p->epoch!=epoch||!p->r->valid||p->r->epoch!=epoch)return STALE;
 if(p->stage_id==UINT64_MAX)return LIMIT;
 ++p->stage_id;p->path[0]=0;
 for(i=0;i<p->count;i++)if(p->rows[i].ordinal==ordinal)break;
 if(i==p->count)return BAD;
 k->owner=p;k->r=p->r;k->epoch=epoch;k->context=p->context;k->keykind=p->keykind;k->key=p->key;k->page_id=p->page_id;k->stage_id=p->stage_id;k->ord=ordinal;k->expected=p->rows[i];k->ceiling=ceiling;
 k->r->c->valid=0;k->r->k=0;k->state=BUSY;return BUSY;
}
static result pick_tick(pick*k,uint32_t epoch,unsigned cpu,unsigned io,int cancel){
 if(cancel)return pick_stop(k,CANCELLED);
 if(!live(k)||epoch!=k->epoch)return pick_stop(k,STALE);
 if(k->state!=BUSY)return k->state;
 while(cpu--){
  uint8_t b;result z;reader*r=k->r;pipeline*p=k->owner;uint32_t at;
  if(!live(k))return pick_stop(k,STALE);
  if(k->steps>=k->ceiling)return pick_stop(k,LIMIT);
  if(k->phase==4){
   availability a;if(k->bad||!path_ok(p->path))return pick_stop(k,BAD);
   if(!io)return BUSY;
   a=p->stat(p->sc,p->path);k->steps++;
   if(!live(k))return pick_stop(k,STALE);
   if(a==MISSING)return pick_stop(k,STALE);
   if(a!=PRESENT)return pick_stop(k,IO);
   k->state=DONE;return DONE;
  }
  at=k->phase==0?r->records+k->ord*48u+k->idx:k->phase==1?k->pos-1:k->phase==2?r->strings+u32(p->raw+24):k->pos;
  z=byte(r->c,at,&b,&io);if(z==BUSY)return BUSY;if(z!=DONE)return pick_stop(k,z);
  if(!live(k))return pick_stop(k,STALE);
  k->steps++;
  if(k->phase==0){
   p->raw[k->idx++]=b;
   if(k->idx==48){uint32_t off=u32(p->raw),g=u32(p->raw+32);unsigned j;
    if((k->keykind==1&&g!=k->key)||(k->keykind==2&&(g||k->ord!=k->key)))return pick_stop(k,STALE);
    if(u32(p->raw+4)!=k->expected.title||p->raw[39]!=k->expected.kind||p->raw[38]!=k->expected.rev)return pick_stop(k,STALE);
    if(p->raw[40]&254)return pick_stop(k,UNSUPPORTED);
    for(j=0;j<8;j++)if(u32(p->raw+4*j)>=r->c->size-r->strings)return pick_stop(k,BAD);
    if(!off)return pick_stop(k,BAD);
    k->pos=r->strings+off;k->phase=1;
   }
  }else if(k->phase==1){if(b)return pick_stop(k,BAD);k->phase=2;}
  else if(k->phase==2){if((b!=0)!=k->expected.region)return pick_stop(k,STALE);k->phase=3;}
  else{k->pos++;if(!b&&!r->k){p->path[k->n]=0;k->phase=4;continue;}
   {unsigned prior=r->k;if(utf(r,b)!=DONE)return pick_stop(k,BAD);if(!r->k){int v=cp1252(prior||b>=128?r->cp:b);if(v<0||k->n==254)k->bad=1;else p->path[k->n++]=(uint8_t)v;}}}
 }
 return BUSY;
}
/* One-shot, including unsuccessful consumption attempts. Out must not alias
 * page scratch; caller owns output and must discard it on subsequent revoke. */
static result pick_copy(pick*k,uint8_t*out,size_t cap){
 size_t n;if(!out||!cap)return pick_stop(k,BAD);out[0]=0;
 if(k->state!=DONE||!live(k))return pick_stop(k,STALE);
 n=strlen((const char*)k->owner->path);
 if(n+1>cap)return pick_stop(k,LIMIT);
 memcpy(out,k->owner->path,n+1);(void)pick_stop(k,STALE);return DONE;
}
