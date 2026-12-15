#ifndef I1_MANIFEST_H
#define I1_MANIFEST_H
#include <stdint.h>
#define I1_MANIFEST_APPROVED 0
/* candidate menu SHA256 06f7b0817a26377cbaa4fd9bd8de59d29f503d1d234342db20158893ec369e91 */
#define I1_BOOT_IMAGE_CRC 0x81986ee3u
static const struct {uint32_t offset,size,crc;} i1_ranges[] = {
 {0xfc36u,0x24eu,0xd12a56e0u},
 {0x19f24u,0x4u,0xe654d4d3u},
 {0x1c2a1u,0x17u,0x0a9fcd85u},
 {0x56616u,0x1767u,0x4d0c442cu},
};
#define I1_RANGE_COUNT (sizeof(i1_ranges)/sizeof(i1_ranges[0]))
#endif
