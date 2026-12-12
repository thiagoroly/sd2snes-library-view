/* Actual FW-R16 codec, unchanged, and separate LM TU. */
#include "../FW-R16/i1_adapter.c"
#include "lm_i1.h"
#include <stdlib.h>
static unsigned checks,frames,calls;
#define CHECK(e) do{if(!(e)){fprintf(stderr,"FAIL %d %s\n",__LINE__,#e);exit(1);}checks++;}while(0)
static uint8_t index_data[8192],fwback[1370],resultbuf[1434];
static size_t index_size;
static int failio;
static size_t read_index(void*x,uint32_t off,void*b,size_t n){(void)x;calls++;if(failio||off>index_size||n>index_size-off)return 0;memcpy(b,index_data+off,n);return n;}
static enum lm_availability stat_path(void*x,const uint8_t*p){(void)x;calls++;return strstr((const char*)p,"Missing")?LM_MISSING:LM_PRESENT;}
/* FW-R16 callback does not receive raw48 separately; its retained req is exact.
 * FW-R17 should pass raw + assigned directly, no reverse encoding of Query. */
static uint32_t source;
static int backend(void*ctx,const Query*q,uint8_t*out,size_t cap,size_t*n){
 I1*a=ctx;int z;
 if(q->op==5){lm_i1_stop();memset(out,0,64);out[0]='L';out[1]='B';out[2]=3;out[3]=3;out[4]=5;wr(out+8,q->token);wr(out+12,q->nonce);wr(out+16,q->ticket);wr(out+20,q->context);wr(out+32,UINT32_MAX);wr(out+36,UINT32_MAX);out[47]=3;memcpy(out+48,q->q,13);*n=64;return 1;}
 if(source!=q->ticket){source=q->ticket;z=lm_i1_start(a->wire.req,q->context,a->wire.epoch);}else z=lm_i1_step(a->wire.epoch,256,16);
 if(z!=LM_TERMINAL)return z;
 {const uint8_t*b=lm_i1_output(n);if(!b||*n>cap)return -1;memcpy(out,b,*n);}return 1;
}
static void stop_backend(void*x){(void)x;lm_i1_stop();}
static void frame(I1*a,unsigned op,unsigned off,const uint8_t*d,uint8_t*out){
 uint8_t in[12]={0};in[0]=(uint8_t)op;in[1]=a->wire.seq;wr16(in+2,off);memcpy(in+4,d,8);
 CHECK(i1_exchange(a,in,out,1,0x11223344)==(op==FENCE?2:1));frames++;
 if(op!=FENCE)CHECK(accepted(in,out));
}
static void begin_session(I1*a){
 uint8_t d[8]={0x88,0x77,0x66,0x55,'L','B','R','1'},o[12];
 memset(a,0,sizeof *a);a->wire.backing=fwback;a->wire.capacity=sizeof fwback;a->ctx=a;a->step=backend;a->stop=stop_backend;a->result=resultbuf;a->cap=sizeof resultbuf;
 source=0;CHECK(lm_i1_init(read_index,NULL,(uint32_t)index_size,stat_path,NULL,NULL,NULL,1,0x11223344,0x55667788)==LM_PENDING);frame(a,HELLO,0,d,o);
}
static void request_page(I1*a,unsigned op,unsigned limit,unsigned kind,uint32_t key,uint32_t ctx,uint32_t ticket,const char*q){
 uint8_t d[8]={0},req[48]={0},o[12];unsigned i;
 req[0]=(uint8_t)op;req[1]=(uint8_t)limit;req[3]=(uint8_t)kind;wr(req+4,a->wire.token);wr(req+8,ticket);wr(req+12,ctx);wr(req+20,key);wr(req+24,a->wire.nonce);memcpy(req+28,q,strlen(q));
 wr(d,a->wire.token);wr16(d+4,48);d[6]=1;frame(a,BEGIN,0,d,o);
 for(i=0;i<48;i+=8)frame(a,WRITE,i,req+i,o);
 wr(d,a->wire.token);wr(d+4,ticket);frame(a,COMMIT,48,d,o);
}
static size_t receive(I1*a,uint8_t*b){
 uint8_t d[8],o[12];unsigned i,n,guard=0;wr(d,a->wire.token);wr(d+4,a->wire.source);
 while(a->wire.state==BUSY){CHECK(i1_pump(a));CHECK(++guard<100000);}
 frame(a,POLL,0,d,o);frame(a,BEGIN_READ,0,d,o);n=rd16(o+4);CHECK(n<=1434);
 for(i=0;i<n;i+=8){unsigned k=n-i<8?n-i:8;frame(a,READ,i,d,o);memcpy(b+i,o+4,k);for(unsigned j=k;j<8;j++)CHECK(o[4+j]==0);}
 frame(a,END,n,d,o);return n;
}
static void load(const char*p){FILE*f=fopen(p,"rb");CHECK(f!=NULL);index_size=fread(index_data,1,sizeof index_data,f);CHECK(feof(f)&&!ferror(f));fclose(f);}
static void row_check(const uint8_t*b,unsigned i,unsigned ord,unsigned key,unsigned kind,const char*label,const char*desc){b+=64+137*i;CHECK(rd(b+128)==ord&&rd(b+132)==key&&b[136]==kind);CHECK(!strcmp((const char*)b,label)&&!strcmp((const char*)b+48,desc));CHECK(zero(b+strlen(label),48-strlen(label))&&zero(b+48+strlen(desc),80-strlen(desc)));}
int main(int argc,char**argv){
 I1 a;uint8_t b[1434],o[12],d[8],q[48]={0};size_t n;unsigned before;
 CHECK(argc==3);load(argv[1]);begin_session(&a);
 request_page(&a,1,10,0,0,0,1,"");CHECK(receive(&a,b)==612);CHECK(rd(b+20)==1&&b[5]==4&&rd(b+40)==4);
 row_check(b,0,0,0,2,"Alfa","USA");row_check(b,1,2,7,1,"Aurora","USA Rev 2");row_check(b,2,4,9,1,"Beta","USA");row_check(b,3,5,10,1,"Caf\xe9","Europe");
 request_page(&a,1,10,0,0,0,2,"Aurora");CHECK(receive(&a,b)==201);CHECK(rd(b+20)==2);
 request_page(&a,2,10,1,7,0,3,"Aurora");CHECK(receive(&a,b)==475);CHECK(rd(b+20)==3&&!memcmp(b+48,"Aurora",7));row_check(b,0,2,2,3,"Aurora","USA Rev 2");row_check(b,1,3,3,3,"Aurora JP","Japan Rev 1");row_check(b,2,1,1,3,"Aurora","USA Rev 0");
 request_page(&a,5,0,0,0,3,4,"Aurora");CHECK(receive(&a,b)==64);CHECK(!lm_i1_output(&n)&&!n);wr(d,a.wire.token);wr(d+4,a.wire.source);memset(o,0xa7,12);frame(&a,FENCE,0,d,o);for(unsigned i=0;i<12;i++)CHECK(o[i]==0xa7);
 load(argv[2]);begin_session(&a);request_page(&a,1,10,0,0,0,1,"");CHECK(receive(&a,b)==1434&&b[5]==10&&rd(b+40)==10);
 for(unsigned i=0;i<10;i++){char l[20],s[32];snprintf(l,sizeof l,"Diag %02u",i);snprintf(s,sizeof s,"Synthetic row %02u",i);row_check(b,i,i,i+1,1,l,s);}
 request_page(&a,1,10,0,0,0,2,"");CHECK(receive(&a,b)==1434);CHECK(a.wire.seq<200); /* >256 exchanges in this session */
 request_page(&a,1,10,0,0,0,3,"");CHECK(i1_pump(&a));wr(d,a.wire.token);wr(d+4,a.wire.source);frame(&a,ABORT,0,d,o);before=calls;CHECK(lm_i1_step(1,10,1)==LM_LOCK&&!lm_i1_output(&n)&&!n&&calls==before);frame(&a,FENCE,0,d,o);
 begin_session(&a);failio=1;request_page(&a,1,10,0,0,0,1,"");CHECK(receive(&a,b)==64&&b[3]==6&&b[5]==0);failio=0;lm_i1_stop();
 begin_session(&a);q[0]=1;q[1]=10;wr(q+4,a.wire.token);wr(q+8,1);wr(q+24,a.wire.nonce);CHECK(lm_i1_start(q,1,1)==LM_PENDING);while(lm_i1_step(1,256,16)==LM_PENDING){}CHECK(lm_i1_output(&n)&&n==1434);CHECK(lm_i1_start(q,1,1)==LM_LOCK&&!lm_i1_output(&n)&&!n);before=calls;CHECK(lm_i1_step(1,1,1)==LM_LOCK&&calls==before);lm_i1_stop();
 printf("PASS %u checks %u exchanges storage=%zu\n",checks,frames,lm_i1_storage_bytes());return 0;
}
