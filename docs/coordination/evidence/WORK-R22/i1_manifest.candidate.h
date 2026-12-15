#ifndef I1_MANIFEST_H
#define I1_MANIFEST_H
#include <stdint.h>
#define I1_MANIFEST_APPROVED 0
/* candidate menu SHA256 5508b1426587359bfc4f373da07dcf3b131515b857a50fa0804556e8ea465e03 */
#define I1_BOOT_IMAGE_CRC 0xafe144ddu
static const struct {uint32_t offset,size,crc;} i1_ranges[] = {
 {0xfc36u,0x24eu,0xc54f0fb6u},
 {0x19f24u,0x4u,0xe654d4d3u},
 {0x1c2a1u,0x17u,0x0a9fcd85u},
 {0x56616u,0x1592u,0xa0e3c526u},
};
#define I1_RANGE_COUNT (sizeof(i1_ranges)/sizeof(i1_ranges[0]))
#endif
