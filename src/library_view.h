#ifndef _LIBRARY_VIEW_H
#define _LIBRARY_VIEW_H

#include CONFIG_MCU_H
#include "library_index.h"

#define LIBRARY_VIEW_MAX_REGION_PREFS 8
#define LIBRARY_VIEW_MAX_SORT_FIELDS  6
#define LIBRARY_VIEW_SEARCH_MAX       12

#define LIBVIEW_REV_LATEST   0
#define LIBVIEW_REV_ORIGINAL 1

#define LIBVIEW_SORT_NONE         0
#define LIBVIEW_SORT_NAME         1
#define LIBVIEW_SORT_GENRE        2
#define LIBVIEW_SORT_YEAR         3
#define LIBVIEW_SORT_DEVELOPER    4
#define LIBVIEW_SORT_PLAYERS      5
#define LIBVIEW_SORT_SPECIAL_CHIP 6

#define LIBVIEW_SORT_ASC  0
#define LIBVIEW_SORT_DESC 1

typedef struct {
  uint8_t field;
  uint8_t direction;
} library_view_sort_t;

typedef struct {
  uint8_t group_regional_variants;
  uint8_t revision_preference;
  uint8_t region_count;
  char region[LIBRARY_VIEW_MAX_REGION_PREFS][8];
  uint8_t sort_count;
  library_view_sort_t sort[LIBRARY_VIEW_MAX_SORT_FIELDS];
  char search[LIBRARY_VIEW_SEARCH_MAX + 1];
} library_view_prefs_t;

/* Build a virtual ROM directory in the same SRAM format consumed by the existing
 * SNES file browser. `base_addr` is normally SRAM_DIR_ADDR. The visible name is
 * the selected release title; a hidden uint32 record number follows its NUL.
 *
 * Regional grouping is release-safe: explicit region preferences are tried in
 * order; any GameDB bucket not listed remains eligible as a deterministic
 * fallback instead of being discarded. Sort criteria are evaluated left to
 * right; Name ASC is appended implicitly as the final tie-break when Name is not
 * explicitly present.
 *
 * Returns the number of visible entries. The resulting pointer table is always
 * NUL-terminated when base_addr has room for at least one pointer.
 */
uint16_t library_view_build(library_index_t *idx,
                            uint32_t base_addr,
                            const library_view_prefs_t *prefs,
                            uint16_t *missing_paths);

/* Read the hidden library-index record number from a virtual directory entry.
 * `dirent` is the 32-bit pointer-table element, not its table index.
 */
int library_view_record_for_dirent(uint32_t dirent, uint32_t *record_no);
/* Main Library synthetic rows also store the number of releases present on-card for the same GameDB group. Returns 1 for ungrouped rows. */
uint8_t library_view_variant_count_for_dirent(uint32_t dirent);
uint8_t library_view_preferred_for_dirent(uint32_t dirent);

/* Build a synthetic directory containing every release that belongs to the same
 * GameDB group as `selected_record_no`. Unlike the main Library View, nothing is
 * collapsed: every regional revision and special distribution remains visible.
 * Entries are ordered by preferred region, then normal-before-special, then by
 * revision preference. The hidden record number keeps boot/info/patch actions
 * bound to the exact release selected by the user.
 */
uint16_t library_view_build_versions(library_index_t *idx,
                                     uint32_t base_addr,
                                     uint32_t selected_record_no,
                                     const library_view_prefs_t *prefs,
                                     uint16_t *missing_paths);

#endif
