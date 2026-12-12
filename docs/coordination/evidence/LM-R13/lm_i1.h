#ifndef LM_I1_H
#define LM_I1_H
#include <stdint.h>
#include <stddef.h>
/* Single session, static MCU-owned storage; non-reentrant synchronous callbacks.
 * No heap, no native return, no PICK. Owner must close FIL after stop. */
enum lm_status { LM_LOCK=-1, LM_PENDING=0, LM_TERMINAL=1 };
enum lm_availability { LM_PRESENT=0, LM_MISSING=1, LM_STAT_IO=2 };
typedef size_t (*lm_read)(void*,uint32_t,void*,size_t);
typedef enum lm_availability (*lm_stat)(void*,const uint8_t*);
typedef uint64_t (*lm_clock)(void*);
int lm_i1_init(lm_read,void*,uint32_t,lm_stat,void*,lm_clock,void*,uint32_t,uint32_t,uint32_t);
int lm_i1_start(const uint8_t raw[48],uint32_t assigned,uint32_t epoch);
int lm_i1_step(uint32_t epoch,unsigned cpu,unsigned io);
const uint8_t *lm_i1_output(size_t *length);
void lm_i1_stop(void);
size_t lm_i1_storage_bytes(void);
#endif
