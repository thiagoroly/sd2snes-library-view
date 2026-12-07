#include "codec.c"
const unsigned fw_sizes[]={sizeof(Session),sizeof(Query),sizeof(Context)};
bool fw_exchange(Session*s,const uint8_t*i,size_t n,uint8_t*o,size_t out,uint32_t epoch,uint32_t token,bool compatible){return exchange(s,i,n,o,out,epoch,token,compatible);}
bool fw_complete(Session*s,uint32_t epoch,uint32_t ticket,const uint8_t*b,size_t n){return complete(s,epoch,ticket,b,n);}
bool fw_restore(Session*s,uint32_t epoch,uint32_t token,uint32_t context,uint32_t ticket,uint32_t ordinal,const uint8_t*p,size_t n){return restore_once(s,epoch,token,context,ticket,ordinal,p,n);}
