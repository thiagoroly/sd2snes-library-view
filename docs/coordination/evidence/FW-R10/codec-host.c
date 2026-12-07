/* FW-R10 host reference, UI-R09/C09. Not production firmware. */
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
enum {HELLO=0x10,BEGIN=0x11,WRITE=0x12,COMMIT=0x13,BEGIN_READ=0x14,READ=0x15,END=0x16,ABORT=0x17,POLL=0x18,FENCE=0x19,OK=0xa5,ERR=0x5a};
enum {IDLE=1,BUSY=2,DONE=3,BAD=5,STALE=7,CANCELLED=8, PAGE=1,PATH=2,CONTROL=3, QSIZE=48,HSIZE=64,MAX=1434};
typedef struct {uint8_t op,limit,sort,kind,q[13];uint32_t token,ticket,context,cursor,key,nonce;} Query;
typedef struct {bool valid;Query q;uint32_t id;} Context;
typedef struct {uint32_t epoch,token,nonce,last,source,context_id;uint8_t seq,state;bool live,writing,reading,outstanding,consumed,closing,aborted;size_t w,r,total;uint8_t req[48],reply[MAX];Query q;Context ctx[2];} Session;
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
 if(state==DONE&&q->op==3)return type==PATH&&assigned&&count==0&&flags==2&&next==UINT32_MAX&&prev==UINT32_MAX&&n==320&&path_ok(b+64,256);
 return type==CONTROL&&!count&&!flags&&next==UINT32_MAX&&prev==UINT32_MAX&&n==64&&(state==BAD||state==STALE||state==CANCELLED||state==4||state==6||state==9||state==11||(state==DONE&&q->op>=4));
}
static bool complete(Session *s,uint32_t epoch,uint32_t ticket,const uint8_t *b,size_t n){
 if(!s->live||s->aborted||s->state!=BUSY||s->epoch!=epoch||s->source!=ticket||!header_ok(b,n,&s->q,s->q.context))return false;
 memcpy(s->reply,b,n);s->total=n;s->state=b[3];return true;
}
static void envelope(uint8_t *o,const uint8_t *i,bool ok){memset(o,0,12);o[0]=ok?OK:ERR;memcpy(o+1,i+1,3);}
static bool accepted(const uint8_t *i,const uint8_t *o){return o[0]==OK&&memcmp(i+1,o+1,3)==0;}
static bool pair(const Session *s,const uint8_t *i){return rd(i+4)==s->token&&rd(i+8)==s->source&&s->source!=0;}
/* Caller supplies positive firmware compatibility and native gate; no physical proof. */
static bool exchange(Session *s,const uint8_t *i,size_t n,uint8_t *o,size_t out,uint32_t epoch,uint32_t newtoken,bool compatible){
 if(n!=12||out!=12)return false;
 /* Invalid requests leave the previous outstanding reply untouched. */unsigned op=i[0],off=rd16(i+2);
 if(op==HELLO){
  if(!compatible||s->live||s->outstanding||!epoch||epoch<s->epoch||!newtoken||newtoken<=s->token||i[1]||off||!rd(i+4)||memcmp(i+8,"LBR1",4))return false;
  *s=(Session){.epoch=epoch,.token=newtoken,.nonce=rd(i+4),.seq=1,.live=true,.state=IDLE,.outstanding=true};envelope(o,i,true);wr(o+4,s->nonce);wr(o+8,s->token);return true;
 }
 if(!s->live||epoch!=s->epoch||i[1]!=s->seq||op<BEGIN||op>FENCE)return false;
 /* A new valid command is proof previous reply consumed under cooperative UI. */
 switch(op){
 case BEGIN: if(s->writing||s->reading||s->state==BUSY||s->closing||s->aborted||off||rd(i+4)!=s->token||rd16(i+8)!=48||i[10]!=1||i[11])return false;s->writing=true;s->w=0;memset(s->req,0,48);break;
 case WRITE: if(!s->writing||off!=s->w||s->w>=48)return false;memcpy(s->req+s->w,i+4,8);s->w+=8;break;
 case COMMIT:{Query q;if(!s->writing||off!=48||s->w!=48||!decode(s->req,48,&q)||q.token!=s->token||q.nonce!=s->nonce||q.ticket<=s->last||rd(i+4)!=q.token||rd(i+8)!=q.ticket)return false;
  if(q.op<=2){unsigned k=q.op-1;if(q.context){if(!same_context(&s->ctx[k],&q))return false;}else{if(s->context_id==UINT32_MAX)return false;q.context=++s->context_id;s->ctx[k]=(Context){.valid=true,.q=q,.id=q.context};if(k==0)s->ctx[1].valid=false;}}
  else if(q.op==3){if(!s->consumed||s->q.op!=2||s->state!=DONE||s->reply[47]!=PAGE||q.context!=s->q.context||memcmp(q.q,s->q.q,13))return false;bool found=false;for(unsigned j=0;j<s->reply[5];j++)if(rd(s->reply+64+j*137+128)==q.key)found=true;if(!found)return false;}
  else if(q.op==4)return false; /* BUSY cancellation uses ABORT */
  else if(!s->consumed||q.context!=s->q.context||memcmp(q.q,s->q.q,13))return false;
  s->q=q;s->last=q.ticket;s->source=q.ticket;s->writing=false;s->consumed=false;s->state=BUSY;s->total=0;break;}
 case POLL: if(off||!pair(s,i)||s->writing||s->reading)return false;break;
 case BEGIN_READ: if(off||!pair(s,i)||s->writing||s->reading||s->consumed||s->state==BUSY||!s->total)return false;s->reading=true;s->r=0;break;
 case READ: if(!s->reading||!pair(s,i)||off!=s->r||s->r>=s->total)return false;break;
 case END: if(!s->reading||!pair(s,i)||off!=s->total||s->r!=s->total)return false;s->reading=false;s->consumed=true;if(s->q.op==5)s->closing=true;break;
 case ABORT: if(off||rd(i+4)!=s->token||rd(i+8)!=s->source)return false;s->writing=false;s->reading=false;s->consumed=false;s->aborted=true;s->state=CANCELLED;s->total=0;break;
 case FENCE: if(off||rd(i+4)!=s->token||rd(i+8)!=s->source||s->writing||s->reading||(!s->closing&&!s->aborted))return false;s->outstanding=false;s->live=false;/* one-way, no reply publication in hardware */return true;
 default:return false;
 }
 envelope(o,i,true);
 if(op==BEGIN||op==END)memcpy(o+4,i+4,8);
 if(op==COMMIT||op==POLL){wr(o+4,s->source);o[8]=s->state;}
 if(op==BEGIN_READ){wr16(o+4,(unsigned)s->total);o[6]=s->reply[47];wr(o+8,s->source);}
 if(op==READ){size_t k=s->total-s->r;if(k>8)k=8;memcpy(o+4,s->reply+s->r,k);s->r+=k;}
 s->seq++;s->outstanding=true;return true;
}
static unsigned checks;
#define C(x) do{if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);return 1;}checks++;}while(0)
static void cmd(uint8_t *i,unsigned op,unsigned seq,unsigned off,uint32_t a,uint32_t b){memset(i,0,12);i[0]=(uint8_t)op;i[1]=(uint8_t)seq;wr16(i+2,off);wr(i+4,a);wr(i+8,b);}
int main(void){
 Session s={0};uint8_t i[12],o[12],q[48]={0},b[201]={0};uint32_t token=0x11223344,nonce=0x55667788,ticket=0x01020304;
 cmd(i,HELLO,0,0,nonce,0x3152424c);C(!exchange(&s,i,12,o,12,1,token,false));C(exchange(&s,i,12,o,12,1,token,true));C(accepted(i,o));C(!accepted(i,i));C(rd(o+4)==nonce&&rd(o+8)==token);
 cmd(i,BEGIN,1,0,token,0x10030);C(exchange(&s,i,12,o,12,1,0,true));C(!exchange(&s,i,12,o,12,1,0,true));
 q[0]=1;q[1]=10;wr(q+4,token);wr(q+8,ticket);wr(q+24,nonce);memcpy(q+28,"Mario",5);
 for(unsigned j=0;j<6;j++){cmd(i,WRITE,2+j,8*j,0,0);memcpy(i+4,q+8*j,8);C(exchange(&s,i,12,o,12,1,0,true));}
 cmd(i,COMMIT,8,48,token,ticket);C(exchange(&s,i,12,o,12,1,0,true));C(o[8]==BUSY);C(!exchange(&s,i,12,o,12,1,0,true));
 b[0]='L';b[1]='B';b[2]=3;b[3]=DONE;b[4]=1;b[5]=1;wr(b+8,token);wr(b+12,nonce);wr(b+16,ticket);wr(b+20,1);wr(b+32,UINT32_MAX);wr(b+36,UINT32_MAX);wr(b+40,1);b[45]=10;b[47]=PAGE;memcpy(b+48,"Mario",5);b[64]='M';wr(b+64+132,7);b[200]=1;
 C(!complete(&s,2,ticket,b,201));b[20]=2;C(!complete(&s,1,ticket,b,201));b[20]=1;C(complete(&s,1,ticket,b,201));C(!complete(&s,1,ticket,b,201));
 cmd(i,BEGIN_READ,9,0,token,ticket);C(exchange(&s,i,12,o,12,1,0,true));C(rd16(o+4)==201);
 for(unsigned j=0;j<26;j++){cmd(i,READ,10+j,8*j,token,ticket);C(exchange(&s,i,12,o,12,1,0,true));C(accepted(i,o));size_t len=201-8*j;if(len>8)len=8;C(!memcmp(o+4,b+8*j,len));C(zero(o+4+len,8-len));}
 cmd(i,END,36,201,token,ticket);C(exchange(&s,i,12,o,12,1,0,true));C(s.consumed&&s.outstanding);
 cmd(i,ABORT,37,0,token,ticket);C(exchange(&s,i,12,o,12,1,0,true));C(s.aborted&&s.outstanding);
 cmd(i,FENCE,38,0,token,ticket);C(exchange(&s,i,12,o,12,1,0,true));C(!s.live&&!s.outstanding);
 uint8_t p[256]={0};memcpy(p,"/a/../x",7);C(!path_ok(p,256));memset(p,0,256);memcpy(p,"/a/x.sfc",8);C(path_ok(p,256));C(!path_ok(p,255));
 printf("PASS %u checks\n",checks);return 0;
}
