#define main author_main
#include "test.c"
#undef main
static size_t short_read(void*c,uint32_t p,void*b,size_t n){return n?rd(c,p,b,n-1):0;}
#define P(label,x) printf("%s: %s\n",label,(x)?"PASS":"GAP")
int main(void){
 cache c={.read=rd}; reader r; pipeline p={0}; int mode=0;
 fixture(33); c.size=len;
 begin(&r,&c,7,100000); CHECK(open_all(&r)==DONE); uint64_t exact=r.steps;
 begin(&r,&c,7,exact-1); P("OPEN exact - 1",open_all(&r)==LIMIT&&!r.valid);
 begin(&r,&c,7,exact); P("OPEN exact",open_all(&r)==DONE&&r.steps==exact);
 c.read=short_read;begin(&r,&c,7,exact);P("OPEN short read",open_all(&r)==IO&&!r.valid);
 c.read=rd;begin(&r,&c,7,exact);CHECK(open_all(&r)==DONE);
 CHECK(start(&p,&r,7,1,NULL,0,10,100000,st,&mode,NULL,NULL,NULL)==BUSY);
 CHECK(all(&p)==DONE); uint64_t pexact=p.steps; cursor next=p.issued[p.issued_count-1];
 P("query changed with issued cursor",start(&p,&r,7,1,(const uint8_t*)"T",1,10,100000,st,&mode,NULL,NULL,&next)==STALE);
 cursor wrong=next; wrong.anchor++;
 P("forged anchor",start(&p,&r,7,1,NULL,0,10,100000,st,&mode,NULL,NULL,&wrong)==STALE);
 CHECK(start(&p,&r,7,1,NULL,0,10,100000,st,&mode,NULL,NULL,&next)==BUSY);
 CHECK(all(&p)==DONE&&p.rows[0].ordinal==10);
 cursor prev=p.issued[0];CHECK(start(&p,&r,7,1,NULL,0,10,100000,st,&mode,NULL,NULL,&prev)==BUSY);
 P("reverse restores all 10 rows",all(&p)==DONE&&p.count==10&&p.rows[0].ordinal==0&&p.rows[9].ordinal==9);
 CHECK(start(&p,&r,7,1,NULL,0,10,pexact,st,&mode,NULL,NULL,NULL)==BUSY);
 P("pipeline exact",all(&p)==DONE&&p.steps==pexact);
 CHECK(start(&p,&r,7,1,NULL,0,10,pexact-1,st,&mode,NULL,NULL,NULL)==BUSY);
 P("pipeline exact - 1",all(&p)==LIMIT&&!p.count);
 CHECK(start(&p,&r,7,1,NULL,0,10,100000,st,&mode,NULL,NULL,NULL)==BUSY);
 P("epoch change",pump(&p,8,1,1,0)==STALE&&!p.count);
 mode=2;CHECK(start(&p,&r,7,1,NULL,0,10,100000,st,&mode,NULL,NULL,NULL)==BUSY);
 P("availability IO",all(&p)==IO&&!p.count);
 mode=0;CHECK(start(&p,&r,7,1,NULL,0,10,100000,st,&mode,NULL,NULL,NULL)==BUSY);
 c.read=short_read;c.valid=0;P("pipeline short read",all(&p)==IO&&!p.count);
 c.read=rd;uint32_t ord[33];for(unsigned i=0;i<33;i++)ord[i]=i;ord[12]=11;
 CHECK(start(&p,&r,7,1,NULL,0,10,100000,st,&mode,perm,ord,NULL)==BUSY);
 P("duplicate ordinal",all(&p)==BAD&&!p.count);
 printf("sizeof cache=%zu reader=%zu pipeline=%zu cursor=%zu; OPEN steps=%llu pipeline steps=%llu\n",sizeof c,sizeof r,sizeof p,sizeof(cursor),(unsigned long long)exact,(unsigned long long)pexact);
 return 0;
}
