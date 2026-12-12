#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <sys/stat.h>
#include <time.h>
#include "adapter.c"
typedef struct { FILE *f; const char *root; } fs;
static size_t file_read(void*v,uint32_t off,void*b,size_t n){fs*x=v;if(fseek(x->f,(long)off,SEEK_SET))return 0;return fread(b,1,n,x->f);}
static uint64_t wall(void*v){struct timespec t;(void)v;if(clock_gettime(CLOCK_MONOTONIC,&t))abort();return (uint64_t)t.tv_sec*1000000+(uint64_t)t.tv_nsec/1000;}
/* Inverse of exact cp1252 mapping. Fixture only, not FAT canonical resolver.
 * Reject any unrepresentable byte. Caller path policy already enforced. */
static availability file_stat(void*v,const uint8_t*p){
 fs*x=v;char name[2048];size_t n=strlen(x->root);struct stat sb;
 if(n+1>=sizeof name)return STAT_IO;
 memcpy(name,x->root,n);name[n++]='/';
 while(*p){unsigned c=*p++,cp=c;
  if(c>=128&&c<160){for(cp=0x100;cp<=0x2122;cp++)if(cp1252(cp)==(int)c)break;if(cp>0x2122)return MISSING;}
  if(cp<128){if(n+1>=sizeof name)return STAT_IO;name[n++]=(char)cp;}
  else if(cp<2048){if(n+2>=sizeof name)return STAT_IO;name[n++]=(char)(0xc0|(cp>>6));name[n++]=(char)(0x80|(cp&63));}
  else{if(n+3>=sizeof name)return STAT_IO;name[n++]=(char)(0xe0|(cp>>12));name[n++]=(char)(0x80|((cp>>6)&63));name[n++]=(char)(0x80|(cp&63));}
 }
 name[n]=0;if(stat(name,&sb)){return errno==ENOENT||errno==ENOTDIR?MISSING:STAT_IO;}return S_ISREG(sb.st_mode)?PRESENT:MISSING;
}
static void request(uint8_t*q,uint32_t t){memset(q,0,48);q[0]=1;q[1]=10;w32(q+4,1);w32(q+8,t);w32(q+24,2);}
int main(int argc,char**argv){
 fs x;adapter a;uint8_t q[48],out[1434];char path[2048];long size;unsigned i;
 if(argc!=2)return 2;
 x.root=argv[1];if(snprintf(path,sizeof path,"%s/sd2snes/library.idx",x.root)>=(int)sizeof path)return 2;
 x.f=fopen(path,"rb");if(!x.f)return 2;if(fseek(x.f,0,SEEK_END))return 2;size=ftell(x.f);if(size<0||(uint64_t)size>UINT32_MAX)return 2;
 if(!init_i1(&a,file_read,&x,(uint32_t)size,file_stat,&x,wall,NULL,1,1,2,out,sizeof out))return 2;
 for(i=1;i<=5;i++){result z;unsigned ticks=0;request(q,i);if(submit_i1(&a,q,i)!=BUSY)return 1;
  do{z=tick_i1(&a,1,32,2,0);if(++ticks>1000000)return 1;}while(z==BUSY);
  if(z!=DONE||reply_i1(&a)!=612||out[5]!=4||memcmp(out+64+3*137,"Caf\xe9",5))return 1;
  printf("page=%u elapsed_wall_us=%llu ticks=%u open=%llu scan=%llu project=%llu cache_miss=%llu read_bytes=%llu stats=%llu\n",i,(unsigned long long)a.elapsed_us,ticks,(unsigned long long)a.open_steps,(unsigned long long)a.scan_steps,(unsigned long long)a.projection_steps,(unsigned long long)(a.c.reads-a.reads0),(unsigned long long)(a.c.bytes-a.bytes0),(unsigned long long)a.stat_calls);
 }
 fclose(x.f);return 0;
}
