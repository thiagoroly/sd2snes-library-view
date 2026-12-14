#include "i2-nav.h"
#include <stdio.h>
#include <stdlib.h>
static unsigned checks,calls; static uint32_t last[4];
#define T(x) do { checks++; if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1);} }while(0)
static int req(void*c,uint32_t t,uint32_t k,uint32_t p,uint32_t q){(void)c;calls++;last[0]=t;last[1]=k;last[2]=p;last[3]=q;return 1;}
static int reject(void*c,uint32_t t,uint32_t k,uint32_t p,uint32_t q){req(c,t,k,p,q);return 0;}
#define KEY(k) i2_input(&n,k,req,req,0)
int main(void){i2_nav n; i2_page p={7,9,0,UINT32_MAX,42,12,10},q={7,9,42,0,UINT32_MAX,12,2},z={7,9,0,UINT32_MAX,UINT32_MAX,0,0};
T(!i2_start(&n,&p,0));T(n.state==I2_LOCKED);T(!KEY(I2_BACK));T(calls==0);
T(i2_start(&n,&z,1));T(!KEY(I2_DOWN));T(n.selected==0);KEY(0);T(!KEY(I2_NEXT));
T(i2_start(&n,&p,1));T(!KEY(I2_UP));KEY(0);for(unsigned i=0;i<12;i++){KEY(I2_DOWN);KEY(0);}T(n.selected==9);KEY(I2_UP);T(n.selected==8);KEY(I2_UP);T(n.selected==8);KEY(0);
T(KEY(I2_NEXT));T(n.state==I2_WAIT_PAGE);T(last[2]==42&&last[3]==1);T(!KEY(I2_BACK));T(i2_accept(&n,&q,1,1));T(n.selected==0&&n.state==I2_PAGE);KEY(0);T(!KEY(I2_NEXT));KEY(0);T(KEY(I2_PREV));T(last[2]==0&&last[3]==2);T(i2_accept(&n,&p,2,1));KEY(0);T(KEY(I2_BACK|I2_NEXT));T(n.state==I2_WAIT_RETURN&&last[3]==3);T(i2_return_ack(&n,7,9,3,1));T(n.state==I2_RESET_SPIN);unsigned before=calls;T(!KEY(I2_NEXT));T(calls==before);
for(unsigned i=0;i<5;i++){T(i2_start(&n,&p,1));T(KEY(I2_NEXT));i2_page bad=q;if(i==0)bad.token++;if(i==1)bad.context++;if(i==2)bad.cursor++;T(!i2_accept(&n,&bad,i==3?2:1,i!=4));T(n.state==I2_LOCKED);}
for(unsigned i=0;i<4;i++){T(i2_start(&n,&p,1));T(KEY(I2_BACK));T(!i2_return_ack(&n,7+(i==0),9+(i==1),1+(i==2),i!=3));T(n.state==I2_LOCKED);}
T(i2_start(&n,&p,1));T(i2_input(&n,I2_BACK,req,reject,0));T(n.state==I2_LOCKED);T(i2_start(&n,&p,1));n.ticket=UINT32_MAX;T(!KEY(I2_NEXT));T(n.state==I2_LOCKED);
p.count=11;T(!i2_start(&n,&p,1));printf("PASS %u checks, %u callback requests\n",checks,calls);return 0;}
