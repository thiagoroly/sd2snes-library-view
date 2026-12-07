#include <stdio.h>
#include <stdlib.h>
#include "pipeline.c"
static unsigned checks;
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d %s\n",__LINE__,#x);exit(1);}checks++;}while(0)
static uint8_t data[32768];
static size_t len;
static int shortread;
static size_t rd(void*c,uint32_t p,void*b,size_t n){(void)c;if(p>len||n>len-p)return 0;memcpy(b,data+p,n);return shortread&&n?n-1:n;}
static void put(uint8_t*b,uint32_t v){unsigned i;for(i=0;i<4;i++)b[i]=(uint8_t)(v>>(8*i));}
static void fixture(unsigned n){unsigned i;uint32_t s=32+48*n,off=1;memset(data,0,sizeof data);memcpy(data,"S2LIBIDX",8);data[8]=1;data[10]=32;data[12]=48;put(data+16,n);put(data+20,32);put(data+24,s);
for(i=0;i<n;i++){uint8_t*b=data+32+48*i;char name[32];int k=snprintf(name,sizeof name,"R%03u.sfc",i);put(b,off);memcpy(data+s+off,name,(size_t)k+1);off+=(uint32_t)k+1;k=snprintf(name,sizeof name,"T%03u",i);put(b+4,off);memcpy(data+s+off,name,(size_t)k+1);off+=(uint32_t)k+1;b[38]=255;}
len=s+off;put(data+28,(uint32_t)len);}
static availability st(void*c,const uint8_t*p){int mode=*(int*)c;if(mode==2)return STAT_IO;if(mode==3)return MISSING;if(mode==1&&strstr((const char*)p,"R000"))return MISSING;return PRESENT;}
static result open_all(reader*r){unsigned i;for(i=0;i<100000;i++){result z=tick(r,7,1,1,0);if(z!=BUSY)return z;}return LIMIT;}
static result all(pipeline*p){unsigned i;for(i=0;i<1000000;i++){result z=pump(p,7,1,1,0);if(z!=BUSY)return z;}return LIMIT;}
static result perm(void*c,uint32_t i,uint32_t*out){*out=((uint32_t*)c)[i];return DONE;}
int main(void){unsigned n,i;cache c={0};reader r;pipeline p={0};int mode=0;cursor k;
c.read=rd;
for(i=0;i<4;i++){const unsigned ns[]={0,1,11,33};n=ns[i];fixture(n);c.size=(uint32_t)len;begin(&r,&c,7,100000);CHECK(open_all(&r)==DONE);{uint64_t exact=r.steps;begin(&r,&c,7,exact);CHECK(open_all(&r)==DONE);}
CHECK(start(&p,&r,7,1,NULL,0,10,100000,st,&mode,NULL,NULL,NULL)==BUSY);CHECK(all(&p)==DONE&&p.total==n&&p.count==(n<10?n:10));if(n>10){k=p.issued[p.issued_count-1];CHECK(start(&p,&r,7,1,NULL,0,10,100000,st,&mode,NULL,NULL,&k)==BUSY);CHECK(all(&p)==DONE&&p.rows[0].ordinal==10);k=p.issued[0];CHECK(k.reverse==1);CHECK(start(&p,&r,7,1,NULL,0,10,100000,st,&mode,NULL,NULL,&k)==BUSY);CHECK(all(&p)==DONE&&p.rows[0].ordinal==0);k=p.issued[0];k.anchor++;CHECK(start(&p,&r,7,1,NULL,0,10,100000,st,&mode,NULL,NULL,&k)==STALE);}}
fixture(3);put(data+64,1);put(data+112,2);put(data+160,1);c.size=(uint32_t)len;begin(&r,&c,7,100000);CHECK(open_all(&r)==DONE&&!r.grouped);CHECK(start(&p,&r,7,1,NULL,0,10,100000,st,&mode,NULL,NULL,NULL)==LIMIT);
{uint32_t ord[]={0,2,1};CHECK(start(&p,&r,7,1,NULL,0,10,100000,st,&mode,perm,ord,NULL)==BUSY);CHECK(all(&p)==DONE&&p.total==2&&p.rows[0].ordinal==0);mode=1;CHECK(start(&p,&r,7,1,NULL,0,10,100000,st,&mode,perm,ord,NULL)==BUSY);CHECK(all(&p)==DONE&&p.total==2&&p.rows[0].ordinal==1);mode=2;CHECK(start(&p,&r,7,1,NULL,0,10,100000,st,&mode,perm,ord,NULL)==BUSY);CHECK(all(&p)==IO&&p.count==0);mode=0;ord[1]=0;CHECK(start(&p,&r,7,1,NULL,0,10,100000,st,&mode,perm,ord,NULL)==BUSY);CHECK(all(&p)==BAD&&p.count==0);}
fixture(1);c.size=(uint32_t)len;begin(&r,&c,7,100000);CHECK(open_all(&r)==DONE);
CHECK(start(&p,&r,7,1,(const uint8_t*)"t000",4,10,100000,st,&mode,NULL,NULL,NULL)==BUSY);CHECK(all(&p)==DONE&&p.total==1);
CHECK(start(&p,&r,7,1,NULL,0,10,100000,st,&mode,NULL,NULL,NULL)==BUSY);CHECK(pump(&p,7,1,1,1)==CANCELLED&&p.count==0);
CHECK(start(&p,&r,7,1,NULL,0,10,100000,st,&mode,NULL,NULL,NULL)==BUSY);CHECK(pump(&p,8,1,1,0)==STALE&&p.count==0);

{unsigned j;uint8_t out[255];pick pk;fixture(256);for(j=0;j<256;j++){uint8_t*b=data+32+j*48;put(b+32,77);b[39]=1;b[38]=(uint8_t)(j%255);}
c.size=(uint32_t)len;begin(&r,&c,8,100000);while(tick(&r,8,128,2,0)==BUSY){}CHECK(r.valid);
CHECK(start_view(&p,&r,8,2,1,1,77,NULL,0,10,100000,st,&mode,NULL,NULL,NULL)==BUSY);
while(pump(&p,8,128,2,0)==BUSY){}CHECK(p.state==DONE&&p.total==256&&p.count==10&&p.rows[0].ordinal==254);
CHECK(pick_begin(&pk,&p,8,p.rows[0].ordinal,1000)==BUSY);while(pick_tick(&pk,8,1,1,0)==BUSY){}CHECK(pk.state==DONE);CHECK(pick_copy(&pk,out,sizeof out)==DONE&&!strcmp((char*)out,"R254.sfc"));CHECK(pick_copy(&pk,out,sizeof out)==STALE&&out[0]==0);
CHECK(pick_begin(&pk,&p,8,0,1000)==BAD);
CHECK(pick_begin(&pk,&p,8,254,1000)==BUSY);CHECK(pick_tick(&pk,8,1,1,1)==CANCELLED);CHECK(pick_copy(&pk,out,sizeof out)==STALE);
CHECK(pick_begin(&pk,&p,8,254,1000)==BUSY);shortread=1;CHECK(pick_tick(&pk,8,1,1,0)==IO);shortread=0;
k=p.issued[p.issued_count-1];CHECK(start_view(&p,&r,8,2,1,1,78,NULL,0,10,100000,st,&mode,NULL,NULL,&k)==STALE);
CHECK(start_view(&p,&r,8,2,1,1,77,NULL,0,10,100000,st,&mode,NULL,NULL,&k)==BUSY);while(pump(&p,8,128,2,0)==BUSY){}CHECK(p.state==DONE&&p.rows[0].ordinal==244);
k=p.issued[0];CHECK(k.reverse);CHECK(start_view(&p,&r,8,2,1,1,77,NULL,0,10,100000,st,&mode,NULL,NULL,&k)==BUSY);while(pump(&p,8,128,2,0)==BUSY){}CHECK(p.state==DONE&&p.rows[0].ordinal==254);
}

{pick pk,old;uint8_t out[255];fixture(1);c.size=(uint32_t)len;begin(&r,&c,9,100000);while(tick(&r,9,128,2,0)==BUSY){}CHECK(r.valid);
CHECK(start_view(&p,&r,9,3,1,2,0,NULL,0,10,100000,st,&mode,NULL,NULL,NULL)==BUSY);while(pump(&p,9,128,2,0)==BUSY){}CHECK(p.state==DONE&&p.count==1);
CHECK(pick_begin(&pk,&p,9,0,1000)==BUSY);CHECK(pick_copy(&pk,out,sizeof out)==STALE&&out[0]==0);
CHECK(pick_begin(&pk,&p,9,0,1000)==BUSY);while(pick_tick(&pk,9,1,1,0)==BUSY){}CHECK(pk.state==DONE);CHECK(pick_copy(&pk,out,2)==LIMIT&&out[0]==0);CHECK(pick_copy(&pk,out,sizeof out)==STALE);
CHECK(pick_begin(&pk,&p,9,0,1000)==BUSY);mode=3;while(pick_tick(&pk,9,1,1,0)==BUSY){}CHECK(pk.state==STALE);CHECK(pick_copy(&pk,out,sizeof out)==STALE&&out[0]==0);mode=0;
CHECK(pick_begin(&pk,&p,9,0,1000)==BUSY);mode=2;while(pick_tick(&pk,9,1,1,0)==BUSY){}CHECK(pk.state==IO);mode=0;
CHECK(pick_begin(&pk,&p,9,0,1000)==BUSY);put(data+64,99);while(pick_tick(&pk,9,1,1,0)==BUSY){}CHECK(pk.state==STALE);put(data+64,0);
CHECK(pick_begin(&pk,&p,9,0,1000)==BUSY);while(pick_tick(&pk,9,1,1,0)==BUSY){}CHECK(pk.state==DONE);old=pk;
CHECK(pick_begin(&pk,&p,9,0,1000)==BUSY);CHECK(pick_copy(&old,out,sizeof out)==STALE);while(pick_tick(&pk,9,1,1,0)==BUSY){}CHECK(pk.state==DONE);CHECK(pick_copy(&pk,out,sizeof out)==DONE&&!strcmp((char*)out,"R000.sfc"));
CHECK(pick_begin(&pk,&p,9,0,1000)==BUSY);while(pick_tick(&pk,9,1,1,0)==BUSY){}CHECK(pk.state==DONE);
CHECK(start_view(&p,&r,9,4,1,2,0,NULL,0,10,100000,st,&mode,NULL,NULL,NULL)==BUSY);CHECK(pick_copy(&pk,out,sizeof out)==STALE&&out[0]==0);while(pump(&p,9,128,2,0)==BUSY){}CHECK(p.state==DONE);
CHECK(pick_begin(&pk,&p,9,0,1000)==BUSY);CHECK(pick_tick(&pk,10,1,1,0)==STALE);
}
printf("PASS %u checks; row=%zu candidate=%zu pipeline=%zu pick=%zu\n",checks,sizeof(row),sizeof(candidate),sizeof(pipeline),sizeof(pick));return 0;}
