#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "adapter.c"
static unsigned checks;
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d %s\n",__LINE__,#x);exit(1);}checks++;}while(0)
static uint8_t data[8192],out[1434];
static size_t len;
static int fail_read,fail_stat;
static size_t rd(void*v,uint32_t p,void*b,size_t n){(void)v;if(fail_read||p>len||n>len-p)return 0;memcpy(b,data+p,n);return n;}
static availability st(void*v,const uint8_t*p){(void)v;if(fail_stat)return STAT_IO;return strstr((const char*)p,"Missing")?MISSING:PRESENT;}
static uint64_t now(void*v){(void)v;return (uint64_t)((double)clock()*1000000/CLOCKS_PER_SEC);}
static void req(uint8_t*q,unsigned op,unsigned limit,unsigned kind,uint32_t key,uint32_t ctx,uint32_t cur,uint32_t ticket,const char*s){memset(q,0,48);q[0]=(uint8_t)op;q[1]=(uint8_t)limit;q[3]=(uint8_t)kind;w32(q+4,0x11223344);w32(q+8,ticket);w32(q+12,ctx);w32(q+16,cur);w32(q+20,key);w32(q+24,0x55667788);memcpy(q+28,s,strlen(s));}
static result run(adapter*a){unsigned i;for(i=0;i<1000000;i++){result z=tick_i1(a,1,32,2,0);if(z!=BUSY)return z;}return LIMIT;}
static void rowcheck(unsigned i,uint32_t ord,unsigned kind,uint32_t key,const char*label,const char*desc){const uint8_t*p=out+64+i*137;CHECK(u32(p+128)==ord&&p[136]==kind&&u32(p+132)==key);CHECK(!strcmp((const char*)p,label));CHECK(!strcmp((const char*)p+48,desc));}
static void hdr(adapter*a,const uint8_t*q,unsigned ctx,unsigned count,unsigned total){CHECK(reply_i1(a)==64+137*count);CHECK(out[0]=='L'&&out[1]=='B'&&out[2]==3&&out[3]==3&&out[4]==q[0]&&out[5]==count&&out[47]==1);CHECK(u32(out+8)==u32(q+4)&&u32(out+12)==u32(q+24)&&u32(out+16)==u32(q+8)&&u32(out+20)==ctx&&u32(out+24)==u32(q+16)&&u32(out+28)==u32(q+20)&&u32(out+40)==total);CHECK(!memcmp(out+44,q+3,1)&&out[45]==q[1]&&out[46]==q[2]&&!memcmp(out+48,q+28,13));}
int main(int argc,char**argv){adapter a;uint8_t q[48];uint32_t c;FILE*f;CHECK(argc==2);f=fopen(argv[1],"rb");CHECK(f!=NULL);len=fread(data,1,sizeof data,f);CHECK(!ferror(f)&&feof(f));fclose(f);
CHECK(init_i1(&a,rd,NULL,(uint32_t)len,st,NULL,now,NULL,1,0x11223344,0x55667788,out,sizeof out));
req(q,1,10,0,0,0,0,1,"");CHECK(submit_i1(&a,q,1)==BUSY&&reply_i1(&a)==0);CHECK(run(&a)==DONE);hdr(&a,q,1,4,4);rowcheck(0,0,2,0,"Alfa","USA");rowcheck(1,2,1,7,"Aurora","USA Rev 2");rowcheck(2,4,1,9,"Beta","USA");rowcheck(3,5,1,10,"Caf\xe9","Europe");
printf("page host CPU us=%llu open=%llu scan=%llu reads=%llu bytes=%llu stat=%llu\n",(unsigned long long)a.elapsed_us,(unsigned long long)a.open_steps,(unsigned long long)a.scan_steps,(unsigned long long)(a.c.reads-a.reads0),(unsigned long long)(a.c.bytes-a.bytes0),(unsigned long long)a.stat_calls);
req(q,1,10,0,0,0,0,2,"Aurora");CHECK(submit_i1(&a,q,2)==BUSY);CHECK(run(&a)==DONE);hdr(&a,q,2,1,1);rowcheck(0,2,1,7,"Aurora","USA Rev 2");
req(q,2,10,1,7,0,0,3,"Aurora");CHECK(submit_i1(&a,q,3)==BUSY);CHECK(run(&a)==DONE);hdr(&a,q,3,3,3);rowcheck(0,2,3,2,"Aurora","USA Rev 2");rowcheck(1,3,3,3,"Aurora JP","Japan Rev 1");rowcheck(2,1,3,1,"Aurora","USA Rev 0");
req(q,3,0,3,2,3,0,4,"Aurora");CHECK(submit_i1(&a,q,3)==UNSUPPORTED);
req(q,1,2,0,0,0,0,5,"");CHECK(submit_i1(&a,q,4)==BUSY);CHECK(run(&a)==DONE);hdr(&a,q,4,2,4);CHECK(out[6]==1);c=u32(out+32);
req(q,1,2,0,0,4,c,6,"");CHECK(submit_i1(&a,q,4)==BUSY);CHECK(run(&a)==DONE);hdr(&a,q,4,2,4);rowcheck(0,4,1,9,"Beta","USA");rowcheck(1,5,1,10,"Caf\xe9","Europe");CHECK(out[6]==4);c=u32(out+36);
req(q,1,2,0,0,4,c,7,"");CHECK(submit_i1(&a,q,4)==BUSY);CHECK(run(&a)==DONE);rowcheck(0,0,2,0,"Alfa","USA");
req(q,1,10,0,0,0,0,8,"Missing");CHECK(submit_i1(&a,q,5)==BUSY);CHECK(run(&a)==DONE);hdr(&a,q,5,0,0);
req(q,1,10,0,0,0,0,9,"");fail_stat=1;CHECK(submit_i1(&a,q,6)==BUSY);CHECK(run(&a)==IO&&reply_i1(&a)==64&&out[5]==0);fail_stat=0;
req(q,1,10,0,0,0,0,10,"");fail_read=1;CHECK(submit_i1(&a,q,7)==BUSY);CHECK(run(&a)==IO&&reply_i1(&a)==64);fail_read=0;
printf("PASS %u checks adapter=%zu cache=%zu reader=%zu pipeline=%zu\n",checks,sizeof(adapter),sizeof(cache),sizeof(reader),sizeof(pipeline));return 0;}
