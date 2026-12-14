#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <sys/stat.h>
#include <time.h>
#include "../LM-R12/adapter.c"
/* POSIX host benchmark of the exact frozen reader/adapter, not target timing.
 * Files mode uses real host stat; memory mode uses availability fixture via
 * original numeric suffix, not an ordinal-dependent adapter shortcut. */
typedef struct { FILE *f; const char *root; unsigned files; uint64_t stat_ns; } fs;
static uint64_t ns(void){struct timespec t;if(clock_gettime(CLOCK_MONOTONIC,&t))abort();return (uint64_t)t.tv_sec*1000000000+t.tv_nsec;}
static uint64_t wall(void*v){(void)v;return ns()/1000;}
static size_t file_read(void*v,uint32_t off,void*b,size_t n){fs*x=v;if(fseek(x->f,(long)off,SEEK_SET))return 0;return fread(b,1,n,x->f);}
static availability actual_stat(fs*x,const uint8_t*p){
 char name[2048];size_t n=strlen(x->root);struct stat sb;
 if(n+1>=sizeof name)return STAT_IO;
 memcpy(name,x->root,n);name[n++]='/';
 while(*p){unsigned c=*p++,cp=c;
  if(c>=128&&c<160){for(cp=0x100;cp<=0x2122;cp++)if(cp1252(cp)==(int)c)break;if(cp>0x2122)return MISSING;}
  if(cp<128){if(n+1>=sizeof name)return STAT_IO;name[n++]=(char)cp;}
  else if(cp<2048){if(n+2>=sizeof name)return STAT_IO;name[n++]=(char)(0xc0|(cp>>6));name[n++]=(char)(0x80|(cp&63));}
  else{if(n+3>=sizeof name)return STAT_IO;name[n++]=(char)(0xe0|(cp>>12));name[n++]=(char)(0x80|((cp>>6)&63));name[n++]=(char)(0x80|(cp&63));}
 }
 name[n]=0;if(stat(name,&sb))return errno==ENOENT||errno==ENOTDIR?MISSING:STAT_IO;return S_ISREG(sb.st_mode)?PRESENT:MISSING;
}
static availability file_stat(void*v,const uint8_t*p){
 fs*x=v;uint64_t t=ns();availability z;
 if(x->files)z=actual_stat(x,p);
 else{size_t len=strlen((const char*)p);unsigned i=0,j;
  if(len<9)return STAT_IO;
  for(j=0;j<5;j++){unsigned c=p[len-9+j];if(c<48||c>57)return STAT_IO;i=i*10+c-48;}
  z=i%17==0?MISSING:PRESENT;
 }
 x->stat_ns+=ns()-t;return z;
}
static void request(uint8_t*q,uint32_t ticket,uint32_t ctx,uint32_t cursor,const char*query){
 memset(q,0,48);q[0]=1;q[1]=10;w32(q+4,1);w32(q+8,ticket);w32(q+12,ctx);w32(q+16,cursor);w32(q+24,2);memcpy(q+28,query,strlen(query));
}
static int page(adapter*a,fs*x,uint8_t*q,uint32_t assigned,const char*label){
 result z;unsigned ticks=0,i;uint64_t begin_ns=ns();clock_t cpu=clock();x->stat_ns=0;
 if(submit_i1(a,q,assigned)!=BUSY)return 0;
 do{z=tick_i1(a,1,256,16,0);if(++ticks>10000000)return 0;}while(z==BUSY);
 printf("{\"page\":\"%s\",\"status\":%d,\"wall_us\":%llu,\"cpu_us\":%.0f,\"stat_us\":%llu,\"ticks\":%u,\"open_steps\":%llu,\"scan_steps\":%llu,\"projection_steps\":%llu,\"cache_misses\":%llu,\"read_bytes\":%llu,\"stat_calls\":%llu,\"total\":%u,\"ordinals\":[",
 label,z,(unsigned long long)((ns()-begin_ns)/1000),1000000.0*(clock()-cpu)/CLOCKS_PER_SEC,(unsigned long long)(x->stat_ns/1000),ticks,
 (unsigned long long)a->open_steps,(unsigned long long)a->scan_steps,(unsigned long long)a->projection_steps,(unsigned long long)(a->c.reads-a->reads0),(unsigned long long)(a->c.bytes-a->bytes0),(unsigned long long)a->stat_calls,z==DONE?u32(a->out+40):0);
 if(z==DONE)for(i=0;i<a->out[5];i++)printf("%s%u",i?",":"",u32(a->out+64+i*137+128));
 puts("]}");return z==DONE;
}
int main(int argc,char**argv){
 fs x={0};adapter a;uint8_t q[48],out[1434];char path[2048];long size;uint32_t ticket=1,context=1;
 if(argc!=3)return 2;
 x.root=argv[1];x.files=!strcmp(argv[2],"files");
 if(snprintf(path,sizeof path,"%s/sd2snes/library.idx",x.root)>=(int)sizeof path)return 2;
 x.f=fopen(path,"rb");if(!x.f||fseek(x.f,0,SEEK_END))return 2;
 size=ftell(x.f);if(size<0||(uint64_t)size>UINT32_MAX)return 2;
 if(!init_i1(&a,file_read,&x,(uint32_t)size,file_stat,&x,wall,NULL,1,1,2,out,sizeof out))return 2;
 request(q,ticket++,0,0,"");if(!page(&a,&x,q,context,"first"))goto done;
 if(out[6]&1){request(q,ticket++,context,u32(out+32),"");if(!page(&a,&x,q,context,"second"))goto done;
 if(out[6]&4){request(q,ticket++,context,u32(out+36),"");if(!page(&a,&x,q,context,"reverse"))goto done;}}
 request(q,ticket++,0,0,"TWIN");if(!page(&a,&x,q,++context,"TWIN"))goto done;
 request(q,ticket++,0,0,"missing");if(!page(&a,&x,q,++context,"missing"))goto done;
 request(q,ticket++,0,0,"");(void)page(&a,&x,q,++context,"warm");
 done:fclose(x.f);return 0; /* oracle checks statuses and completeness externally */
}
