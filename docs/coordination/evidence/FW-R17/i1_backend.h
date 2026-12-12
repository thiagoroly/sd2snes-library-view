#ifndef LIBRARY_I1_BACKEND_H
#define LIBRARY_I1_BACKEND_H
#include <stdint.h>
#include <stddef.h>
/* LM owns read-only FIL and adapter, opens once per terminal session.
 * open returns 0 (including deferred NOINDEX/dirty status) or fatal.
 * start raw48 + assigned context: 0 accepted (step next), or 4/5/6/7/9 terminal.
 * step: 0 pending, 1 exact terminal completion, -1 fatal. No asynchronous callbacks.
 * stop idempotent, closes FIL, invalidates all reader/cursor state. */
int i1_lm_open(uint32_t epoch,uint32_t token,uint32_t nonce);
int i1_lm_start(const uint8_t raw[48],uint32_t assigned);
int i1_lm_step(uint32_t epoch,uint8_t *out,size_t cap,size_t *len);
void i1_lm_stop(void);
void i1_wire_init(void);
void i1_wire_stop(void);
int i1_wire_pump(void);
int i1_wire_exchange(const uint8_t in[12],uint8_t out[12],uint32_t epoch,uint32_t token);
#endif
