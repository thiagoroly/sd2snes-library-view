#include "pipeline.c"
const unsigned lm_sizes[]={sizeof(cache),sizeof(reader),sizeof(pipeline),sizeof(pick),sizeof(row),sizeof(cursor)};
result lm_open(reader*r,uint32_t e,unsigned c,unsigned i){return tick(r,e,c,i,0);}
result lm_page(pipeline*p,uint32_t e,unsigned c,unsigned i){return pump(p,e,c,i,0);}
result lm_start(pipeline*p,reader*r,uint32_t e,uint32_t ctx,unsigned v,unsigned kk,uint32_t key,const uint8_t*q,unsigned qn,unsigned l,uint64_t b,stat_fn s,void*sc,perm_fn f,void*fc,const cursor*k){
 return start_view(p,r,e,ctx,v,kk,key,q,qn,l,b,s,sc,f,fc,k);
}
result lm_pick_begin(pick*k,pipeline*p,uint32_t e,uint32_t o,uint64_t budget){return pick_begin(k,p,e,o,budget);}
result lm_pick_tick(pick*k,uint32_t e,unsigned c,unsigned i){return pick_tick(k,e,c,i,0);}
result lm_pick_copy(pick*k,uint8_t*out,size_t cap){return pick_copy(k,out,cap);}
