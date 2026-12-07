#include <stdio.h>
#include <stdlib.h>
#include "reader.c"
static unsigned checks;
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d %s\n",__LINE__,#x);exit(1);}checks++;}while(0)
static uint8_t g[89]={83,50,76,73,66,73,68,88,1,0,32,0,48,0,0,0,1,0,0,0,32,0,0,0,80,0,0,0,89,0,0,0,[32]=1,[36]=7,[70]=255,[81]='A',[82]='.',[83]='s',[84]='f',[85]='c',[87]='A'};
typedef struct{uint8_t *p;size_t n;int shortread;} mem;
static size_t rd(void *v,uint32_t p,void *b,size_t n){mem*m=v;if(p>m->n||n>m->n-p)return 0;memcpy(b,m->p+p,n);return m->shortread?n-1:n;}
static result run(reader*r){unsigned i;for(i=0;i<10000;i++){result z=tick(r,7,1,1,0);if(z!=BUSY)return z;}return LIMIT;}
int main(void){mem m={g,sizeof g,0};cache c={0};reader r;unsigned i;c.read=rd;c.ctx=&m;c.size=sizeof g;
begin(&r,&c,7,10000);CHECK(run(&r)==DONE&&r.valid&&r.grouped);CHECK(c.reads==1);CHECK(r.n==1);
for(i=0;i<sizeof g;i++){c.size=i;m.n=i;begin(&r,&c,7,10000);CHECK(run(&r)==BAD&&!r.valid);}
c.size=m.n=sizeof g;
begin(&r,&c,7,10000);CHECK(tick(&r,7,10,0,0)==BUSY&&r.steps==0);CHECK(tick(&r,7,10,1,0)==BUSY&&r.steps==10);CHECK(tick(&r,7,10,1,1)==CANCELLED&&!r.valid);CHECK(tick(&r,7,10,1,0)==CANCELLED);
begin(&r,&c,7,10000);CHECK(tick(&r,8,10,1,0)==STALE&&!r.valid);
begin(&r,&c,7,1);CHECK(run(&r)==LIMIT&&!r.valid);
m.shortread=1;begin(&r,&c,7,10000);CHECK(run(&r)==IO&&!r.valid);m.shortread=0;
g[36]=8;begin(&r,&c,7,10000);CHECK(run(&r)==BAD);g[36]=7;
g[72]=2;begin(&r,&c,7,10000);CHECK(run(&r)==UNSUPPORTED);g[72]=0;
g[87]=0;begin(&r,&c,7,10000);CHECK(run(&r)==BAD);g[87]='A';
{uint8_t v[516]={0};mem mm={v,sizeof v,0};cache cc={0};memcpy(v,g,80);v[24]=80;v[28]=4;v[29]=2;memcpy(v+80,g+80,9);v[511]=0xf0;v[512]=0x90;v[513]=0x80;v[514]=0x80;cc.read=rd;cc.ctx=&mm;cc.size=sizeof v;begin(&r,&cc,7,10000);CHECK(run(&r)==DONE);v[513]=0;begin(&r,&cc,7,10000);CHECK(run(&r)==BAD);}
printf("PASS %u checks; reader=%zu cache=%zu\n",checks,sizeof(reader),sizeof(cache));return 0;}
