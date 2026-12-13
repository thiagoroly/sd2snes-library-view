#ifndef I1_MANIFEST_H
#define I1_MANIFEST_H
#include <stdint.h>
#define I1_MANIFEST_APPROVED 0
/* candidate menu SHA256 d805801035d7740051e45a606ef10bd66e94a0a82ab94c6488109f9766679bf5 */
#define I1_BOOT_IMAGE_CRC 0x866ce852u
static const struct {uint32_t offset,size,crc;} i1_ranges[] = {
 {0xfc36u,0x1e3u,0x4534b603u},
 {0x19f24u,0x4u,0xe4126a8au},
 {0x1c2a1u,0x17u,0x0a9fcd85u},
 {0x56616u,0x126fu,0x20e9d54au},
};
#define I1_RANGE_COUNT (sizeof(i1_ranges)/sizeof(i1_ranges[0]))
#endif
