#define main author_main
#include "codec-host.c"
#undef main
Session measured_session;
const unsigned measured_sizes[]={sizeof(Session),sizeof(Query),sizeof(Context)};
bool measure_exchange(Session*s,const uint8_t*i,size_t n,uint8_t*o,size_t out,uint32_t epoch,uint32_t token,bool compatible){
 return exchange(s,i,n,o,out,epoch,token,compatible);
}
bool measure_complete(Session*s,uint32_t epoch,uint32_t ticket,const uint8_t*b,size_t n){return complete(s,epoch,ticket,b,n);}
