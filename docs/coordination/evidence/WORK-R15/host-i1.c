/* Link latest FW wire, bridge and public LM TU separately. */
#include "client-reference.c"
#include "i1_backend.h"
#include "i1_storage.h"
#include <stdio.h>
#include <stdlib.h>

#define CHECK(e) do { if(!(e)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e);exit(1);} }while(0)
static const uint32_t epoch=17, token=0xabc01234, nonce=0x87654321;
static uint8_t data[8192];
static size_t length;
static unsigned calls, closes, exchanges, wraps, opened, open_error, fail_read;
static int rejected, wrong_epoch, bad_pick, hold_pump;

int i1_storage_open(uint32_t *size){
 CHECK(!opened);
 if(open_error)return (int)open_error;
 opened=1;*size=(uint32_t)length;return 0;
}
void i1_storage_close(void){if(opened){opened=0;closes++;}}
size_t i1_storage_read(void *ctx,uint32_t offset,void *buf,size_t size){
 (void)ctx;CHECK(opened);calls++;
 if(fail_read||offset>length||size>length-offset)return 0;
 memcpy(buf,data+offset,size);return size;
}
enum lm_availability i1_storage_stat(void *ctx,const uint8_t *path){
 (void)ctx;CHECK(opened);calls++;
 return strstr((const char *)path,"Missing")?LM_MISSING:LM_PRESENT;
}
static int io(void *ctx,const uint8_t *in,uint8_t *out,int fence){
 unsigned *next=ctx;
 uint8_t actual[12],r[12], expected[12]={0xa5,in[1],in[2],in[3]};
 memset(r,0xa7,sizeof r);
 memcpy(actual,in,sizeof actual);
 if(bad_pick&&in[0]==0x12&&!in[2]&&!in[3]){
   actual[4]=3; actual[5]=0; actual[7]=3;
 }
 CHECK(in[1]==(uint8_t)*next);exchanges++;
 int result=i1_wire_exchange(actual,r,epoch+(unsigned)wrong_epoch,token);
 if(!result){rejected++;return 0;}
 if(fence){
   CHECK(!out&&result==2&&in[0]==0x19);
   for(unsigned i=0;i<12;i++)CHECK(r[i]==0xa7);
   return 1;
 }
 CHECK(result==1);
 if(in[0]==0x10){w32(expected+4,nonce);w32(expected+8,token);}
 if(in[0]==0x11||in[0]==0x16||in[0]==0x17)memcpy(expected+4,in+4,8);
 if(in[0]==0x13||in[0]==0x18){
   w32(expected+4,u32(in+8));
   CHECK(r[8]>=2&&r[8]<=11);
   expected[8]=r[8];
 }
 if(in[0]==0x14||in[0]==0x15)memcpy(expected+4,r+4,8); /* payload checked independently below */
 CHECK(!memcmp(expected,r,12));
 memcpy(out,r,12);
 if((++*next&255u)==0)wraps++;
 if(!hold_pump)CHECK(i1_wire_pump());
 return 1;
}
static void load(const char *path){
 FILE *f=fopen(path,"rb");CHECK(f);
 length=fread(data,1,sizeof data,f);
 CHECK(feof(f)&&!ferror(f));CHECK(!fclose(f));
}
static void start(ui *s,unsigned *seq){
 *seq=0;
 *s=(ui){.io=io,.ctx=seq,.nonce=nonce};
 i1_wire_init();CHECK(hello(s)&&s->token==token);
}
static void row(uint8_t *r,const char *label,const char *desc,unsigned ord,unsigned key,unsigned kind){
 memcpy(r,label,strlen(label));memcpy(r+48,desc,strlen(desc));
 w32(r+128,ord);w32(r+132,key);r[136]=(uint8_t)kind;
}
static void verify_page(ui *s,unsigned n,unsigned context){
 uint8_t e[1434]={76,66,3,3,1,(uint8_t)n};
 w32(e+8,token);w32(e+12,nonce);w32(e+16,s->ticket);w32(e+20,context);
 memset(e+32,0xff,8);w32(e+40,n);e[45]=10;e[47]=1;
 if(n==4){
   row(e+64,"Alfa","USA",0,0,2);
   row(e+201,"Aurora","USA Rev 2",2,7,1);
   row(e+338,"Beta","USA",4,9,1);
   row(e+475,"Caf\xe9","Europe",5,10,1);
 }else{
   for(unsigned i=0;i<n;i++){
     char l[32],d[32];
     snprintf(l,sizeof l,"Diag %02u",i);snprintf(d,sizeof d,"Synthetic row %02u",i);
     row(e+64+i*137,l,d,i,i+1,1);
   }
 }
 size_t size=64+n*137;
 CHECK(s->count==n&&s->size==size&&s->context==context);
 CHECK(!memcmp(e,s->page,size)&&crc32_ui(e,size)==s->crc);
 printf("PASS %u rows/%zu bytes CRC=%08x ticket=%u ctx=%u\n",n,size,s->crc,s->ticket,s->context);
}
static void close_and_fence(ui *s){
 CHECK(job(s,1)==1&&s->size==64&&s->page[4]==5&&s->state==3);
 CHECK(!opened&&finish(s));
 unsigned before=calls;
 CHECK(i1_wire_pump());i1_wire_stop();CHECK(calls==before);
}
int main(int argc,char **argv){
 ui s;unsigned seq,before;
 CHECK(argc==3);load(argv[1]);start(&s,&seq);
 CHECK(job(&s,0)==1);verify_page(&s,4,1);close_and_fence(&s);
 load(argv[2]);start(&s,&seq);
 CHECK(job(&s,0)==1);verify_page(&s,10,1);
 CHECK(job(&s,0)==1);verify_page(&s,10,2);
 CHECK(seq>256&&wraps==1);close_and_fence(&s);
 for(open_error=4;open_error<=6;open_error++){
   start(&s,&seq);before=calls;CHECK(job(&s,0)==2&&s.state==open_error&&s.size==64);
   CHECK(calls==before);close_and_fence(&s);
 }
 open_error=0;fail_read=1;
 start(&s,&seq);CHECK(job(&s,0)==2&&s.state==6);close_and_fence(&s);fail_read=0;
 start(&s,&seq);CHECK(job(&s,0)==1);s.ticket=0;CHECK(!job(&s,0)&&!opened);
 start(&s,&seq);bad_pick=1;CHECK(!job(&s,0)&&!opened);bad_pick=0;
 start(&s,&seq);wrong_epoch=1;CHECK(!job(&s,0)&&!opened);wrong_epoch=0;
 start(&s,&seq);
 hold_pump=1;
 uint8_t p[8]={0};
 w32(p,token);p[4]=48;p[6]=1;CHECK(x(&s,0x11,0,p,0));
 memset(p,0,sizeof p);w32(p,token);before=calls;
 CHECK(x(&s,0x17,0,p,0)&&!opened&&finish(&s)&&calls==before);
 i1_wire_stop();
 start(&s,&seq);
 uint8_t q[48]={1,10};
 w32(q+4,token);w32(q+8,1);w32(q+24,nonce);
 memset(p,0,sizeof p);w32(p,token);p[4]=48;p[6]=1;
 CHECK(x(&s,0x11,0,p,0));
 for(unsigned off=0;off<48;off+=8)CHECK(x(&s,0x12,off,q+off,0));
 s.ticket=1;pair(&s,p);CHECK(x(&s,0x13,48,p,0)&&s.rep[8]==2);
 CHECK(i1_wire_pump());
 size_t pending;
 CHECK(!lm_i1_output(&pending)&&!pending);
 before=calls;
 CHECK(x(&s,0x17,0,p,0)&&!opened&&finish(&s)&&calls==before);
 uint8_t untouched[12];
 memset(untouched,0xa7,sizeof untouched);
 CHECK(!i1_wire_exchange(s.req,untouched,epoch,token)&&i1_wire_pump()&&calls==before);
 for(unsigned i=0;i<12;i++)CHECK(untouched[i]==0xa7);
 CHECK(rejected==3&&closes==8);
 printf("PASS %u exchanges, %u sequence wrap, %u simulated handle closes; errors/abort/revocation/FENCE\n",exchanges,wraps,closes);
}
