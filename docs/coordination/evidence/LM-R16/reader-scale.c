#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <errno.h>
#include <sys/stat.h>
#include "../LM-R12/reader.c"
/* Frozen reader OPEN followed by independent host grouping/sort reference.
 * Host RAM is not a proposed MCU allocation. No writes. */
typedef struct {FILE *f;uint64_t ns;} source;
static uint64_t now(void){struct timespec t;if(clock_gettime(CLOCK_MONOTONIC,&t))abort();return (uint64_t)t.tv_sec*1000000000+t.tv_nsec;}
static size_t rd(void *v,uint32_t off,void *b,size_t n){source*s=v;uint64_t t=now();size_t got=0;if(!fseek(s->f,off,SEEK_SET))got=fread(b,1,n,s->f);s->ns+=now()-t;return got;}
typedef struct {uint32_t ordinal,group;const char*title;unsigned region,kind,rev;} item;
static unsigned fold(unsigned c){return c>=65&&c<=90?c+32:c;}
static int cmp(const void *av,const void*bv){const item*a=av,*b=bv;const unsigned char*x=(const unsigned char*)a->title,*y=(const unsigned char*)b->title;while(*x&&fold(*x)==fold(*y)){x++;y++;}if(fold(*x)!=fold(*y))return fold(*x)<fold(*y)?-1:1;return a->ordinal<b->ordinal?-1:a->ordinal>b->ordinal;}
static int better(item a,item b){unsigned ak=a.kind==1?0:a.kind==2?1:2,bk=b.kind==1?0:b.kind==2?1:2;if(a.region!=b.region)return a.region>b.region;if(ak!=bk)return ak<bk;if(a.kind==1&&a.rev!=b.rev)return a.rev>b.rev;return a.ordinal<b.ordinal;}
static int match(const char*s,const char*q){for(;*s;s++){size_t i=0;while(q[i]&&s[i]&&fold((unsigned char)s[i])==fold((unsigned char)q[i]))i++;if(!q[i])return 1;}return !*q;}
static int cp_path(const char*s){/* All fixture paths ASCII, UTF8 e-acute, or Japanese. */
 const unsigned char*p=(const unsigned char*)s;while(*p){if(*p<128){p++;continue;}if(p[0]==0xc3&&p[1]==0xa9){p+=2;continue;}return 0;}return 1;
}
static int present(const char*root,const char*p){char path[2048];struct stat st;if(snprintf(path,sizeof path,"%s/%s",root,p)>=(int)sizeof path)abort();if(stat(path,&st)){if(errno==ENOENT||errno==ENOTDIR)return 0;abort();}return S_ISREG(st.st_mode);}
int main(int argc,char**argv){char path[2048];source s={0};cache c={0};reader r;long size;unsigned run,i,n=0,stats=0,eligible=0,ticks;uint64_t t,statns=0;clock_t cpu;result z;unsigned char*blob;item *rows,best={0};int have=0;
 if(argc!=2)return 2;
 if(snprintf(path,sizeof path,"%s/sd2snes/library.idx",argv[1])>=(int)sizeof path)return 2;
 s.f=fopen(path,"rb");if(!s.f||fseek(s.f,0,SEEK_END))return 2;size=ftell(s.f);if(size<32||size>UINT32_MAX)return 2;
 c.read=rd;c.ctx=&s;c.size=(uint32_t)size;
 for(run=0;run<3;run++){uint64_t oldr=c.reads,oldb=c.bytes;s.ns=0;t=now();cpu=clock();ticks=0;begin(&r,&c,1,4000000);do{z=tick(&r,1,256,16,0);ticks++;}while(z==BUSY);
 printf("OPEN %u status=%d grouped=%d records=%u steps=%llu reads=%llu bytes=%llu ticks=%u wall_us=%llu cpu_us=%.0f io_us=%llu\n",run,z,r.grouped,r.n,(unsigned long long)r.steps,(unsigned long long)(c.reads-oldr),(unsigned long long)(c.bytes-oldb),ticks,(unsigned long long)((now()-t)/1000),1000000.0*(clock()-cpu)/CLOCKS_PER_SEC,(unsigned long long)(s.ns/1000));if(z!=DONE||!r.grouped)return 1;}
 blob=malloc((size_t)size);rows=calloc(r.n,sizeof *rows);if(!blob||!rows)return 2;if(rd(&s,0,blob,(size_t)size)!=(size_t)size)return 2;
 t=now();cpu=clock();for(i=0;i<r.n;i++){const unsigned char*p=blob+r.records+i*48;const char*name=(const char*)blob+r.strings+u32(p);item a={i,u32(p+32),(const char*)blob+r.strings+u32(p+4),blob[r.strings+u32(p+24)]!=0,p[39],p[38]};
 if(have&&(!a.group||a.group!=best.group)){rows[n++]=best;have=0;}
 if(!cp_path(name))continue;
 {uint64_t st=now();int ok=present(argv[1],name);statns+=now()-st;stats++;if(!ok)continue;}
 eligible++;if(!have||better(a,best)){best=a;have=1;}}
 if(have)rows[n++]=best;
 printf("GROUP total=%u eligible=%u stats=%u wall_us=%llu cpu_us=%.0f stat_us=%llu\n",n,eligible,stats,(unsigned long long)((now()-t)/1000),1000000.0*(clock()-cpu)/CLOCKS_PER_SEC,(unsigned long long)(statns/1000));
 t=now();qsort(rows,n,sizeof *rows,cmp);printf("SORT wall_us=%llu\n",(unsigned long long)((now()-t)/1000));
 for(i=0;i<n;i++)printf("ORD %u\n",rows[i].ordinal);
 {const char*qs[]={"Quest","TWIN","jp","missing","AAAAAAAAAAAA"};for(i=0;i<5;i++){unsigned j,total=0;printf("QUERY %s",qs[i]);for(j=0;j<n;j++)if(match(rows[j].title,qs[i])){if(total<20)printf(" %u",rows[j].ordinal);total++;}printf(" total=%u\n",total);}}
 free(rows);free(blob);fclose(s.f);return 0;
}
