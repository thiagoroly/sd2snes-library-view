/* Isolated I2 navigation state machine. No wire opcode allocation.
 * Adapter must negotiate capability, verify full page and explicit return ACK.
 * All callbacks synchronous; no native jump or FENCE reinterpretation. */
#include <stdint.h>
#include <stddef.h>
#include <string.h>
enum { I2_UP=1,I2_DOWN=2,I2_PREV=4,I2_NEXT=8,I2_BACK=16 };
enum { I2_PAGE=1,I2_WAIT_PAGE,I2_WAIT_RETURN,I2_RESET_SPIN,I2_LOCKED };
typedef struct {uint32_t token,context,cursor,prev,next,total; uint8_t count;} i2_page;
typedef struct {i2_page page;uint32_t requested,ticket;uint8_t state,selected,held,negotiated;} i2_nav;
typedef int (*i2_request)(void*,uint32_t,uint32_t,uint32_t,uint32_t);
static int i2_valid(const i2_page*p){
 return p->token&&p->context&&p->count<=10&&
 (p->total==UINT32_MAX||p->total>=p->count)&&
 (p->next==UINT32_MAX||p->count==10)&&
 (p->cursor==0?p->prev==UINT32_MAX:p->prev!=UINT32_MAX)&&
 p->next!=p->cursor&&p->prev!=p->cursor;
}
static int i2_start(i2_nav*n,const i2_page*p,int negotiated){
 memset(n,0,sizeof *n);n->state=I2_LOCKED;
 if(!negotiated||!i2_valid(p)||p->cursor!=0)return 0;
 n->page=*p;n->negotiated=1;n->state=I2_PAGE;return 1;
}
static int i2_input(i2_nav*n,uint8_t keys,i2_request page,i2_request ret,void*ctx){
 unsigned edge=keys&~n->held;n->held=keys;
 if(n->state!=I2_PAGE)return 0;
 if(edge&I2_BACK){
  if(n->ticket==UINT32_MAX){n->state=I2_LOCKED;return 0;}
  n->state=I2_WAIT_RETURN;
  if(!ret||!ret(ctx,n->page.token,n->page.context,n->page.cursor,++n->ticket))n->state=I2_LOCKED;
  return 1;
 }
 uint32_t cursor=UINT32_MAX;
 if(edge&I2_PREV)cursor=n->page.prev;
 else if(edge&I2_NEXT)cursor=n->page.next;
 else if((edge&I2_UP)&&n->selected)n->selected--;
 else if((edge&I2_DOWN)&&n->selected+1<n->page.count)n->selected++;
 if(cursor==UINT32_MAX)return 0;
 if(n->ticket==UINT32_MAX){n->state=I2_LOCKED;return 0;}
 n->requested=cursor;n->state=I2_WAIT_PAGE;
 if(!page||!page(ctx,n->page.token,n->page.context,cursor,++n->ticket))n->state=I2_LOCKED;
 return 1;
}
/* valid_wire must include exact ticket, query, context and complete row validation.
 * Caller must invalidate visible rows on failure. */
static int i2_accept(i2_nav*n,const i2_page*p,uint32_t ticket,int valid_wire){
 if(n->state!=I2_WAIT_PAGE||!valid_wire||ticket!=n->ticket||
 !i2_valid(p)||p->token!=n->page.token||p->context!=n->page.context||
 p->cursor!=n->requested){n->state=I2_LOCKED;return 0;}
 n->page=*p;n->selected=0;n->state=I2_PAGE;return 1;
}
/* verified_ack is adapter proof of distinct negotiated return ACK, NOT ready55. */
static int i2_return_ack(i2_nav*n,uint32_t token,uint32_t context,uint32_t ticket,int verified_ack){
 if(n->state!=I2_WAIT_RETURN||!verified_ack||token!=n->page.token||
 context!=n->page.context||ticket!=n->ticket){n->state=I2_LOCKED;return 0;}
 n->state=I2_RESET_SPIN;return 1;
}
