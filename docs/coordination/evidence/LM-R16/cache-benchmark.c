/* Research only: cache beneath unchanged LM-R12 reader; immutable file.
 * Counts backend fread requests, NOT FatFs sectors. No FAST/STAT bypass. */
#define main original_main
#include "benchmark.c"
#undef main
typedef struct {uint32_t off;size_t n;uint64_t stamp;uint8_t data[512];} line;
typedef struct {fs *x;line slots[16];unsigned count;uint64_t stamp,reads,bytes;} extra;
static size_t cached_read(void*v,uint32_t off,void*b,size_t n){extra*c=v;unsigned i,k=0;if(n>512||!n)return 0;
 for(i=0;i<c->count;i++){line*l=&c->slots[i];if(l->stamp&&l->off==off&&l->n==n){memcpy(b,l->data,n);l->stamp=++c->stamp;return n;}if(l->stamp<c->slots[k].stamp)k=i;}
 c->reads++;c->bytes+=n;line*l=&c->slots[k];l->stamp=0;if(file_read(c->x,off,l->data,n)!=n)return 0;l->off=off;l->n=n;l->stamp=++c->stamp;memcpy(b,l->data,n);return n;}
static int measure(adapter*a,fs*x,extra*c,uint8_t*q,uint32_t ctx,const char*label){uint64_t r=c->reads,b=c->bytes;if(!page(a,x,q,ctx,label))return 0;printf("BACKEND %s reads=%llu bytes=%llu\n",label,(unsigned long long)(c->reads-r),(unsigned long long)(c->bytes-b));return 1;}
int main(int argc,char**argv){fs x={0};extra c={0};adapter a;uint8_t q[48],out[1434];char path[2048];long size;uint32_t ticket=1,ctx=1;
 if(argc!=3)return 2;
 x.root=argv[1];x.files=1;c.x=&x;c.count=(unsigned)atoi(argv[2]);if(!c.count||c.count>16)return 2;
 if(snprintf(path,sizeof path,"%s/sd2snes/library.idx",x.root)>=(int)sizeof path)return 2;
 x.f=fopen(path,"rb");if(!x.f||fseek(x.f,0,SEEK_END))return 2;size=ftell(x.f);if(size<0||(uint64_t)size>UINT32_MAX)return 2;
 if(!init_i1(&a,cached_read,&c,(uint32_t)size,file_stat,&x,wall,NULL,1,1,2,out,sizeof out))return 2;
 request(q,ticket++,0,0,"");if(!measure(&a,&x,&c,q,ctx,"first"))return 1;
 request(q,ticket++,ctx,u32(out+32),"");if(!measure(&a,&x,&c,q,ctx,"second"))return 1;
 request(q,ticket++,ctx,u32(out+36),"");if(!measure(&a,&x,&c,q,ctx,"reverse"))return 1;
 request(q,ticket++,0,0,"TWIN");if(!measure(&a,&x,&c,q,++ctx,"TWIN"))return 1;
 request(q,ticket++,0,0,"missing");if(!measure(&a,&x,&c,q,++ctx,"missing"))return 1;
 request(q,ticket++,0,0,"");if(!measure(&a,&x,&c,q,++ctx,"warm"))return 1;
 fclose(x.f);return 0;
}
