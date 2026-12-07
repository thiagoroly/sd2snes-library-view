#define main author_main
#include "test.c"
#undef main

static void finish_open(reader *r){
 while(tick(r,9,128,2,0)==BUSY){}
 CHECK(r->valid);
}
static void singleton(pipeline *p,reader*r,int *mode,uint32_t context){
 CHECK(start_view(p,r,9,context,1,2,0,NULL,0,10,100000,st,mode,NULL,NULL,NULL)==BUSY);
 while(pump(p,9,128,2,0)==BUSY){}
 CHECK(p->state==DONE&&p->count==1);
}
static void selected(pick *k,pipeline *p){
 CHECK(pick_begin(k,p,9,0,1000)==BUSY);
 while(pick_tick(k,9,1,1,0)==BUSY){}
 CHECK(k->state==DONE);
}
int main(void){
 cache c={.read=rd};reader r;pipeline p={0};pick k,old;int mode=0;uint8_t out[255];
 fixture(1);c.size=len;begin(&r,&c,9,100000);finish_open(&r);
 singleton(&p,&r,&mode,3);
 CHECK(start_view(&p,&r,9,3,1,2,0,(const uint8_t*)"Mario",5,10,100000,st,&mode,NULL,NULL,NULL)==BAD);
 CHECK(pick_begin(&k,&p,9,0,1000)==BUSY);
 CHECK(pick_copy(&k,out,sizeof out)==STALE);
 CHECK(pick_tick(&k,9,1,1,0)==STALE);
 selected(&k,&p);CHECK(pick_copy(&k,out,2)==LIMIT&&out[0]==0);
 CHECK(pick_copy(&k,out,sizeof out)==STALE);
 selected(&k,&p);old=k;selected(&k,&p);
 CHECK(pick_copy(&old,out,sizeof out)==STALE);
 CHECK(pick_copy(&k,out,sizeof out)==DONE&&!strcmp((char*)out,"R000.sfc"));
 CHECK(pick_copy(&k,out,sizeof out)==STALE);
 selected(&k,&p);
 CHECK(start_view(&p,&r,9,4,1,2,0,NULL,0,0,100000,st,&mode,NULL,NULL,NULL)==BAD);
 CHECK(pick_copy(&k,out,sizeof out)==DONE);
 puts("observed invalid start preserves prior stage");
 selected(&k,&p);singleton(&p,&r,&mode,4);CHECK(pick_copy(&k,out,sizeof out)==STALE);
 selected(&k,&p);p.context=5;CHECK(pick_copy(&k,out,sizeof out)==STALE);p.context=4;
 selected(&k,&p);CHECK(pick_copy(&k,p.path,sizeof p.path)==DONE&&p.path[0]==0);
 puts("observed exact scratch alias loses path; explicit caller precondition");
 for(int m=2;m<=3;m++){
   mode=0;CHECK(pick_begin(&k,&p,9,0,1000)==BUSY);mode=m;
   while(pick_tick(&k,9,1,1,0)==BUSY){}
   CHECK(k.state==(m==2?IO:STALE));
 }
 mode=0;CHECK(pick_begin(&k,&p,9,0,1000)==BUSY);
 put(data+64,99);while(pick_tick(&k,9,1,1,0)==BUSY){}
 CHECK(k.state==STALE);put(data+64,0);
 CHECK(pick_begin(&k,&p,9,0,1000)==BUSY);
 data[70]=1;while(pick_tick(&k,9,1,1,0)==BUSY){}
 CHECK(k.state==STALE);data[70]=255;
 printf("PASS %u checks sizeof cache=%zu reader=%zu pipeline=%zu pick=%zu row=%zu cursor=%zu\n",checks,sizeof c,sizeof r,sizeof p,sizeof k,sizeof(row),sizeof(cursor));
 return 0;
}
