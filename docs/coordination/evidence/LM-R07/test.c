#include <stdio.h>
#include <stdlib.h>
#include "parser.c"
static unsigned checks;
#define CHECK(e) do {if(!(e)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#e);exit(1);}checks++;}while(0)
static uint8_t g0[]={0x53,0x32,0x4c,0x49,0x42,0x49,0x44,0x58,1,0,32,0,48,0,0,0,0,0,0,0,32,0,0,0,32,0,0,0,33,0,0,0,0};
static uint8_t g1[89]={0x53,0x32,0x4c,0x49,0x42,0x49,0x44,0x58,1,0,32,0,48,0,0,0,1,0,0,0,32,0,0,0,80,0,0,0,89,0,0,0,[32]=1,[36]=7,[70]=255,[81]='A',[82]='.',[83]='s',[84]='f',[85]='c',[87]='A'};
typedef struct {const uint8_t *p;size_t n;int fail;} mem;
static size_t readmem(void *ctx,uint32_t p,void *b,size_t n){mem *m=ctx;if(m->fail||p>m->n||n>m->n-p)return 0;memcpy(b,m->p+p,n);return n;}
static index_t make(mem *m,uint64_t budget){index_t x={0};x.read=readmem;x.ctx=m;x.size=(uint32_t)m->n;x.budget=budget;return x;}
static void mutate(unsigned p,unsigned v,status expected){uint8_t b[89];mem m={b,sizeof b,0};index_t x=make(&m,100000);memcpy(b,g1,sizeof b);b[p]=(uint8_t)v;CHECK(open_index(&x)==expected);}
static status count_emit(void *p,const record *r){(void)r;(*(unsigned*)p)++;return OK;}
int main(void){mem m={g0,sizeof g0,0};index_t x=make(&m,100000);record r,a,b;uint8_t path[255];unsigned i;CHECK(open_index(&x)==OK&&x.n==0);m.p=g1;m.n=sizeof g1;x=make(&m,100000);CHECK(open_index(&x)==OK&&x.n==1&&x.grouped);CHECK(get(&x,0,&r)==OK&&r.rev==255);CHECK(path_of(&x,&r,path)==OK&&!strcmp((char*)path,"A.sfc"));for(i=0;i<sizeof g1;i++){m.n=i;x=make(&m,100000);CHECK(open_index(&x)!=OK);}m.n=sizeof g1;x=make(&m,1);CHECK(open_index(&x)==LIMIT);m.fail=1;x=make(&m,100000);CHECK(open_index(&x)==IO);m.fail=0;
mutate(0,0,BAD);mutate(8,2,UNSUPPORTED);mutate(16,255,BAD);mutate(24,79,BAD);mutate(28,88,BAD);mutate(80,1,BAD);mutate(36,8,BAD);mutate(36,9,BAD);mutate(88,65,BAD);mutate(71,1,BAD);mutate(71,3,BAD);mutate(81,192,BAD);mutate(72,2,UNSUPPORTED);
CHECK(path_check((const uint8_t*)"sd2snes-backup/A.sfc")==OK);CHECK(path_check((const uint8_t*)"sd2snes/A.sfc")==BAD_PATH);CHECK(path_check((const uint8_t*)"A?.sfc")==BAD_PATH);CHECK(path_check((const uint8_t*)"CON.sfc")==BAD_PATH);CHECK(path_check((const uint8_t*)"../A.sfc")==BAD_PATH);CHECK(path_check((const uint8_t*)"A\n.sfc")==BAD_PATH);CHECK(cp1252(0x81)==-1);CHECK(cp1252(0x20ac)==128);CHECK(cp1252(0x65e5)==-1);
a=r;b=r;a.kind=b.kind=1;a.rev=2;b.rev=1;a.ordinal=5;b.ordinal=1;CHECK(better(&a,1,&b,1));CHECK(!better(&a,0,&b,1));a.rev=1;CHECK(!better(&a,1,&b,1));
{uint8_t v[185]={0};mem mm={v,sizeof v,0};memcpy(v,g1,32);v[16]=3;v[24]=176;v[28]=185;for(i=0;i<3;i++){memcpy(v+32+i*48,g1+32,48);v[64+i*48]=(uint8_t)(i==1?2:1);}memcpy(v+176,g1+80,9);x=make(&mm,100000);CHECK(open_index(&x)==OK&&!x.grouped);v[64]=0;v[112]=1;v[160]=2;x=make(&mm,100000);CHECK(open_index(&x)==OK&&x.grouped);}

{uint8_t v[90];mem mm={v,sizeof v,0};memcpy(v,g1,89);v[28]=90;v[89]=0;v[36]=9;x=make(&mm,100000);CHECK(open_index(&x)==BAD);CHECK(get(&x,0,&r)==BAD);}
{uint8_t v[90];mem mm={v,sizeof v,0};memcpy(v,g1,80);v[24]=81;v[28]=90;v[80]=0xaa;memcpy(v+81,g1+80,9);x=make(&mm,100000);CHECK(open_index(&x)==OK);}
m.p=g1;m.n=sizeof g1;x=make(&m,100000);CHECK(open_index(&x)==OK);CHECK(get(&x,0,&r)==OK);memset(path,42,sizeof path);CHECK(safe_path(&x,&r,path,2)==LIMIT&&path[0]==0);CHECK(safe_path(&x,&r,path,sizeof path)==OK);
CHECK(title_cmp((const uint8_t*)"A",(const uint8_t*)"a")==0);
CHECK(title_cmp((const uint8_t*)"\xee\x80\x80",(const uint8_t*)"\xf0\x90\x80\x80")<0);
CHECK(title_cmp((const uint8_t*)"ab",(const uint8_t*)"ABC")<0);
{unsigned count=0;CHECK(scan(&x,NULL,NULL,NULL,NULL,count_emit,&count)==OK&&count==1);}
printf("PASS %u checks; sizeof(index_t)=%zu record=%zu\n",checks,sizeof(index_t),sizeof(record));return 0;}
