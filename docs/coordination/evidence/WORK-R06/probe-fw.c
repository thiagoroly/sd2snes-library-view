#define main author_main
#include "lifecycle-host.c"
#undef main
#define PROBE(label,expr,want) do {int actual=(expr); printf("%s: %d expected %d\n",label,actual,want);} while(0)
int main(void){
 Session s={0};
 Msg m={.token=1,.nonce=2,.ticket=1,.seq=1,.context=3,.op=LB_TITLES,.limit=10};
 if(!open_session(&s,1,2)||!request(&s,&m)||!finish(&s,1,1,false))return 1;
 m.ticket=2;m.seq=2;m.op=LB_ACQUIRE;m.source=1;m.context=99;
 PROBE("foreign context ACQUIRE",request(&s,&m),0);
 m.context=3; if(!s.leased&&!request(&s,&m))return 1;
 m.ticket=3;m.seq=3;m.op=LB_RELEASE_LEASE;m.lease=2;m.context=99;
 PROBE("foreign context RELEASE",request(&s,&m),0);
 PROBE("late completion",finish(&s,1,1,true),0);
 PROBE("wide next",page(1,10,1,UINT64_C(4294967296),LB_UNKNOWN,1),0);
 uint8_t r[512]={0};r[ROW_KIND]=LB_RELEASE;memcpy(r+ROW_PATH,"/../A.sfc",10);
 PROBE("row accepts traversal (structure only)",row(r,sizeof r,LB_RELEASES),0);
 Session a={0};m=(Msg){.token=1,.nonce=2,.ticket=1,.seq=1,.context=3,.op=LB_TITLES,.limit=10};
 if(!open_session(&a,1,2)||!request(&a,&m))return 1;
 PROBE("page completion may manufacture PICK stage",finish(&a,1,1,true)&&a.stage!=0,0);
 printf("sizeof Session=%zu Msg=%zu\n",sizeof(Session),sizeof(Msg));
 return 0;
}
