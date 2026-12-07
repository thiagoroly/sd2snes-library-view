/* LM-R07 host candidate, not production. C99, no allocation. */
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <limits.h>
typedef enum { OK, BAD, UNSUPPORTED, IO, LIMIT, BAD_PATH, ENCODING, PATH_LIMIT, STALE } status;
typedef size_t (*read_fn)(void *, uint32_t, void *, size_t);
typedef struct { read_fn read; void *ctx; uint32_t size,n,records,strings; uint64_t budget, calls, bytes; int grouped, valid; } index_t;
typedef struct { uint32_t off[8],group,ordinal; uint16_t year,rank[3]; uint8_t rev,kind,flags,players; } record;
static uint16_t le16(const uint8_t *p){return (uint16_t)(p[0]|(uint16_t)p[1]<<8);}
static uint32_t le32(const uint8_t *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static status rd(index_t *x,uint32_t p,void *b,size_t n){if(p>x->size||n>x->size-p)return BAD;if(n>x->budget)return LIMIT;x->budget-=n;x->calls++;x->bytes+=n;return x->read(x->ctx,p,b,n)==n?OK:IO;}
#define TRY(e) do { status z=(e); if(z!=OK)return z; } while(0)
static status raw_get(index_t *x,uint32_t i,record *r){uint8_t b[48];unsigned j;if(i>=x->n)return BAD;TRY(rd(x,x->records+i*48u,b,48));for(j=0;j<8;j++)r->off[j]=le32(b+4*j);r->group=le32(b+32);r->ordinal=i;r->year=le16(b+36);r->rev=b[38];r->kind=b[39];r->flags=b[40];r->players=b[41];for(j=0;j<3;j++)r->rank[j]=le16(b+42+2*j);if(r->kind>2||(r->kind==1&&r->rev==255)||(r->kind==2&&r->rev!=255))return BAD;if(r->flags&254)return UNSUPPORTED;return OK;}
/* Decode one UTF8 scalar; the caller controls a finite byte budget. */
static status scalar(index_t *x,uint32_t *p,uint32_t *cp){uint8_t b;unsigned k=0;uint32_t min=0;TRY(rd(x,*p,&b,1));++*p;*cp=b;if(b<128)return OK;if(b>=194&&b<=223){k=1;min=128;*cp=b&31;}else if(b>=224&&b<=239){k=2;min=2048;*cp=b&15;}else if(b>=240&&b<=244){k=3;min=65536;*cp=b&7;}else return BAD;while(k--){TRY(rd(x,*p,&b,1));++*p;if((b&192)!=128)return BAD;*cp=(*cp<<6)|(b&63);}return *cp<min||*cp>0x10ffff||(*cp>=0xd800&&*cp<=0xdfff)?BAD:OK;}
static int cp1252(uint32_t c){static const uint16_t ext[]={0x20ac,0,0x201a,0x192,0x201e,0x2026,0x2020,0x2021,0x2c6,0x2030,0x160,0x2039,0x152,0,0x17d,0,0,0x2018,0x2019,0x201c,0x201d,0x2022,0x2013,0x2014,0x2dc,0x2122,0x161,0x203a,0x153,0,0x17e,0x178};unsigned i;if(c<128||(c>=160&&c<=255))return (int)c;for(i=0;i<32;i++)if(ext[i]&&c==ext[i])return 128+(int)i;return -1;}
/* Validate full string, never truncate physical path. Output only on success. */
static status string(index_t *x,uint32_t off,uint8_t *out,size_t cap,int path){uint32_t p,c;uint8_t prev;size_t n=0;status semantic=OK;if(off>=x->size-x->strings)return BAD;p=x->strings+off;if(off){TRY(rd(x,p-1,&prev,1));if(prev)return BAD;}for(;;){int v;TRY(scalar(x,&p,&c));if(!c)break;if(path){v=cp1252(c);if(v<0){semantic=ENCODING;continue;}if(n>=254){if(semantic==OK)semantic=PATH_LIMIT;continue;}if(out&&n+1<cap)out[n]=(uint8_t)v;n++;}else n++;}if(path&&semantic==OK){if(!out||n>=cap)return LIMIT;out[n]=0;}return semantic;}
static unsigned fold(unsigned c){return c>='A'&&c<='Z'?c+32:c;}
static int eq(const uint8_t *p,size_t n,const char *s){size_t i;if(n!=strlen(s))return 0;for(i=0;i<n;i++)if(fold(p[i])!=(unsigned char)s[i])return 0;return 1;}
static status path_check(const uint8_t *p){size_t a=0,i=0,j;const char *exts[]={"sfc","smc","swc","fig","sfrom","bs","st","sgb","gb","gbc","nes","sms","a26","fds"};for(;;i++){unsigned c=p[i];if(c&&c!='/'&&(c<32||c==127||strchr("\\:<>\"|?*",(int)c)))return BAD_PATH;if(!c||c=='/'){size_t n=i-a,k=0;if(!n||p[i-1]=='.'||p[i-1]==' '||(!a&&eq(p+a,n,"sd2snes")))return BAD_PATH;while(k<n&&p[a+k]!='.')k++;if(eq(p+a,k,"con")||eq(p+a,k,"prn")||eq(p+a,k,"aux")||eq(p+a,k,"nul")||(k==4&&(eq(p+a,3,"com")||eq(p+a,3,"lpt"))&&p[a+3]>='1'&&p[a+3]<='9'))return BAD_PATH;if(!c){for(j=i;j>a&&p[j-1]!='.';j--);if(j==a||j==i)return BAD_PATH;for(k=0;k<sizeof(exts)/sizeof(exts[0]);k++)if(eq(p+j,i-j,exts[k]))return OK;return BAD_PATH;}a=i+1;}}}
static status path_of(index_t *x,const record *r,uint8_t out[255]){TRY(string(x,r->off[0],out,255,1));return path_check(out);}
static status open_index(index_t *x){uint8_t b[32],s;uint32_t i,last=0,p,c;record r;unsigned j;x->valid=0;x->grouped=1;TRY(rd(x,0,b,32));if(memcmp(b,"S2LIBIDX",8))return BAD;if(le16(b+8)!=1||le16(b+10)!=32||le16(b+12)!=48||le16(b+14))return UNSUPPORTED;x->n=le32(b+16);x->records=le32(b+20);x->strings=le32(b+24);if(le32(b+28)!=x->size||x->records<32||x->strings<x->records||x->strings>=x->size||x->n>(x->strings-x->records)/48u||x->records+x->n*48u>x->strings)return BAD;TRY(rd(x,x->strings,&s,1));if(s)return BAD;p=x->strings;do{TRY(scalar(x,&p,&c));}while(p<x->size);if(c)return BAD;for(i=0;i<x->n;i++){TRY(raw_get(x,i,&r));if(i&&r.group<last)x->grouped=0;last=r.group;for(j=0;j<8;j++)TRY(string(x,r.off[j],NULL,0,0));{uint8_t first;TRY(rd(x,x->strings+r.off[1],&first,1));if(!first)return BAD;}}x->valid=1;return OK;}
/* Default regions=[], Latest, ordinal tie. Region presence supplied by validated caller. */
static int better(const record *a,int ar,const record *b,int br){unsigned ak=a->kind==1?0:a->kind==2?1:2,bk=b->kind==1?0:b->kind==2?1:2;if(ar!=br)return ar>br;if(ak!=bk)return ak<bk;if(a->kind==1&&a->rev!=b->rev)return a->rev>b->rev;return a->ordinal<b->ordinal;}

static status get(index_t *x,uint32_t i,record *r){if(!x->valid)return BAD;return raw_get(x,i,r);}
static status safe_path(index_t *x,const record *r,uint8_t *out,size_t cap){
 uint8_t tmp[255];status z;if(!x->valid||!out||!cap)return BAD;out[0]=0;
 z=path_of(x,r,tmp);if(z!=OK)return z;
 if(strlen((char*)tmp)>=cap)return LIMIT;
 memcpy(out,tmp,strlen((char*)tmp)+1);return OK;
}
/* Byte comparator over validated UTF8 strings; ASCII fold only. */
static int title_cmp(const uint8_t *a,const uint8_t *b){
 while(*a&&*b){unsigned x=fold(*a++),y=fold(*b++);if(x!=y)return x<y?-1:1;}return *a?1:*b?-1:0;
}
typedef status (*emit_fn)(void *,const record *);
typedef int (*available_fn)(void *,const uint8_t *);
/* One linear scan of grouped records or externally validated permutation.
 * ordinal callback supplies order; monotonic tuple checked during scan.
 * Caller MUST prevalidate permutation and stage emitted rows until OK.
 * Budget is inherited from rd; no output may be committed after LIMIT/IO. */
typedef status (*ordinal_fn)(void *,uint32_t,uint32_t *);
static status scan(index_t *x,ordinal_fn perm,void *pc,available_fn available,void *ac,emit_fn emit,void *ec){
 uint32_t i,lastg=0,lastord=0;record best,r;int have=0,br=0;uint8_t path[255],region;
 if(!x->valid||(!perm&&!x->grouped))return BAD;
 for(i=0;i<x->n;i++){uint32_t ord=i;int rr;status z;
 if(perm){TRY(perm(pc,i,&ord));}TRY(get(x,ord,&r));
 if(i&&(r.group<lastg||(r.group==lastg&&ord<=lastord)))return BAD;
 if(have&&(!r.group||r.group!=lastg)){TRY(emit(ec,&best));have=0;}
 lastg=r.group;lastord=ord;
 z=safe_path(x,&r,path,sizeof path);
 if(z==BAD_PATH||z==ENCODING||z==PATH_LIMIT)continue;
 if(z!=OK)return z;
 if(available&&!available(ac,path))continue;
 TRY(rd(x,x->strings+r.off[6],&region,1));rr=region!=0;
 if(!have||better(&r,rr,&best,br)){best=r;br=rr;have=1;}
 }if(have)TRY(emit(ec,&best));return OK;
}
