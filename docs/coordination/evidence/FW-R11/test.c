/* Host test only; no intermediate Session preseed. */
#include "codec.c"
static unsigned checks;
#define C(x) do{if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);return 1;}checks++;}while(0)
static void cmd(uint8_t *i,unsigned op,unsigned seq,unsigned off,uint32_t a,uint32_t b){memset(i,0,12);i[0]=(uint8_t)op;i[1]=(uint8_t)seq;wr16(i+2,off);wr(i+4,a);wr(i+8,b);}
static bool send(Session*s,unsigned op,unsigned off,uint32_t a,uint32_t b,uint8_t *o){
 uint8_t i[12];cmd(i,op,s->seq,off,a,b);return exchange(s,i,12,o,12,s->epoch,0,true);
}
static bool hello(Session*s,uint32_t epoch,uint32_t token){uint8_t i[12],o[12];cmd(i,HELLO,0,0,0x55667788,0x3152424c);return exchange(s,i,12,o,12,epoch,token,true)&&accepted(i,o)&&rd(o+8)==token;}
static bool submit(Session*s,unsigned op,unsigned kind,unsigned limit,uint32_t ticket,uint32_t context,uint32_t key){
 uint8_t q[48]={0},i[12],o[12];q[0]=(uint8_t)op;q[1]=(uint8_t)limit;q[3]=(uint8_t)kind;wr(q+4,s->token);wr(q+8,ticket);wr(q+12,context);wr(q+20,key);wr(q+24,s->nonce);
 if(!send(s,BEGIN,0,s->token,0x10030,o))return false;
 for(unsigned j=0;j<6;j++){cmd(i,WRITE,s->seq,8*j,0,0);memcpy(i+4,q+8*j,8);if(!exchange(s,i,12,o,12,s->epoch,0,true)||!accepted(i,o))return false;}
 return send(s,COMMIT,48,s->token,ticket,o)&&o[8]==BUSY;
}
/* Fixture header assembled independently of codec decode; explicit expected context. */
static void fixture(uint8_t*b,size_t n,unsigned op,unsigned kind,unsigned limit,uint32_t token,uint32_t ticket,uint32_t ctx,uint32_t key,unsigned count,unsigned type){
 memset(b,0,n);b[0]='L';b[1]='B';b[2]=3;b[3]=DONE;b[4]=(uint8_t)op;b[5]=(uint8_t)count;b[6]=type==PATH?2:0;wr(b+8,token);wr(b+12,0x55667788);wr(b+16,ticket);wr(b+20,ctx);wr(b+28,key);wr(b+32,UINT32_MAX);wr(b+36,UINT32_MAX);wr(b+40,count);b[44]=(uint8_t)kind;b[45]=(uint8_t)limit;b[47]=(uint8_t)type;
}
static bool drain(Session*s,const uint8_t*b,size_t n){
 uint8_t o[12];if(!send(s,POLL,0,s->token,s->source,o)||o[8]!=DONE)return false;
 if(!send(s,BEGIN_READ,0,s->token,s->source,o)||rd16(o+4)!=n||o[6]!=b[47]||rd(o+8)!=s->source)return false;
 for(size_t j=0;j<n;j+=8){size_t k=n-j;if(k>8)k=8;if(!send(s,READ,(unsigned)j,s->token,s->source,o)||memcmp(o+4,b+j,k)||!zero(o+4+k,8-k))return false;}
 return send(s,END,(unsigned)n,s->token,s->source,o)&&rd(o+4)==s->token&&rd(o+8)==s->source;
}
int main(void){
 uint8_t backing[1370]={0},b[320],o[12],path[256]={0};Session s={.backing=backing,.capacity=sizeof backing};
 memcpy(path,"/roms/Mario.sfc",15);
 C(hello(&s,1,100));C(submit(&s,1,0,10,1,0,0));C(s.q.context==1);
 fixture(b,201,1,0,10,100,1,1,0,1,PAGE);b[64]='M';wr(b+192,12);wr(b+196,7);b[200]=1;
 C(complete(&s,1,1,b,201));C(drain(&s,b,201));
 C(submit(&s,2,1,10,2,0,7));C(s.q.context==2);
 fixture(b,201,2,1,10,100,2,2,7,1,PAGE);b[64]='R';wr(b+192,12);wr(b+196,12);b[200]=3;
 C(complete(&s,1,2,b,201));C(drain(&s,b,201));
 C(submit(&s,3,3,0,3,2,12));fixture(b,320,3,3,0,100,3,2,12,0,PATH);memcpy(b+64,path,256);
 C(!complete(&s,2,3,b,320));b[65]='.';b[66]='.';b[67]='/';C(!complete(&s,1,3,b,320));memcpy(b+64,path,256);
 C(complete(&s,1,3,b,320));C(drain(&s,b,320));C(s.stage);
 C(!restore_once(&s,1,100,2,3,12,path,256));
 C(submit(&s,5,0,0,4,2,0));fixture(b,64,5,0,0,100,4,2,0,0,CONTROL);
 C(complete(&s,1,4,b,64));C(drain(&s,b,64));memset(o,0xa7,12);C(send(&s,FENCE,0,100,4,o));for(unsigned j=0;j<12;j++)C(o[j]==0xa7);
 C(!restore_once(&s,2,100,2,3,12,path,256));C(!restore_once(&s,1,100,1,3,12,path,256));C(!restore_once(&s,1,100,2,4,12,path,256));C(!restore_once(&s,1,100,2,3,13,path,256));
 path[6]='X';C(!restore_once(&s,1,100,2,3,12,path,256));path[6]='M';C(restore_once(&s,1,100,2,3,12,path,256));C(!restore_once(&s,1,100,2,3,12,path,256));
 for(unsigned mode=0;mode<3;mode++){
  C(hello(&s,2+mode,101+mode));
  if(mode==1){C(send(&s,BEGIN,0,s.token,0x10030,o));C(send(&s,WRITE,0,0,0,o));}
  if(mode==2)C(submit(&s,1,0,10,1,0,0));
  uint32_t source=s.source;C(send(&s,ABORT,0,s.token,source,o));C(rd(o+4)==s.token&&rd(o+8)==source);
  C(!complete(&s,s.epoch,source,b,64));C(send(&s,FENCE,0,s.token,source,o));C(!s.stage&&!s.live);
 }
 printf("PASS %u checks; Session=%zu backing=%zu\n",checks,sizeof s,sizeof backing);return 0;
}
