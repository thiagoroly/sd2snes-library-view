#include "pipeline.c"
cache measured_cache;
reader measured_reader;
pipeline measured_pipeline;
const unsigned measured_sizes[]={sizeof(cache),sizeof(reader),sizeof(pipeline),sizeof(cursor)};
result measure_open(reader *r,uint32_t epoch,unsigned cpu,unsigned io){
 return tick(r,epoch,cpu,io,0);
}
result measure_page(pipeline *p,uint32_t epoch,unsigned cpu,unsigned io){
 return pump(p,epoch,cpu,io,0);
}
result measure_start(pipeline*p,reader*r,uint32_t epoch,uint32_t context,const uint8_t*q,unsigned qn,unsigned limit,uint64_t ceiling,stat_fn stat,void*sc,perm_fn perm,void*pc,const cursor*request){
 return start(p,r,epoch,context,q,qn,limit,ceiling,stat,sc,perm,pc,request);
}
