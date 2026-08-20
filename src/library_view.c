#include "config.h"
#include <string.h>
#include "uart.h"
#include "library_view.h"
#include "filetypes.h"
#include "memory.h"
#include "sort.h"

/* One bank is enough for 16K compact GameDB group ids (4 bytes each), matching
 * the existing browser's hard 16K-entry ceiling. This scratch bank aliases the
 * game-info tile staging bank and is used only while rebuilding the Library list;
 * opening Game Info reloads its tiles afterwards.
 */
#define LIBVIEW_GROUP_SCRATCH_ADDR SRAM_LIBRARY_GROUPS_ADDR
#define LIBVIEW_GROUP_SCRATCH_END  SRAM_GAMEINFO_TMAP_ADDR
#define LIBVIEW_MAX_GROUP_ID       ((LIBVIEW_GROUP_SCRATCH_END - LIBVIEW_GROUP_SCRATCH_ADDR) / 4 - 1)

static int read_region(library_index_t *idx,
                       const library_index_record_t *rec,
                       char *region,
                       uint32_t size) {
  if(!region || size == 0) return 0;
  region[0] = 0;
  if(!library_index_read_string(idx, rec->region_off, region, size)) return 0;
  return region[0] != 0;
}

static uint8_t region_rank_for_string(const char *region,
                                      const library_view_prefs_t *prefs) {
  uint8_t i;
  if(!region || !region[0]) return 0xfe;
  if(!prefs || prefs->region_count == 0) return 0;
  for(i = 0; i < prefs->region_count && i < LIBRARY_VIEW_MAX_REGION_PREFS; i++) {
    if(!strcasecmp(region, prefs->region[i])) return i;
  }
  /* Every other GameDB region is still a valid release.  It follows the
   * explicitly preferred buckets; candidate_is_better() then orders two such
   * fallbacks by bucket name so the result never depends on index insertion
   * order. */
  return 0xfd;
}


static int search_char_eq(unsigned char a, unsigned char b) {
  if(a >= 'a' && a <= 'z') a -= ('a' - 'A');
  if(b >= 'a' && b <= 'z') b -= ('a' - 'A');
  return a == b;
}

static int title_matches_search(library_index_t *idx,
                                const library_index_record_t *rec,
                                const library_view_prefs_t *prefs) {
  char title[LIBRARY_INDEX_STRING_MAX + 1];
  const char *q;
  uint32_t i, j;
  if(!prefs || !prefs->search[0]) return 1;
  if(!library_index_read_string(idx, rec->title_off, title, sizeof(title))) return 0;
  q = prefs->search;
  for(i = 0; title[i]; i++) {
    for(j = 0; q[j] && title[i+j] && search_char_eq((unsigned char)title[i+j], (unsigned char)q[j]); j++);
    if(!q[j]) return 1;
  }
  return 0;
}
static uint8_t kind_rank(uint8_t kind) {
  if(kind == LIBIDX_RELEASE_NORMAL) return 0;
  if(kind == LIBIDX_RELEASE_SPECIAL) return 1;
  return 2;
}

static int candidate_is_better(library_index_t *idx,
                               const library_index_record_t *cand,
                               uint32_t cand_no,
                               const library_index_record_t *cur,
                               uint32_t cur_no,
                               const library_view_prefs_t *prefs) {
  char cand_region[16], cur_region[16];
  uint8_t cr, rr, ck, rk;
  int c;
  (void)cand_no;
  (void)cur_no;

  read_region(idx, cand, cand_region, sizeof(cand_region));
  read_region(idx, cur, cur_region, sizeof(cur_region));
  cr = region_rank_for_string(cand_region, prefs);
  rr = region_rank_for_string(cur_region, prefs);
  if(cr != rr) return cr < rr;

  /* Both are valid but unlisted buckets: use a stable fallback order.  This is
   * deliberately NOT a filename heuristic; the strings are canonical GameDB
   * region buckets written by the Manager. */
  if(cr == 0xfd) {
    c = strcasecmp(cand_region, cur_region);
    if(c) return c < 0;
  }

  ck = kind_rank(cand->release_kind);
  rk = kind_rank(cur->release_kind);
  if(ck != rk) return ck < rk;

  if(cand->release_kind == LIBIDX_RELEASE_NORMAL &&
     cur->release_kind == LIBIDX_RELEASE_NORMAL &&
     cand->revision != cur->revision) {
    if(prefs && prefs->revision_preference == LIBVIEW_REV_ORIGINAL)
      return cand->revision < cur->revision;
    return cand->revision > cur->revision;
  }

  return 0;
}

static int cmp_unknown_last_int(uint32_t a, uint32_t b, uint8_t desc) {
  int au = (a == 0), bu = (b == 0);
  if(au != bu) return au ? 1 : -1;
  if(au) return 0;
  if(a == b) return 0;
  if(desc) return a > b ? -1 : 1;
  return a < b ? -1 : 1;
}

typedef struct {
  uint16_t year;
  uint8_t players_max;
  uint16_t genre_rank;
  uint16_t developer_rank;
  uint16_t special_chip_rank;
} library_hidden_sortkey_t;

static int hidden_sortkey(uint32_t dirent, library_hidden_sortkey_t *out) {
  uint32_t addr;
  char title[LIBRARY_INDEX_STRING_MAX + 1];
  uint32_t len, k;
  if(!out || !dirent || (dirent >> 24) != TYPE_ROM) return 0;
  addr = (dirent & 0x00ffffffUL) + SRAM_MENU_ADDR;
  sram_readstrn(title, addr + 6, sizeof(title));
  len = strlen(title);
  k = addr + 6 + len + 1 + 4; /* skip hidden record_no */
  out->year = sram_readshort(k);
  out->players_max = sram_readbyte(k + 2);
  out->genre_rank = sram_readshort(k + 3);
  out->developer_rank = sram_readshort(k + 5);
  out->special_chip_rank = sram_readshort(k + 7);
  return 1;
}

static int cmp_visible_name(uint32_t elem_a, uint32_t elem_b, uint8_t desc) {
  char a[SORT_STRLEN+1], b[SORT_STRLEN+1];
  int c;
  sort_getstring_for_dirent(a, elem_a);
  sort_getstring_for_dirent(b, elem_b);
  c = strcasecmp(a, b);
  return desc ? -c : c;
}

static int library_sort_cmp(uint32_t elem_a, uint32_t elem_b, void *opaque) {
  const library_view_prefs_t *prefs = (const library_view_prefs_t*)opaque;
  library_hidden_sortkey_t a, b;
  uint8_t i;
  int c;

  if(!hidden_sortkey(elem_a, &a) || !hidden_sortkey(elem_b, &b))
    return cmp_visible_name(elem_a, elem_b, 0);

  for(i = 0; prefs && i < prefs->sort_count && i < LIBRARY_VIEW_MAX_SORT_FIELDS; i++) {
    const library_view_sort_t *s = &prefs->sort[i];
    uint8_t d = s->direction == LIBVIEW_SORT_DESC;
    switch(s->field) {
      case LIBVIEW_SORT_NAME:
        c = cmp_visible_name(elem_a, elem_b, d); break;
      case LIBVIEW_SORT_GENRE:
        c = cmp_unknown_last_int(a.genre_rank, b.genre_rank, d); break;
      case LIBVIEW_SORT_YEAR:
        c = cmp_unknown_last_int(a.year, b.year, d); break;
      case LIBVIEW_SORT_DEVELOPER:
        c = cmp_unknown_last_int(a.developer_rank, b.developer_rank, d); break;
      case LIBVIEW_SORT_PLAYERS:
        c = cmp_unknown_last_int(a.players_max, b.players_max, d); break;
      case LIBVIEW_SORT_SPECIAL_CHIP:
        c = cmp_unknown_last_int(a.special_chip_rank, b.special_chip_rank, d); break;
      default:
        c = 0; break;
    }
    if(c) return c;
  }

  if(prefs) {
    for(i = 0; i < prefs->sort_count && i < LIBRARY_VIEW_MAX_SORT_FIELDS; i++)
      if(prefs->sort[i].field == LIBVIEW_SORT_NAME) return 0;
  }
  return cmp_visible_name(elem_a, elem_b, 0);
}

static void sort_virtual_library(library_index_t *idx,
                                 uint32_t base_addr,
                                 uint16_t visible,
                                 const library_view_prefs_t *prefs) {
  library_view_prefs_t fallback;
  if(visible < 2) return;
  if(!prefs || prefs->sort_count == 0) {
    memset(&fallback, 0, sizeof(fallback));
    fallback.sort_count = 1;
    fallback.sort[0].field = LIBVIEW_SORT_NAME;
    fallback.sort[0].direction = LIBVIEW_SORT_ASC;
    prefs = &fallback;
  }
  (void)idx;
  sort_dir_custom(base_addr, visible, library_sort_cmp, (void*)prefs);
}

static int write_virtual_entry(library_index_t *idx,
                               const library_index_record_t *rec,
                               uint32_t record_no,
                               uint8_t variant_count,
                               uint32_t *ptr_tbl_off,
                               uint32_t *file_tbl_off) {
  char title[LIBRARY_INDEX_STRING_MAX + 1];
  char path[LIBRARY_INDEX_STRING_MAX + 1];
  const char *leaf;
  uint32_t fnlen;
  static const char blank_size[6] = {' ',' ',' ',' ',' ',' '};

  if(!library_index_read_string(idx, rec->title_off, title, sizeof(title))) return 0;
  if(!title[0]) {
    if(!library_index_read_string(idx, rec->path_off, path, sizeof(path))) return 0;
    leaf = strrchr(path, '/');
    leaf = leaf ? leaf + 1 : path;
    strncpy(title, leaf, sizeof(title)-1);
    title[sizeof(title)-1] = 0;
    {
      char *dot = strrchr(title, '.');
      if(dot) *dot = 0;
    }
  }

  fnlen = strlen(title);
  /* Existing browser string region is C3..C7. Hidden record_no adds 4 bytes
   * after the ordinary NUL and is invisible to all legacy menu rendering. */
  /* Hidden key: record_no (4), year (2), players_max (1), genre/developer/chip ranks (2 each).
   * Keeping it in the synthetic row means sorting thousands of entries never seeks library.idx. */
  if(*file_tbl_off + 6 + fnlen + 1 + 15 >= SRAM_DIR_STRINGS_END) return 0;

  sram_writeblock(blank_size, *file_tbl_off, 6);
  sram_writeblock(title, *file_tbl_off + 6, fnlen + 1);
  {
    uint32_t k = *file_tbl_off + 6 + fnlen + 1;
    sram_writelong(record_no, k);
    sram_writeshort(rec->year, k + 4);
    sram_writebyte(rec->players_max, k + 6);
    sram_writeshort(rec->genre_rank, k + 7);
    sram_writeshort(rec->developer_rank, k + 9);
    sram_writeshort(rec->special_chip_rank, k + 11);
    sram_writebyte(variant_count ? variant_count : 1, k + 13);
    sram_writebyte(0, k + 14); /* preferred marker is only meaningful in Versions */
  }
  sram_writelong((*file_tbl_off - SRAM_MENU_ADDR) | ((uint32_t)TYPE_ROM << 24), *ptr_tbl_off);

  *file_tbl_off += 6 + fnlen + 1 + 15;
  *ptr_tbl_off += 4;
  return 1;
}

uint16_t library_view_build(library_index_t *idx,
                            uint32_t base_addr,
                            const library_view_prefs_t *prefs,
                            uint16_t *missing_paths) {
  uint32_t n;
  uint32_t ptr_tbl_off = base_addr;
  uint32_t file_tbl_off = SRAM_DIR_STRINGS_ADDR;
  uint32_t max_group_id = 0;
  uint16_t visible = 0;
  library_index_record_t rec, cur;

  /* A valid empty table is useful to the caller even when the index is absent. */
  if(missing_paths) *missing_paths = 0;
  sram_writelong(0, ptr_tbl_off);
  if(!idx || !idx->open) return 0;

  if(!prefs || !prefs->group_regional_variants) {
    for(n = 0; n < idx->record_count && visible < 16000; n++) {
      if(!library_index_read_record(idx, n, &rec)) continue;
      if(!library_index_record_path_exists(idx, &rec)) { if(missing_paths && *missing_paths != 0xffff) (*missing_paths)++; continue; }
      if(!title_matches_search(idx, &rec, prefs)) continue;
      if(!write_virtual_entry(idx, &rec, n, 1, &ptr_tbl_off, &file_tbl_off)) break;
      visible++;
    }
    sram_writelong(0, ptr_tbl_off);
    sort_virtual_library(idx, base_addr, visible, prefs);
    return visible;
  }

  /* Pass 1: validate the compact group-id range actually present. group_id=0
   * deliberately means "never auto-group" and is emitted independently below. */
  for(n = 0; n < idx->record_count; n++) {
    if(!library_index_read_record(idx, n, &rec)) continue;
    if(rec.group_id > max_group_id) max_group_id = rec.group_id;
  }
  if(max_group_id > LIBVIEW_MAX_GROUP_ID) {
    /* Index violates the compact-id contract. Safer fallback: do not collapse. */
    library_view_prefs_t flat;
    if(prefs) flat = *prefs;
    else memset(&flat, 0, sizeof(flat));
    flat.group_regional_variants = 0;
    return library_view_build(idx, base_addr, &flat, missing_paths);
  }

  /* Clear only the group ids that can actually be referenced. Each 32-bit slot
   * packs selected record_no+1 in bits 0..23 and the on-card release count in
   * bits 24..31. Zero still means an unseen group. */
  if(max_group_id) {
    uint32_t off;
    for(off = 0; off <= max_group_id; off++)
      sram_writelong(0, LIBVIEW_GROUP_SCRATCH_ADDR + off * 4);
  }

  /* Pass 2: choose one representative for every GameDB group. Ungrouped ROMs
   * are emitted immediately because each is its own logical game. */
  for(n = 0; n < idx->record_count && visible < 16000; n++) {
    uint32_t state;
    uint32_t selected_plus1;
    uint32_t selected_no;
    uint8_t count;
    if(!library_index_read_record(idx, n, &rec)) continue;
    if(rec.group_id == 0) {
      if(!library_index_record_path_exists(idx, &rec)) { if(missing_paths && *missing_paths != 0xffff) (*missing_paths)++; continue; }
      if(!title_matches_search(idx, &rec, prefs)) continue;
      if(!write_virtual_entry(idx, &rec, n, 1, &ptr_tbl_off, &file_tbl_off)) goto done;
      visible++;
      continue;
    }
    /* For grouped games validate every release before it participates in the
     * preference election. This is intentionally done once per record: if the
     * preferred USA Rev 1 vanished but JP/Rev0 still exists, the group falls
     * through to the best surviving release instead of disappearing. */
    if(!library_index_record_path_exists(idx, &rec)) {
      if(missing_paths && *missing_paths != 0xffff) (*missing_paths)++;
      continue;
    }

    state = sram_readlong(LIBVIEW_GROUP_SCRATCH_ADDR + rec.group_id * 4);
    selected_plus1 = state & 0x00ffffffUL;
    count = (uint8_t)(state >> 24);
    if(count != 0xff) count++;
    if(!selected_plus1) {
      sram_writelong(((uint32_t)count << 24) | (n + 1), LIBVIEW_GROUP_SCRATCH_ADDR + rec.group_id * 4);
      continue;
    }
    selected_no = selected_plus1 - 1;
    if(!library_index_read_record(idx, selected_no, &cur)) {
      sram_writelong(((uint32_t)count << 24) | (n + 1), LIBVIEW_GROUP_SCRATCH_ADDR + rec.group_id * 4);
      continue;
    }
    if(candidate_is_better(idx, &rec, n, &cur, selected_no, prefs))
      selected_plus1 = n + 1;
    sram_writelong(((uint32_t)count << 24) | selected_plus1, LIBVIEW_GROUP_SCRATCH_ADDR + rec.group_id * 4);
  }

  /* Pass 3: materialize representatives. Compact group ids make this bounded
   * and avoid a RAM hash table on the MCU. */
  if(max_group_id) {
    uint32_t g;
    for(g = 1; g <= max_group_id && visible < 16000; g++) {
      uint32_t state = sram_readlong(LIBVIEW_GROUP_SCRATCH_ADDR + g * 4);
      uint32_t selected_plus1 = state & 0x00ffffffUL;
      if(!selected_plus1) continue;
      n = selected_plus1 - 1;
      if(!library_index_read_record(idx, n, &rec)) continue;
      if(!title_matches_search(idx, &rec, prefs)) continue;
      if(!write_virtual_entry(idx, &rec, n, (uint8_t)(state >> 24), &ptr_tbl_off, &file_tbl_off)) break;
      visible++;
    }
  }

done:
  sram_writelong(0, ptr_tbl_off);
  sort_virtual_library(idx, base_addr, visible, prefs);
  return visible;
}

int library_view_record_for_dirent(uint32_t dirent, uint32_t *record_no) {
  uint32_t addr;
  char title[LIBRARY_INDEX_STRING_MAX + 1];
  uint32_t len;
  if(!record_no || !dirent) return 0;
  if((dirent >> 24) != TYPE_ROM) return 0;
  addr = (dirent & 0x00ffffffUL) + SRAM_MENU_ADDR;
  sram_readstrn(title, addr + 6, sizeof(title));
  len = strlen(title);
  *record_no = sram_readlong(addr + 6 + len + 1);
  return 1;
}

uint8_t library_view_variant_count_for_dirent(uint32_t dirent) {
  uint32_t addr;
  char title[LIBRARY_INDEX_STRING_MAX + 1];
  uint32_t len;
  if(!dirent || (dirent >> 24) != TYPE_ROM) return 1;
  addr = (dirent & 0x00ffffffUL) + SRAM_MENU_ADDR;
  sram_readstrn(title, addr + 6, sizeof(title));
  len = strlen(title);
  return sram_readbyte(addr + 6 + len + 1 + 13);
}

uint8_t library_view_preferred_for_dirent(uint32_t dirent) {
  uint32_t addr;
  char title[LIBRARY_INDEX_STRING_MAX + 1];
  uint32_t len;
  if(!dirent || (dirent >> 24) != TYPE_ROM) return 0;
  addr = (dirent & 0x00ffffffUL) + SRAM_MENU_ADDR;
  sram_readstrn(title, addr + 6, sizeof(title));
  len = strlen(title);
  return sram_readbyte(addr + 6 + len + 1 + 14) ? 1 : 0;
}

/* -------------------------------------------------------------------------
 * Versions view                                                            *
 * ------------------------------------------------------------------------- */

typedef struct {
  library_index_t *idx;
  const library_view_prefs_t *prefs;
} library_versions_sort_ctx_t;

static const char *region_display_name(const char *bucket) {
  if(!bucket || !bucket[0]) return "Other";
  if(!strcasecmp(bucket, "U")) return "USA";
  if(!strcasecmp(bucket, "J")) return "Japan";
  if(!strcasecmp(bucket, "E")) return "Europe";
  if(!strcasecmp(bucket, "W")) return "World";
  return bucket;
}

static int write_virtual_version_entry(library_index_t *idx,
                                       const library_index_record_t *rec,
                                       uint32_t record_no,
                                       uint8_t preferred,
                                       uint32_t *ptr_tbl_off,
                                       uint32_t *file_tbl_off) {
  char title[LIBRARY_INDEX_STRING_MAX + 1];
  char region[24];
  char release_label[LIBRARY_INDEX_STRING_MAX + 1];
  char visible[LIBRARY_INDEX_STRING_MAX + 1];
  char suffix[96];
  uint32_t fnlen;
  static const char blank_size[6] = {' ',' ',' ',' ',' ',' '};

  title[0] = region[0] = release_label[0] = visible[0] = suffix[0] = 0;
  library_index_read_string(idx, rec->title_off, title, sizeof(title));
  library_index_read_string(idx, rec->region_off, region, sizeof(region));
  library_index_read_string(idx, rec->release_label_off, release_label, sizeof(release_label));

  if(rec->release_kind == LIBIDX_RELEASE_NORMAL && rec->revision != LIBRARY_INDEX_REVISION_UNKNOWN) {
    snprintf(suffix, sizeof(suffix), "Rev %u", (unsigned)rec->revision);
  } else if(rec->release_kind == LIBIDX_RELEASE_SPECIAL && release_label[0]) {
    strncpy(suffix, release_label, sizeof(suffix) - 1);
    suffix[sizeof(suffix) - 1] = 0;
  } else if(release_label[0]) {
    strncpy(suffix, release_label, sizeof(suffix) - 1);
    suffix[sizeof(suffix) - 1] = 0;
  } else {
    strcpy(suffix, "Other");
  }

  /* Keep the release discriminator at the beginning so it remains visible on
   * the SNES even when a long regional title scrolls horizontally. */
  snprintf(visible, sizeof(visible), "%c [%s] %s - %s",
           preferred ? '*' : ' ', region_display_name(region), suffix,
           title[0] ? title : "(untitled)");
  visible[sizeof(visible) - 1] = 0;
  fnlen = strlen(visible);

  if(*file_tbl_off + 6 + fnlen + 1 + 15 >= SRAM_DIR_STRINGS_END) return 0;
  sram_writeblock(blank_size, *file_tbl_off, 6);
  sram_writeblock(visible, *file_tbl_off + 6, fnlen + 1);
  {
    uint32_t k = *file_tbl_off + 6 + fnlen + 1;
    sram_writelong(record_no, k);
    sram_writeshort(rec->year, k + 4);
    sram_writebyte(rec->players_max, k + 6);
    sram_writeshort(rec->genre_rank, k + 7);
    sram_writeshort(rec->developer_rank, k + 9);
    sram_writeshort(rec->special_chip_rank, k + 11);
    sram_writebyte(1, k + 13);
    sram_writebyte(preferred ? 1 : 0, k + 14);
  }
  sram_writelong((*file_tbl_off - SRAM_MENU_ADDR) | ((uint32_t)TYPE_ROM << 24), *ptr_tbl_off);
  *file_tbl_off += 6 + fnlen + 1 + 15;
  *ptr_tbl_off += 4;
  return 1;
}

static int versions_sort_cmp(uint32_t elem_a, uint32_t elem_b, void *opaque) {
  library_versions_sort_ctx_t *ctx = (library_versions_sort_ctx_t*)opaque;
  uint32_t ano, bno;
  library_index_record_t a, b;
  char ar[24], br[24], al[LIBRARY_INDEX_STRING_MAX + 1], bl[LIBRARY_INDEX_STRING_MAX + 1];
  uint8_t arr, brr, ak, bk;
  int c;

  if(!ctx || !ctx->idx ||
     !library_view_record_for_dirent(elem_a, &ano) ||
     !library_view_record_for_dirent(elem_b, &bno) ||
     !library_index_read_record(ctx->idx, ano, &a) ||
     !library_index_read_record(ctx->idx, bno, &b))
    return cmp_visible_name(elem_a, elem_b, 0);

  read_region(ctx->idx, &a, ar, sizeof(ar));
  read_region(ctx->idx, &b, br, sizeof(br));
  arr = region_rank_for_string(ar, ctx->prefs);
  brr = region_rank_for_string(br, ctx->prefs);
  if(arr != brr) return arr < brr ? -1 : 1;
  if(arr == 0xfd) {
    c = strcasecmp(ar, br);
    if(c) return c;
  }

  ak = kind_rank(a.release_kind);
  bk = kind_rank(b.release_kind);
  if(ak != bk) return ak < bk ? -1 : 1;

  if(a.release_kind == LIBIDX_RELEASE_NORMAL && b.release_kind == LIBIDX_RELEASE_NORMAL &&
     a.revision != b.revision) {
    if(ctx->prefs && ctx->prefs->revision_preference == LIBVIEW_REV_ORIGINAL)
      return a.revision < b.revision ? -1 : 1;
    return a.revision > b.revision ? -1 : 1;
  }

  /* Special distributions have no meaningful revision ordering. Keep their
   * canonical GameDB/No-Intro labels stable and human-readable. */
  al[0] = bl[0] = 0;
  library_index_read_string(ctx->idx, a.release_label_off, al, sizeof(al));
  library_index_read_string(ctx->idx, b.release_label_off, bl, sizeof(bl));
  c = strcasecmp(al, bl);
  if(c) return c;
  return cmp_visible_name(elem_a, elem_b, 0);
}

uint16_t library_view_build_versions(library_index_t *idx,
                                     uint32_t base_addr,
                                     uint32_t selected_record_no,
                                     const library_view_prefs_t *prefs,
                                     uint16_t *missing_paths) {
  library_index_record_t selected, rec;
  uint32_t n;
  uint32_t ptr_tbl_off = base_addr;
  uint32_t file_tbl_off = SRAM_DIR_STRINGS_ADDR;
  uint16_t visible = 0;
  library_versions_sort_ctx_t sortctx;

  if(missing_paths) *missing_paths = 0;
  sram_writelong(0, ptr_tbl_off);
  if(!idx || !idx->open || selected_record_no >= idx->record_count) return 0;
  if(!library_index_read_record(idx, selected_record_no, &selected)) return 0;

  for(n = 0; n < idx->record_count && visible < 16000; n++) {
    if(!library_index_read_record(idx, n, &rec)) continue;
    if(!library_index_record_path_exists(idx, &rec)) { if(missing_paths && *missing_paths != 0xffff) (*missing_paths)++; continue; }
    if(selected.group_id) {
      if(rec.group_id != selected.group_id) continue;
    } else if(n != selected_record_no) {
      continue;
    }
    if(!write_virtual_version_entry(idx, &rec, n, n == selected_record_no,
                                      &ptr_tbl_off, &file_tbl_off)) break;
    visible++;
  }
  sram_writelong(0, ptr_tbl_off);

  if(visible > 1) {
    sortctx.idx = idx;
    sortctx.prefs = prefs;
    sort_dir_custom(base_addr, visible, versions_sort_cmp, &sortctx);
  }
  return visible;
}
