#define main author_main
#include "lifecycle-host.c"
#undef main
Session measured_session;
const unsigned measured_sizes[]={sizeof(Session),sizeof(Msg)};
bool measure_request(Session *session,const Msg *message){return request(session,message);}
bool measure_finish(Session *session,uint32_t token,uint32_t ticket,bool pick){return finish(session,token,ticket,pick);}
bool measure_path(const uint8_t *path,size_t length){return path_ok(path,length);}
