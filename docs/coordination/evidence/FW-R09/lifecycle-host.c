/* FW-R09 targeted regression corrections. Earlier evidence unchanged. */
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "../FW-R05/library_abi_candidate.h"
enum { SRC_TICKET=180, ECHO_SRC=184, ROW_TEXT=0, ROW_DESC=48, ROW_ORD=208, ROW_GROUP=212, ROW_KIND=221, ROW_PATH=256, ROW_DESC_MVP=80 };
_Static_assert(ECHO_SRC+4<=LB_BYTES,"candidate fields");
_Static_assert(ROW_PATH+256==LB_STRIDE,"row");
typedef struct {uint32_t token,nonce,ticket,source,context,lease; unsigned op,seq,count,flags,limit; } Msg;
typedef struct {uint32_t token,nonce,last,source,grant,stage,context; unsigned job_op; bool live,busy,ready,leased,used,pending,closed; } Session;
static bool u32(uint64_t x){return x<=UINT32_MAX;}
static uint32_t get(const uint8_t *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static void put(uint8_t *p,uint32_t x){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(x>>(i*8));}
static bool open_session(Session *s,uint32_t token,uint32_t nonce){if(!token||!nonce||s->live||s->leased||s->stage||s->pending||token<=s->token)return false;*s=(Session){.token=token,.nonce=nonce,.live=true};return true;}
static bool identity(const Session *s,const Msg *m){return s->live&&m->token==s->token&&m->nonce==s->nonce&&s->last!=UINT32_MAX&&m->ticket==s->last+1&&m->seq==(m->ticket&255)&&m->op>=1&&m->op<=7;}
static bool page(unsigned count,unsigned limit,unsigned flags,uint64_t next,uint64_t prev,uint64_t total){
 return limit>0&&limit<=32&&count<=limit&&!(flags&~5u)&&u32(next)&&u32(prev)&&u32(total)&&((next!=LB_UNKNOWN)==!!(flags&1))&&((prev!=LB_UNKNOWN)==!!(flags&4))&&(count||!flags)&&(total==LB_UNKNOWN||total>=count);
}
static bool request(Session *s,const Msg *m){
 if(!identity(s,m))return false;
 switch(m->op){
 case LB_CANCEL: if(!s->busy||s->leased)return false;s->busy=false;s->job_op=0;s->ready=false;break;
 case LB_ACQUIRE: if(s->busy||!s->ready||s->leased||s->used||s->pending||m->context!=s->context||m->source!=s->source||!m->source||m->lease)return false;s->leased=true;s->used=true;s->grant=m->ticket;break;
 case LB_RELEASE_LEASE: if(!s->leased||m->context!=s->context||m->lease!=s->grant||m->source!=s->source)return false;s->leased=false;s->grant=0;s->ready=false;if(s->pending){s->live=false;s->stage=0;s->pending=false;}break;
 case LB_CLOSE: if(s->busy||s->leased||s->pending)return false;if(s->stage&&(!s->used||s->ready||m->source!=s->stage||m->context!=s->context))return false;s->live=false;s->closed=true;s->ready=false;break;
 case LB_TITLES: case LB_RELEASES: case LB_PICK:
 if(s->busy||s->leased||s->pending||!m->context||m->limit<1||m->limit>32||m->source||m->lease)return false;
 s->busy=true;s->job_op=m->op;s->context=m->context;s->ready=false;s->used=false;s->stage=0;break;
 default:return false;
 }
 s->last=m->ticket;return true;
}
static bool finish(Session *s,uint32_t token,uint32_t ticket,bool pick){if(!s->live||!s->busy||s->pending||s->token!=token||s->last!=ticket||pick!=(s->job_op==LB_PICK))return false;s->busy=false;s->job_op=0;s->ready=true;s->source=ticket;s->stage=pick?ticket:0;return true;}
static bool revoke(Session *s,bool quiescent){if(s->leased&&!quiescent){s->pending=true;return false;}s->live=false;s->busy=false;s->ready=false;s->leased=false;s->pending=false;s->closed=false;s->stage=0;s->grant=0;return true;}
static bool consume(Session *s,uint32_t token,uint32_t ticket){if(s->live||!s->closed||!ticket||s->token!=token||s->stage!=ticket)return false;s->stage=0;s->closed=false;return true;}
/* Conservative CP1252 lexical policy, not FatFs canonical identity. */
static bool path_ok(const uint8_t *p,size_t n){
 if(n!=256||p[0]!='/'||!p[1])return false;
 size_t i=1,start=1; unsigned depth=0;
 for(;i<n;i++){
  unsigned c=p[i];
  if(c=='/'||c==0){
   size_t len=i-start;
   if(!len||p[i-1]=='.'||p[i-1]==' '||++depth>25)return false;
   if(depth==1&&len==7){const char *sys="sd2snes";bool same=true;for(size_t j=0;j<len;j++){unsigned x=p[start+j];if(x>='A'&&x<='Z')x+=32;if(x!=(unsigned char)sys[j])same=false;}if(same)return false;}
   if(c==0){for(size_t j=i+1;j<n;j++)if(p[j])return false;return true;}
   start=i+1;
  }else if(c<32||c==127||c==0x81||c==0x8d||c==0x8f||c==0x90||c==0x9d||strchr("\\:*?\"<>|",(int)c))return false;
 }
 return false;
}
static bool row(const uint8_t *r,size_t n,unsigned view){if(n!=512||!memchr(r,0,48)||!memchr(r+48,0,80))return false;unsigned k=r[ROW_KIND];uint32_t g=get(r+ROW_GROUP);if(view==LB_TITLES)return ((k==LB_GROUP&&g)||(k==LB_SINGLE&&!g))&&!r[ROW_PATH];return view==LB_RELEASES&&k==LB_RELEASE&&path_ok(r+ROW_PATH,256);}
static bool echo(const uint8_t *b,size_t n,const Msg *m){return n==256&&b[0]=='L'&&b[1]=='B'&&b[2]==2&&b[31]==1&&b[4]==m->seq&&b[132]==m->op&&get(b+8)==m->token&&get(b+128)==m->nonce&&get(b+144)==m->ticket&&get(b+168)==m->context&&get(b+ECHO_SRC)==m->source;}
static unsigned checks;
#define C(x) do{if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);return 1;}checks++;}while(0)
int main(void){
 Session s={0};C(!open_session(&s,0,1));C(open_session(&s,1,2));C(!open_session(&s,2,2));
 Msg m={.token=1,.nonce=2,.ticket=1,.seq=1,.op=LB_CANCEL,.context=3,.limit=10};C(!request(&s,&m));
 m.op=LB_TITLES;C(request(&s,&m));C(!finish(&s,2,1,false));C(!finish(&s,1,1,true));C(finish(&s,1,1,false));
 m.ticket=2;m.seq=2;m.op=LB_ACQUIRE;m.source=9;C(!request(&s,&m));m.source=1;m.context=4;C(!request(&s,&m));m.context=3;C(request(&s,&m));C(!revoke(&s,false));
 m.ticket=3;m.seq=3;m.op=LB_RELEASE_LEASE;m.lease=9;C(!request(&s,&m));m.lease=2;m.context=4;C(!request(&s,&m));m.context=3;C(request(&s,&m));C(!s.live);C(!finish(&s,1,1,false));C(!open_session(&s,1,2));C(open_session(&s,2,3));
 m=(Msg){.token=2,.nonce=3,.ticket=1,.seq=1,.op=LB_PICK,.context=3,.limit=10};C(request(&s,&m));C(!finish(&s,2,1,false));C(finish(&s,2,1,true));
 m.ticket=2;m.seq=2;m.op=LB_CLOSE;m.source=1;C(!request(&s,&m));m.op=LB_ACQUIRE;C(request(&s,&m));
 m.ticket=3;m.seq=3;m.op=LB_RELEASE_LEASE;m.lease=2;C(request(&s,&m));m.ticket=4;m.seq=4;m.op=LB_ACQUIRE;m.lease=0;C(!request(&s,&m));m.op=LB_CLOSE;C(request(&s,&m));C(consume(&s,2,1));C(!consume(&s,2,1));C(!open_session(&s,1,2));
 C(page(10,10,1,1,LB_UNKNOWN,20));C(!page(11,10,1,1,LB_UNKNOWN,20));C(!page(0,10,1,1,LB_UNKNOWN,20));C(!page(1,10,1,UINT64_C(4294967296),LB_UNKNOWN,20));C(!page(1,10,0,LB_UNKNOWN,LB_UNKNOWN,0));
 uint8_t r[512]={0};r[ROW_KIND]=LB_GROUP;put(r+ROW_GROUP,1);C(row(r,512,LB_TITLES));C(!row(r,511,LB_TITLES));memset(r+48,'x',80);C(!row(r,512,LB_TITLES));r[127]=0;C(row(r,512,LB_TITLES));
 r[ROW_KIND]=LB_RELEASE;memcpy(r+ROW_PATH,"/a/../x.sfc",12);C(!row(r,512,LB_RELEASES));memset(r+ROW_PATH,0,256);memcpy(r+ROW_PATH,"/a/x.sfc",9);C(row(r,512,LB_RELEASES));C(!path_ok(r+ROW_PATH,255));memset(r+ROW_PATH,0,256);memcpy(r+ROW_PATH,"/SD2SNES/x.sfc",15);C(!row(r,512,LB_RELEASES));memset(r+ROW_PATH,0,256);memcpy(r+ROW_PATH,"/a//x.sfc",10);C(!row(r,512,LB_RELEASES));memset(r+ROW_PATH,'a',256);r[ROW_PATH]='/';r[511]=0;C(path_ok(r+ROW_PATH,256));r[511]='a';C(!path_ok(r+ROW_PATH,256));
 uint8_t b[256]={0};b[0]='L';b[1]='B';b[2]=2;b[31]=1;b[4]=m.seq;b[132]=m.op;put(b+8,m.token);put(b+128,m.nonce);put(b+144,m.ticket);put(b+168,m.context);put(b+ECHO_SRC,m.source);C(echo(b,256,&m));b[ECHO_SRC]^=1;C(!echo(b,256,&m));C(!echo(b,255,&m));
 printf("PASS %u checks\n",checks);return 0;
}
