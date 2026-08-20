#include "config.h"
#include <string.h>
#include "library_index.h"

static const uint8_t libidx_magic[8] = { 'S','2','L','I','B','I','D','X' };

static uint16_t rd16(const uint8_t *p) {
  return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static uint32_t rd32(const uint8_t *p) {
  return (uint32_t)p[0] |
         ((uint32_t)p[1] << 8) |
         ((uint32_t)p[2] << 16) |
         ((uint32_t)p[3] << 24);
}

static int read_exact(FIL *f, void *dst, uint32_t len) {
  UINT got = 0;
  if(f_read(f, dst, len, &got) != FR_OK) return 0;
  return got == len;
}

library_index_status_t library_index_open_status(library_index_t *idx) {
  uint8_t h[LIBRARY_INDEX_HEADER_SIZE];
  uint32_t actual_size;
  FRESULT fr;
  library_index_status_t bad_status = LIBIDX_STATUS_CORRUPT;

  if(!idx) return LIBIDX_STATUS_IO;
  memset(idx, 0, sizeof(*idx));
  fr = f_open(&idx->file, (const TCHAR*)LIBRARY_INDEX_PATH, FA_READ);
  if(fr != FR_OK) {
    if(fr == FR_NO_FILE || fr == FR_NO_PATH) return LIBIDX_STATUS_MISSING;
    return LIBIDX_STATUS_IO;
  }

  actual_size = (uint32_t)f_size(&idx->file);
  if(actual_size < LIBRARY_INDEX_HEADER_SIZE || !read_exact(&idx->file, h, sizeof(h))) goto bad;
  if(memcmp(h, libidx_magic, sizeof(libidx_magic))) goto bad;
  if(rd16(h + 8) != LIBRARY_INDEX_VERSION ||
     rd16(h + 10) != LIBRARY_INDEX_HEADER_SIZE ||
     rd16(h + 12) != LIBRARY_INDEX_RECORD_SIZE) {
    bad_status = LIBIDX_STATUS_UNSUPPORTED;
    goto bad;
  }

  idx->record_count = rd32(h + 16);
  idx->records_offset = rd32(h + 20);
  idx->strings_offset = rd32(h + 24);
  idx->file_size = rd32(h + 28);

  if(idx->file_size != actual_size) goto bad;
  if(idx->records_offset < LIBRARY_INDEX_HEADER_SIZE) goto bad;
  if(idx->strings_offset < idx->records_offset) goto bad;
  if(idx->strings_offset > idx->file_size) goto bad;
  if(idx->record_count > (idx->strings_offset - idx->records_offset) / LIBRARY_INDEX_RECORD_SIZE) goto bad;
  if(idx->records_offset + idx->record_count * LIBRARY_INDEX_RECORD_SIZE != idx->strings_offset) goto bad;

  idx->open = 1;
  return LIBIDX_STATUS_OK;

bad:
  f_close(&idx->file);
  memset(idx, 0, sizeof(*idx));
  return bad_status;
}

int library_index_open(library_index_t *idx) {
  return library_index_open_status(idx) == LIBIDX_STATUS_OK;
}

void library_index_close(library_index_t *idx) {
  if(!idx) return;
  if(idx->open) f_close(&idx->file);
  memset(idx, 0, sizeof(*idx));
}

int library_index_read_record(library_index_t *idx, uint32_t n, library_index_record_t *out) {
  uint8_t b[LIBRARY_INDEX_RECORD_SIZE];
  uint32_t pos;
  uint32_t table_size;
  if(!idx || !idx->open || !out || n >= idx->record_count) return 0;
  pos = idx->records_offset + n * LIBRARY_INDEX_RECORD_SIZE;
  if(pos > idx->strings_offset || LIBRARY_INDEX_RECORD_SIZE > idx->strings_offset - pos) return 0;
  if(f_lseek(&idx->file, pos) != FR_OK || !read_exact(&idx->file, b, sizeof(b))) return 0;

  out->path_off = rd32(b + 0);
  out->title_off = rd32(b + 4);
  out->developer_off = rd32(b + 8);
  out->genre_off = rd32(b + 12);
  out->special_chip_off = rd32(b + 16);
  out->players_off = rd32(b + 20);
  out->region_off = rd32(b + 24);
  out->release_label_off = rd32(b + 28);
  out->group_id = rd32(b + 32);
  out->year = rd16(b + 36);
  out->revision = b[38];
  out->release_kind = b[39];
  out->flags = b[40];
  out->players_max = b[41];
  out->genre_rank = rd16(b + 42);
  out->developer_rank = rd16(b + 44);
  out->special_chip_rank = rd16(b + 46);

  if(out->release_kind > LIBIDX_RELEASE_SPECIAL) return 0;
  if(out->release_kind == LIBIDX_RELEASE_NORMAL && out->revision == LIBRARY_INDEX_REVISION_UNKNOWN) {
    /* Normal rows need a comparable revision. Manager emits 0 for an original/non-Rev ROM. */
    return 0;
  }
  if(out->release_kind == LIBIDX_RELEASE_SPECIAL && out->revision != LIBRARY_INDEX_REVISION_UNKNOWN) return 0;

  /* Every referenced string must begin inside the string table. Offset 0 is its mandatory empty
   * sentinel. Reject corrupt offsets here so callers can treat a record as all-or-nothing. */
  table_size = idx->file_size - idx->strings_offset;
#define CHECK_STR_OFF(x) do { if((x) >= table_size && (x) != 0) return 0; } while(0)
  CHECK_STR_OFF(out->path_off);
  CHECK_STR_OFF(out->title_off);
  CHECK_STR_OFF(out->developer_off);
  CHECK_STR_OFF(out->genre_off);
  CHECK_STR_OFF(out->special_chip_off);
  CHECK_STR_OFF(out->players_off);
  CHECK_STR_OFF(out->region_off);
  CHECK_STR_OFF(out->release_label_off);
#undef CHECK_STR_OFF
  return 1;
}

int library_index_read_string(library_index_t *idx, uint32_t rel_off, char *dst, uint32_t dst_size) {
  uint32_t table_size;
  uint32_t pos;
  uint32_t n = 0;
  UINT got;
  uint8_t c;

  if(!dst || dst_size == 0) return 0;
  dst[0] = 0;
  if(!idx || !idx->open) return 0;
  table_size = idx->file_size - idx->strings_offset;
  if(rel_off >= table_size) return 0;
  pos = idx->strings_offset + rel_off;
  if(f_lseek(&idx->file, pos) != FR_OK) return 0;

  /* Read bytewise because strings are only touched for visible/comparison records, never bulk-loaded.
   * A later cache can optimize this without changing the on-card contract. */
  while(pos++ < idx->file_size) {
    got = 0;
    if(f_read(&idx->file, &c, 1, &got) != FR_OK || got != 1) return 0;
    if(c == 0) { dst[n] = 0; return 1; }
    if(n + 1 < dst_size) dst[n++] = (char)c;
  }
  dst[n] = 0;
  return 0; /* unterminated/corrupt string */
}


int library_index_record_path_exists(library_index_t *idx, const library_index_record_t *rec) {
  char path[LIBRARY_INDEX_STRING_MAX + 1];
  FILINFO info;
  if(!idx || !rec) return 0;
  if(!library_index_read_string(idx, rec->path_off, path, sizeof(path)) || !path[0]) return 0;
  if(f_stat((const TCHAR*)path, &info) != FR_OK) return 0;
  return (info.fattrib & AM_DIR) == 0;
}


int library_index_dirty_marker_present(void) {
  FILINFO info;
  return f_stat((const TCHAR*)LIBRARY_INDEX_DIRTY_PATH, &info) == FR_OK && (info.fattrib & AM_DIR) == 0;
}
