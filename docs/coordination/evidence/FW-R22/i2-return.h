/* Host-only reference transition guard; no hardware or wire opcodes. */
#ifndef I2_RETURN_H
#define I2_RETURN_H
#include <stdint.h>
typedef enum { I2_LIVE,I2_RETIRED,I2_RESET_PENDING,I2_RESTORING,I2_NATIVE,I2_LOCKED } i2_phase;
typedef struct {uint32_t token,nonce,context,ticket,generation;} i2_identity;
typedef struct {i2_phase phase;i2_identity id;} i2_return;
static inline int i2_equal(i2_identity a,i2_identity b){
 return a.token==b.token && a.nonce==b.nonce && a.context==b.context &&
 a.ticket==b.ticket && a.generation==b.generation;
}
static inline int i2_fail(i2_return *s){s->phase=I2_LOCKED;return 0;}
static inline int i2_prepare(i2_return *s,i2_identity q,int negotiated,int close_consumed,int drained,int reset){
 if(s->phase!=I2_LIVE||!negotiated||!close_consumed||!drained||reset||
 !s->id.token||!s->id.nonce||!s->id.context||!s->id.ticket||!s->id.generation||
 !i2_equal(s->id,q))return i2_fail(s);
 s->phase=I2_RETIRED;return 1;
}
static inline int i2_commit(i2_return *s,i2_identity q,int spin,int drained,int reset){
 if(s->phase!=I2_RETIRED||!spin||!drained||reset||!i2_equal(s->id,q))return i2_fail(s);
 s->phase=I2_RESET_PENDING;return 1;
}
static inline int i2_restore(i2_return *s,int reset_readback,int drained){
 if(s->phase!=I2_RESET_PENDING||!reset_readback||!drained)return i2_fail(s);
 s->phase=I2_RESTORING;return 1;
}
static inline int i2_native(i2_return *s,uint32_t new_generation,int proof,int fresh_ready,int late_writer){
 if(s->phase!=I2_RESTORING||!proof||!fresh_ready||late_writer||
 !new_generation||new_generation<=s->id.generation)return i2_fail(s);
 s->phase=I2_NATIVE;return 1;
}
#endif
