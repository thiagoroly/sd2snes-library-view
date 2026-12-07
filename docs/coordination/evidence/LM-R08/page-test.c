#include <stdio.h>
#include <stdlib.h>
#include "page.c"
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d\n",__LINE__);return 1;}checks++;}while(0)
static int cmp(void*p,uint32_t a,uint32_t b){(void)p;return a<b?-1:a>b;}
int main(void){unsigned checks=0,i;page p;context c={1,2,0,0,0,10};cursor k={c,9,1,0};int more;
CHECK(start(&p,c,NULL,NULL,cmp,NULL));for(i=30;i>0;i--)CHECK(offer(&p,i-1));CHECK(finish(&p,&more)&&more&&p.count==10&&p.rows[0]==0&&p.rows[9]==9&&p.total==30);
CHECK(start(&p,c,&k,&k,cmp,NULL));for(i=0;i<30;i++)CHECK(offer(&p,i));CHECK(finish(&p,&more)&&p.rows[0]==10&&p.rows[9]==19&&more);
k.ordinal=10;k.reverse=1;k.ticket=2;CHECK(start(&p,c,&k,&k,cmp,NULL));for(i=0;i<30;i++)CHECK(offer(&p,i));CHECK(finish(&p,&more)&&!more&&p.rows[0]==0&&p.rows[9]==9);
{cursor forged=k;forged.ordinal=11;CHECK(!start(&p,c,&forged,&k,cmp,NULL));}
c.limit=0;CHECK(!start(&p,c,NULL,NULL,cmp,NULL));c.limit=33;CHECK(!start(&p,c,NULL,NULL,cmp,NULL));c.limit=10;c.view=9;CHECK(!start(&p,c,NULL,NULL,cmp,NULL));c.view=0;
CHECK(start(&p,c,NULL,NULL,cmp,NULL));CHECK(offer(&p,1));abort_page(&p);CHECK(!finish(&p,&more)&&p.count==0);
printf("PASS %u page checks; page=%zu\n",checks,sizeof(page));return 0;}
