#ifndef I1_MANIFEST_H
#define I1_MANIFEST_H
#include <stdint.h>
#define I1_MANIFEST_APPROVED 0
/* candidate menu SHA256 c5491ce8a7f994d049c8630ab09180ddd01d426c3342798b2beab0fc86da5b6a */
#define I1_BOOT_IMAGE_CRC 0xebca7c2du
static const struct {uint32_t offset,size,crc;} i1_ranges[] = {
 {0xfc36u,0x271u,0x54ac169au},
 {0x19f24u,0x4u,0xe654d4d3u},
 {0x1c2a1u,0x17u,0x0a9fcd85u},
 {0x1fedfu,0xd3u,0x305b1420u},
 {0x2fe96u,0x10bu,0xa6164786u},
 {0x56616u,0x177eu,0xedac4f0fu},
};
#define I1_RANGE_COUNT (sizeof(i1_ranges)/sizeof(i1_ranges[0]))
#endif
