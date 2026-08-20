#ifndef _LIBRARY_INDEX_H
#define _LIBRARY_INDEX_H

#include CONFIG_MCU_H
#include "ff.h"

#define LIBRARY_INDEX_PATH "/sd2snes/library.idx"
#define LIBRARY_INDEX_DIRTY_PATH "/sd2snes/library.dirty"
#define LIBRARY_INDEX_VERSION 1
#define LIBRARY_INDEX_HEADER_SIZE 32
#define LIBRARY_INDEX_RECORD_SIZE 48
#define LIBRARY_INDEX_STRING_MAX 255
#define LIBRARY_INDEX_REVISION_UNKNOWN 0xff

#define LIBIDX_FLAG_MATCHED_GAMEDB 0x01

#define LIBIDX_RELEASE_UNKNOWN 0
#define LIBIDX_RELEASE_NORMAL  1
#define LIBIDX_RELEASE_SPECIAL 2

typedef struct {
  uint32_t path_off;
  uint32_t title_off;
  uint32_t developer_off;
  uint32_t genre_off;
  uint32_t special_chip_off;
  uint32_t players_off;
  uint32_t region_off;
  uint32_t release_label_off;
  uint32_t group_id;
  uint16_t year;
  /* 0 = original/Rev 0, 1 = Rev 1, ...; 0xff = unknown/not applicable. */
  uint8_t revision;
  /* LIBIDX_RELEASE_*; special variants must not outrank normal revisions automatically. */
  uint8_t release_kind;
  uint8_t flags;
  /* Precomputed sort projections from the Web Manager. 0 means unknown and is
   * deliberately ordered last in either direction. */
  uint8_t players_max;
  uint16_t genre_rank;
  uint16_t developer_rank;
  uint16_t special_chip_rank;
} library_index_record_t;

typedef enum {
  LIBIDX_STATUS_OK = 0,
  LIBIDX_STATUS_MISSING = 1,
  LIBIDX_STATUS_UNSUPPORTED = 2,
  LIBIDX_STATUS_CORRUPT = 3,
  LIBIDX_STATUS_IO = 4
} library_index_status_t;

typedef struct {
  FIL file;
  uint32_t record_count;
  uint32_t records_offset;
  uint32_t strings_offset;
  uint32_t file_size;
  uint8_t open;
} library_index_t;

/* Open + validate /sd2snes/library.idx. Returns 1 on success, 0 on any malformed/missing index. */
int library_index_open(library_index_t *idx);
/* Same validation as library_index_open(), but reports why the index could not be used. */
library_index_status_t library_index_open_status(library_index_t *idx);
void library_index_close(library_index_t *idx);

/* Read one fixed-size release record. Returns 1 on success, 0 on out-of-range/I/O failure. */
int library_index_read_record(library_index_t *idx, uint32_t n, library_index_record_t *out);

/* Read a UTF-8 NUL-terminated string by its string-table-relative offset. Always NUL-terminates dst.
 * Returns 1 on success (including the empty string at offset 0), 0 on malformed offset/I/O failure. */
int library_index_read_string(library_index_t *idx, uint32_t rel_off, char *dst, uint32_t dst_size);

/* Resolve + stat the ROM path referenced by a record. Used only while materializing visible
 * Library rows, so a stale index cannot expose a dead entry that later fails at boot. */
int library_index_record_path_exists(library_index_t *idx, const library_index_record_t *rec);
/* Marker written by Web Manager when the ROM tree changed but a fully verified index has not yet committed. */
int library_index_dirty_marker_present(void);

#endif
