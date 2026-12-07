/* Host page selector: bounded storage, complete scan required; caller supplies
 * validated representative ordinals from cooperative scan and comparison.
 * No FAST, no persistent history. Comparator must be total incl ordinal. */
#include <stdint.h>
#include <stddef.h>
#include <string.h>
typedef int (*compare_fn)(void*,uint32_t,uint32_t);
typedef struct {uint32_t snapshot,query,view,key,kind,limit;} context;
typedef struct {context ctx;uint32_t ordinal;uint64_t ticket;int reverse;} cursor;
typedef struct {context ctx;uint32_t rows[33],count,total,anchor;int reverse,has_anchor,done,failed;compare_fn cmp;void *arg;} page;
static int same(context a,context b){return a.snapshot==b.snapshot&&a.query==b.query&&a.view==b.view&&a.key==b.key&&a.kind==b.kind&&a.limit==b.limit;}
/* Only the current page's two issued cursors are retained by caller.
 * Validate against immutable stored cursor, not merely a caller-supplied digest. */
static int start(page*p,context c,const cursor*request,const cursor*issued,compare_fn cmp,void*arg){
 memset(p,0,sizeof *p);
 if(!cmp||!c.snapshot||!c.query||c.limit<1||c.limit>32||c.view>1||(c.view==0&&(c.kind||c.key))||(c.view==1&&(c.kind<1||c.kind>2||(c.kind==1&&!c.key))))return 0;
 if(request&&(!issued||!request->ticket||request->ticket!=issued->ticket||!same(c,request->ctx)||!same(c,issued->ctx)||request->ordinal!=issued->ordinal||request->reverse!=issued->reverse||(request->reverse!=0&&request->reverse!=1)))return 0;
 p->ctx=c;p->cmp=cmp;p->arg=arg;if(request){p->has_anchor=1;p->anchor=request->ordinal;p->reverse=request->reverse;}return 1;
}
static int before(page*p,uint32_t a,uint32_t b){int c=p->cmp(p->arg,a,b);return p->reverse?c>0:c<0;}
static int offer(page*p,uint32_t ordinal){
 uint32_t i,j,cap=p->ctx.limit+1;
 if(!p->cmp||p->failed||p->done||p->total==UINT32_MAX)return 0;
 p->total++;
 if(p->has_anchor&&!before(p,p->anchor,ordinal))return 1;
 for(i=0;i<p->count&&before(p,p->rows[i],ordinal);i++);
 if(i==cap)return 1;
 if(p->count<cap)p->count++;
 for(j=p->count-1;j>i;j--)p->rows[j]=p->rows[j-1];
 p->rows[i]=ordinal;return 1;
}
static void abort_page(page*p){p->failed=1;p->done=0;p->count=0;p->total=0;}
static int finish(page*p,int*more){uint32_t i;if(!p->cmp||p->failed||p->done||!more)return 0;*more=p->count>p->ctx.limit;if(*more)p->count--;if(p->reverse)for(i=0;i<p->count/2;i++){uint32_t x=p->rows[i];p->rows[i]=p->rows[p->count-1-i];p->rows[p->count-1-i]=x;}p->done=1;return 1;}
