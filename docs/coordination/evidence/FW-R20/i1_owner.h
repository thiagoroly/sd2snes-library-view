#ifndef LIBRARY_I1_OWNER_H
#define LIBRARY_I1_OWNER_H
#include <stdint.h>
extern volatile uint8_t i1_offline;
/* Generated manifest must define exact linked immutable executable ranges.
 * Default refuses all admission; no positive marker without proof. */
int i1_owner_acquire(uint32_t *epoch,uint32_t *token);
int i1_owner_can_publish(void);
void i1_owner_sysinfo_exit(void);
void i1_owner_restage_begin(void);
void i1_owner_restage_end(int ok);
void i1_owner_audio_stopped(void);
void i1_owner_invalidate(void);
void i1_owner_disarm(void);
void i1_owner_native_command(uint8_t cmd);
void i1_owner_mapper_change(void);
void i1_owner_offline_boot(void);
void i1_owner_menu_loaded(void);
void library_i1_enter(void) __attribute__((noreturn));
#endif
