#include "skins.h"

#include "globals.h"
#include "log.h"
#include "sigscan.h"

#include "overdub/file.h"
#include "overdub/path.h"

#include <string.h>

#define SKIN_GAME_ROOT     STR_LIT("/Game/Hibiki/")
#define SKIN_GAME_PREFIX   STR_LIT("/Game/")
#define SKIN_TOKEN_LENGTH  (6) /* as long as "Hibiki", so every name keeps its length */
#define SKIN_CACHE_VERSION (1)
#define SKIN_OODLE_PATTERN "40 55 53 56 57 41 54 41 55 41 56 41 57 48 81 EC C8 00 00 00 48 8D 6C 24 ? 48 C7 45"

/* FIoStoreTocHeader (UE 4.27) */
#define TOC_MAGIC                "-==--==--==--==-"
#define TOC_HEADER_SIZE          (144)
#define TOC_OFFSET_VERSION       (16)
#define TOC_OFFSET_HEADER_SIZE   (20)
#define TOC_OFFSET_ENTRY_COUNT   (24)
#define TOC_OFFSET_BLOCK_COUNT   (28)
#define TOC_OFFSET_BLOCK_SIZE    (32)
#define TOC_OFFSET_METHOD_COUNT  (36)
#define TOC_OFFSET_METHOD_LENGTH (40)
#define TOC_OFFSET_COMPRESSION   (44)
#define TOC_OFFSET_INDEX_SIZE    (48)
#define TOC_OFFSET_PARTITIONS    (52)
#define TOC_OFFSET_CONTAINER_ID  (56)
#define TOC_OFFSET_FLAGS         (80)

#define TOC_FLAG_ENCRYPTED (1u << 1)
#define TOC_FLAG_SIGNED    (1u << 2)
#define TOC_FLAG_INDEXED   (1u << 3)

#define TOC_CHUNK_ID_SIZE    (12)
#define TOC_CHUNK_TYPE       (11)
#define TOC_OFFSET_LEN_SIZE  (10)
#define TOC_BLOCK_ENTRY_SIZE (12)
#define TOC_META_SIZE        (33)
#define TOC_BLOCK_ALIGNMENT  (16)

/* FIoDirectoryIndexEntry and FIoFileIndexEntry */
#define INDEX_DIR_SIZE     (16)
#define INDEX_DIR_NAME     (0)
#define INDEX_DIR_CHILD    (4)
#define INDEX_DIR_SIBLING  (8)
#define INDEX_DIR_FILE     (12)
#define INDEX_FILE_SIZE    (12)
#define INDEX_FILE_NAME    (0)
#define INDEX_FILE_NEXT    (4)
#define INDEX_FILE_ENTRY   (8)
#define INDEX_NONE         (UINT32_MAX)

/* EIoChunkType */
enum {
  CHUNK_EXPORT_BUNDLE    = 2,
  CHUNK_BULK             = 3,
  CHUNK_OPTIONAL_BULK    = 4,
  CHUNK_MAPPED_BULK      = 5,
  CHUNK_CONTAINER_HEADER = 10,
};

/* FPackageSummary and FExportMapEntry (UE 4.27) */
#define PACKAGE_SUMMARY_SIZE  (64)
#define SUMMARY_NAMES         (24)
#define SUMMARY_NAMES_SIZE    (28)
#define SUMMARY_HASHES        (32)
#define SUMMARY_HASHES_SIZE   (36)
#define SUMMARY_IMPORTS       (40)
#define SUMMARY_EXPORTS       (44)
#define SUMMARY_BUNDLES       (48)
#define SUMMARY_GRAPH         (52)
#define SUMMARY_GRAPH_SIZE    (56)
#define EXPORT_ENTRY_SIZE     (72)
#define EXPORT_NAME           (16)
#define EXPORT_NAME_NUMBER    (20)
#define EXPORT_OUTER          (24)
#define EXPORT_GLOBAL_INDEX   (56)
#define MAPPED_NAME_MASK      (0x3FFFFFFFu)
#define OBJECT_INDEX_NULL     (UINT64_MAX)
#define OBJECT_INDEX_HASH     (~(3ull << 62))
#define OBJECT_INDEX_IMPORT   (2ull << 62)
#define STORE_ENTRY_SIZE      (32)
#define STORE_ENTRY_IMPORTS   (24)
#define GRAPH_PACKAGE_SIZE    (12)
#define GRAPH_ARC_SIZE        (8)
#define MAX_EXPORT_DEPTH      (16)

typedef int64_t(__fastcall *oodle_decompress_fn_t)(
  const void *src,
  int64_t src_size,
  void *dst,
  int64_t dst_size,
  int fuzz_safe,
  int check_crc,
  int verbosity,
  void *dict,
  int64_t dict_size,
  void *callback,
  void *callback_data,
  void *memory,
  int64_t memory_size,
  int thread_phase
);

typedef struct toc_block_s {
  uint64_t offset;
  uint32_t compressed;
  uint32_t uncompressed;
  uint8_t  method;
} toc_block_t;

typedef struct toc_s {
  uint8_t     *header;
  uint32_t     entry_count;
  uint32_t     block_count;
  uint32_t     block_size;
  uint8_t     *ids;
  uint8_t     *offsets;
  toc_block_t *blocks;
  str_t        methods;
  uint32_t     method_length;
  str_t        index;
  str_t        metas;
} toc_t;

typedef struct toc_file_s {
  str_t path;
  int   entry;
} toc_file_t;

typedef struct toc_index_s {
  str_t       mount;
  uint64_t    mount_offset;
  uint8_t    *dirs;
  uint32_t    dir_count;
  uint8_t    *files;
  uint32_t    file_count;
  str_t      *strings;
  uint32_t    string_count;
  uint64_t    strings_offset;
  toc_file_t *list;
  int         list_count;
} toc_index_t;

typedef struct skin_package_s {
  str_t    name;
  str_t    new_name;
  bool     renamed;
  int      entry;
  uint64_t old_id;
  uint64_t new_id;
  uint8_t *data;
  uint64_t size;
  bool     changed;
} skin_package_t;

typedef struct package_names_s {
  str_t    *names;
  uint64_t *offsets;
  uint32_t  count;
} package_names_t;

typedef struct hash_pair_s {
  uint64_t from;
  uint64_t to;
} hash_pair_t;

typedef struct skin_job_s {
  allocator_t     alloc;
  str_t           token;
  toc_t           toc;
  str_t           cas;
  skin_package_t *packages;
  int             package_count;
  hash_pair_t    *objects;
  int             object_count;
  int             object_cap;
} skin_job_t;

static oodle_decompress_fn_t g_oodle_decompress;

/* CityHash64 v1.1, which UE uses for package IDs, object indices and name hashes */
#define CITY_K0 (0xc3a5c85c97cb3127ull)
#define CITY_K1 (0xb492b66fbe98f273ull)
#define CITY_K2 (0x9ae16a3b2f90404full)

static uint64_t
city_fetch64(const uint8_t *p)
{
  uint64_t v;
  memcpy(&v, p, 8);
  return v;
}

static uint32_t
city_fetch32(const uint8_t *p)
{
  uint32_t v;
  memcpy(&v, p, 4);
  return v;
}

static uint64_t
city_rotate(uint64_t v, int shift)
{
  return shift == 0 ? v : ((v >> shift) | (v << (64 - shift)));
}

static uint64_t
city_shift_mix(uint64_t v)
{
  return v ^ (v >> 47);
}

static uint64_t
city_hash16(uint64_t u, uint64_t v, uint64_t mul)
{
  uint64_t a = (u ^ v) * mul;
  a ^= (a >> 47);
  uint64_t b = (v ^ a) * mul;
  b ^= (b >> 47);
  return b * mul;
}

static uint64_t
city_bswap(uint64_t v)
{
  uint64_t r = 0;
  for (int i = 0; i < 8; ++i) {
    r = (r << 8) | ((v >> (8 * i)) & 0xFF);
  }
  return r;
}

static uint64_t
city_hash0to16(const uint8_t *s, uint64_t len)
{
  if (len >= 8) {
    uint64_t mul = CITY_K2 + len * 2;
    uint64_t a   = city_fetch64(s) + CITY_K2;
    uint64_t b   = city_fetch64(s + len - 8);
    uint64_t c   = city_rotate(b, 37) * mul + a;
    uint64_t d   = (city_rotate(a, 25) + b) * mul;
    return city_hash16(c, d, mul);
  }

  if (len >= 4) {
    uint64_t mul = CITY_K2 + len * 2;
    uint64_t a   = city_fetch32(s);
    return city_hash16(len + (a << 3), city_fetch32(s + len - 4), mul);
  }

  if (len > 0) {
    uint8_t  a = s[0];
    uint8_t  b = s[len >> 1];
    uint8_t  c = s[len - 1];
    uint32_t y = (uint32_t)a + ((uint32_t)b << 8);
    uint32_t z = (uint32_t)len + ((uint32_t)c << 2);
    return city_shift_mix(y * CITY_K2 ^ z * CITY_K0) * CITY_K2;
  }
  return CITY_K2;
}

static uint64_t
city_hash17to32(const uint8_t *s, uint64_t len)
{
  uint64_t mul = CITY_K2 + len * 2;
  uint64_t a   = city_fetch64(s) * CITY_K1;
  uint64_t b   = city_fetch64(s + 8);
  uint64_t c   = city_fetch64(s + len - 8) * mul;
  uint64_t d   = city_fetch64(s + len - 16) * CITY_K2;
  return city_hash16(city_rotate(a + b, 43) + city_rotate(c, 30) + d, a + city_rotate(b + CITY_K2, 18) + c, mul);
}

static uint64_t
city_hash33to64(const uint8_t *s, uint64_t len)
{
  uint64_t mul = CITY_K2 + len * 2;
  uint64_t a   = city_fetch64(s) * CITY_K2;
  uint64_t b   = city_fetch64(s + 8);
  uint64_t c   = city_fetch64(s + len - 24);
  uint64_t d   = city_fetch64(s + len - 32);
  uint64_t e   = city_fetch64(s + 16) * CITY_K2;
  uint64_t f   = city_fetch64(s + 24) * 9;
  uint64_t g   = city_fetch64(s + len - 8);
  uint64_t h   = city_fetch64(s + len - 16) * mul;
  uint64_t u   = city_rotate(a + g, 43) + (city_rotate(b, 30) + c) * 9;
  uint64_t v   = ((a + g) ^ d) + f + 1;
  uint64_t w   = city_bswap((u + v) * mul) + h;
  uint64_t x   = city_rotate(e + f, 42) + c;
  uint64_t y   = (city_bswap((v + w) * mul) + g) * mul;
  uint64_t z   = e + f + c;
  a            = city_bswap((x + z) * mul + y) + b;
  b            = city_shift_mix((z + a) * mul + d + h) * mul;
  return b + x;
}

static void
city_weak32(const uint8_t *s, uint64_t a, uint64_t b, uint64_t *out_a, uint64_t *out_b)
{
  uint64_t w = city_fetch64(s);
  uint64_t x = city_fetch64(s + 8);
  uint64_t y = city_fetch64(s + 16);
  uint64_t z = city_fetch64(s + 24);

  a += w;
  b = city_rotate(b + a + z, 21);
  uint64_t c = a;
  a += x;
  a += y;
  b += city_rotate(a, 44);

  *out_a = a + z;
  *out_b = b + c;
}

static uint64_t
city_hash64(const void *data, uint64_t len)
{
  const uint8_t *s = data;
  if (len <= 16) {
    return city_hash0to16(s, len);
  }

  if (len <= 32) {
    return city_hash17to32(s, len);
  }

  if (len <= 64) {
    return city_hash33to64(s, len);
  }

  uint64_t x = city_fetch64(s + len - 40);
  uint64_t y = city_fetch64(s + len - 16) + city_fetch64(s + len - 56);
  uint64_t z = city_hash16(city_fetch64(s + len - 48) + len, city_fetch64(s + len - 24), 0x9ddfea08eb382d69ull);
  uint64_t v1, v2, w1, w2;

  city_weak32(s + len - 64, len, z, &v1, &v2);
  city_weak32(s + len - 32, y + CITY_K1, x, &w1, &w2);

  x = x * CITY_K1 + city_fetch64(s);

  len = (len - 1) & ~(uint64_t)63;
  do {
    x = city_rotate(x + y + v1 + city_fetch64(s + 8), 37) * CITY_K1;
    y = city_rotate(y + v2 + city_fetch64(s + 48), 42) * CITY_K1;

    x ^= w2;
    y += v1 + city_fetch64(s + 40);

    z = city_rotate(z + w1, 33) * CITY_K1;
    city_weak32(s, v2 * CITY_K1, x + w1, &v1, &v2);
    city_weak32(s + 32, z + w2, y + city_fetch64(s + 16), &w1, &w2);

    uint64_t t = z;
    z          = x;
    x          = t;
    s += 64;
    len -= 64;
  } while (len != 0);

  uint64_t mul = 0x9ddfea08eb382d69ull;
  return city_hash16(city_hash16(v1, w1, mul) + city_shift_mix(y) * CITY_K1 + z, city_hash16(v2, w2, mul) + x, mul);
}

static uint64_t
read_u64(const uint8_t *p)
{
  uint64_t v;
  memcpy(&v, p, sizeof(v));
  return v;
}

static uint32_t
read_u32(const uint8_t *p)
{
  uint32_t v;
  memcpy(&v, p, sizeof(v));
  return v;
}

static void
write_u64(uint8_t *p, uint64_t v)
{
  memcpy(p, &v, sizeof(v));
}

static void
write_u32(uint8_t *p, uint32_t v)
{
  memcpy(p, &v, sizeof(v));
}

static uint64_t
read_uint_le(const uint8_t *p, int bytes)
{
  uint64_t v = 0;
  for (int i = bytes - 1; i >= 0; --i) {
    v = (v << 8) | p[i];
  }
  return v;
}

static uint64_t
read_uint_be(const uint8_t *p, int bytes)
{
  uint64_t v = 0;
  for (int i = 0; i < bytes; ++i) {
    v = (v << 8) | p[i];
  }
  return v;
}

static void
write_uint_le(uint8_t *p, uint64_t v, int bytes)
{
  for (int i = 0; i < bytes; ++i) {
    p[i] = (uint8_t)(v >> (8 * i));
  }
}

/* UE hashes paths lowercased and as UTF-16 */
static uint64_t
skin_path_hash(str_t path, bool object)
{
  uint64_t hash = 0;
  temp_t   tmp  = temp_begin();
  {
    uint16_t *wide = ALLOCATOR_ALLOC_ARRAY(tmp.alloc, uint16_t, path.len + 1);
    for (uint64_t i = 0; i < path.len; ++i) {
      uint8_t c = ascii_to_lower(path.data[i]);
      if (object && (c == '.' || c == ':')) {
        c = '/';
      }
      wide[i] = c;
    }

    hash = city_hash64(wide, path.len * sizeof(uint16_t));
  }
  temp_end(tmp);

  if (object) {
    hash = (hash & OBJECT_INDEX_HASH) | OBJECT_INDEX_IMPORT;
  }
  return hash;
}

static uint64_t
skin_name_hash(str_t name)
{
  uint64_t hash = 0;
  temp_t   tmp  = temp_begin();
  {
    str_t lower = str_to_lower(tmp.alloc, name);
    hash        = city_hash64(lower.data, lower.len);
  }
  temp_end(tmp);
  return hash;
}

static bool
toc_check_header(const uint8_t *b, uint64_t size)
{
  if (size < TOC_HEADER_SIZE || memcmp(b, TOC_MAGIC, sizeof(TOC_MAGIC) - 1) != 0) {
    LOG_WARN("skins: not an IoStore table of contents");
    return false;
  }

  uint8_t version = b[TOC_OFFSET_VERSION];
  if (version < 2 || version > 3 || read_u32(b + TOC_OFFSET_HEADER_SIZE) != TOC_HEADER_SIZE) {
    LOG_WARN("skins: unsupported IoStore version %u", version);
    return false;
  }

  uint8_t flags = b[TOC_OFFSET_FLAGS];
  if (flags & (TOC_FLAG_ENCRYPTED | TOC_FLAG_SIGNED)) {
    LOG_WARN("skins: encrypted or signed containers are not supported");
    return false;
  }

  if (!(flags & TOC_FLAG_INDEXED)) {
    LOG_WARN("skins: the container has no file list");
    return false;
  }

  if (version >= 3 && read_u32(b + TOC_OFFSET_PARTITIONS) > 1) {
    LOG_WARN("skins: containers split into several files are not supported");
    return false;
  }

  if (read_u32(b + TOC_OFFSET_BLOCK_SIZE) != TOC_BLOCK_ENTRY_SIZE) {
    LOG_WARN("skins: unsupported compression block entry size");
    return false;
  }
  return true;
}

static bool
toc_parse(allocator_t alloc, str_t data, toc_t *toc)
{
  uint8_t *b = data.data;
  if (!toc_check_header(b, data.len)) {
    return false;
  }

  toc->entry_count   = read_u32(b + TOC_OFFSET_ENTRY_COUNT);
  toc->block_count   = read_u32(b + TOC_OFFSET_BLOCK_COUNT);
  toc->block_size    = read_u32(b + TOC_OFFSET_COMPRESSION);
  toc->method_length = read_u32(b + TOC_OFFSET_METHOD_LENGTH);

  uint64_t method_count = read_u32(b + TOC_OFFSET_METHOD_COUNT);
  uint64_t ids_size     = (uint64_t)toc->entry_count * TOC_CHUNK_ID_SIZE;
  uint64_t offsets_size = (uint64_t)toc->entry_count * TOC_OFFSET_LEN_SIZE;
  uint64_t blocks_size  = (uint64_t)toc->block_count * TOC_BLOCK_ENTRY_SIZE;
  uint64_t methods_size = method_count * toc->method_length;
  uint64_t index_size   = read_u32(b + TOC_OFFSET_INDEX_SIZE);
  uint64_t metas_size   = (uint64_t)toc->entry_count * TOC_META_SIZE;
  uint64_t total        = TOC_HEADER_SIZE + ids_size + offsets_size + blocks_size + methods_size + index_size + metas_size;
  if (total > data.len || toc->block_size == 0) {
    LOG_WARN("skins: the table of contents is truncated");
    return false;
  }

  uint64_t offset = TOC_HEADER_SIZE;
  toc->header     = ALLOCATOR_ALLOC_ARRAY(alloc, uint8_t, TOC_HEADER_SIZE);
  toc->ids        = ALLOCATOR_ALLOC_ARRAY(alloc, uint8_t, ids_size);
  toc->blocks     = ALLOCATOR_ALLOC_ARRAY_ZERO(alloc, toc_block_t, toc->block_count);
  memcpy(toc->header, b, TOC_HEADER_SIZE);
  memcpy(toc->ids, b + offset, ids_size);
  offset += ids_size;

  toc->offsets = b + offset;
  offset += offsets_size;

  for (uint32_t i = 0; i < toc->block_count; ++i) {
    const uint8_t *e   = b + offset + (uint64_t)i * TOC_BLOCK_ENTRY_SIZE;
    toc_block_t   *blk = &toc->blocks[i];
    blk->offset        = read_uint_le(e, 5);
    blk->compressed    = (uint32_t)read_uint_le(e + 5, 3);
    blk->uncompressed  = (uint32_t)read_uint_le(e + 8, 3);
    blk->method        = e[11];
  }
  offset += blocks_size;

  toc->methods = str_make(b + offset, methods_size);
  offset += methods_size;

  toc->index = str_make(b + offset, index_size);
  offset += index_size;

  toc->metas = str_make(b + offset, metas_size);
  return true;
}

static uint8_t *
toc_chunk_id(const toc_t *toc, uint32_t entry)
{
  return toc->ids + (uint64_t)entry * TOC_CHUNK_ID_SIZE;
}

static uint8_t
toc_chunk_type(const toc_t *toc, uint32_t entry)
{
  return toc_chunk_id(toc, entry)[TOC_CHUNK_TYPE];
}

static void
toc_chunk_range(const toc_t *toc, uint32_t entry, uint64_t *offset, uint64_t *length)
{
  const uint8_t *e = toc->offsets + (uint64_t)entry * TOC_OFFSET_LEN_SIZE;
  *offset          = read_uint_be(e, 5);
  *length          = read_uint_be(e + 5, 5);
}

static str_t
toc_method_name(const toc_t *toc, uint8_t method)
{
  uint8_t *name = toc->methods.data + (uint64_t)(method - 1) * toc->method_length;
  return str_make(name, strnlen((const char *)name, toc->method_length));
}

static uint32_t
index_dir(const toc_index_t *ix, uint32_t dir, int field)
{
  return read_u32(ix->dirs + (uint64_t)dir * INDEX_DIR_SIZE + field);
}

static uint32_t
index_file(const toc_index_t *ix, uint32_t file, int field)
{
  return read_u32(ix->files + (uint64_t)file * INDEX_FILE_SIZE + field);
}

static bool
index_name_is(const toc_index_t *ix, uint32_t name, str_t text)
{
  return name < ix->string_count && str_equal(ix->strings[name], text, STR_CMP_IGNORE_CASE);
}

static bool
index_read_string(str_t index, uint64_t *offset, str_t *out)
{
  if (*offset + 4 > index.len) {
    return false;
  }

  int32_t len = (int32_t)read_u32(index.data + *offset);
  *offset += 4;
  if (len < 0 || *offset + (uint64_t)len > index.len) {
    return false;
  }

  *out = str_make(index.data + *offset, len > 0 ? (uint64_t)len - 1 : 0);
  *offset += (uint64_t)len;
  return true;
}

static void
index_walk(allocator_t alloc, toc_index_t *ix, uint32_t dir, str_t prefix)
{
  str_t    here = prefix;
  uint32_t name = index_dir(ix, dir, INDEX_DIR_NAME);
  if (name < ix->string_count) {
    here = str_fmt(alloc, "%.*s%.*s/", STR_ARG(prefix), STR_ARG(ix->strings[name]));
  }

  uint32_t file = index_dir(ix, dir, INDEX_DIR_FILE);
  while (file < ix->file_count) {
    uint32_t file_name = index_file(ix, file, INDEX_FILE_NAME);
    if (file_name < ix->string_count) {
      toc_file_t *out = &ix->list[ix->list_count++];
      out->path       = str_fmt(alloc, "%.*s%.*s", STR_ARG(here), STR_ARG(ix->strings[file_name]));
      out->entry      = (int)index_file(ix, file, INDEX_FILE_ENTRY);
    }
    file = index_file(ix, file, INDEX_FILE_NEXT);
  }

  uint32_t child = index_dir(ix, dir, INDEX_DIR_CHILD);
  while (child < ix->dir_count) {
    index_walk(alloc, ix, child, here);
    child = index_dir(ix, child, INDEX_DIR_SIBLING);
  }
}

static bool
index_parse(allocator_t alloc, str_t index, toc_index_t *ix)
{
  uint64_t offset = 0;
  if (!index_read_string(index, &offset, &ix->mount)) {
    return false;
  }
  ix->mount_offset = offset - ix->mount.len - 1;

  if (offset + 4 > index.len) {
    return false;
  }
  ix->dir_count = read_u32(index.data + offset);
  ix->dirs      = index.data + offset + 4;
  offset += 4 + (uint64_t)ix->dir_count * INDEX_DIR_SIZE;

  if (offset + 4 > index.len || ix->dir_count == 0) {
    return false;
  }
  ix->file_count = read_u32(index.data + offset);
  ix->files      = index.data + offset + 4;
  offset += 4 + (uint64_t)ix->file_count * INDEX_FILE_SIZE;

  if (offset + 4 > index.len) {
    return false;
  }
  ix->strings_offset = offset;
  ix->string_count   = read_u32(index.data + offset);
  ix->strings        = ALLOCATOR_ALLOC_ARRAY_ZERO(alloc, str_t, ix->string_count);
  offset += 4;

  for (uint32_t i = 0; i < ix->string_count; ++i) {
    if (!index_read_string(index, &offset, &ix->strings[i])) {
      return false;
    }
  }

  ix->list = ALLOCATOR_ALLOC_ARRAY_ZERO(alloc, toc_file_t, ix->file_count);
  index_walk(alloc, ix, 0, ix->mount);
  return true;
}

static str_t
index_package_name(allocator_t alloc, str_t path)
{
  str_t    content = STR_LIT("/Content/");
  str_t    ext     = STR_LIT(".uasset");
  uint64_t at      = 0;
  if (!str_has_suffix(path, ext, STR_CMP_IGNORE_CASE) || !str_find(path, content, STR_CMP_IGNORE_CASE, &at)) {
    return STR_NULL;
  }

  str_t rest = str_slice(path, at + content.len, path.len - ext.len);
  return str_concat(alloc, SKIN_GAME_PREFIX, rest);
}

static int
index_find_game_folder(const toc_index_t *ix)
{
  bool mount_is_content = str_has_suffix(ix->mount, STR_LIT("/Content/"), STR_CMP_IGNORE_CASE);
  for (uint32_t dir = 0; dir < ix->dir_count; ++dir) {
    bool is_content = index_name_is(ix, index_dir(ix, dir, INDEX_DIR_NAME), STR_LIT("Content")) || (dir == 0 && mount_is_content);
    if (!is_content) {
      continue;
    }

    uint32_t child = index_dir(ix, dir, INDEX_DIR_CHILD);
    while (child < ix->dir_count) {
      if (index_name_is(ix, index_dir(ix, child, INDEX_DIR_NAME), STR_LIT("Hibiki"))) {
        return (int)child;
      }
      child = index_dir(ix, child, INDEX_DIR_SIBLING);
    }
  }
  return -1;
}

static str_t
skin_package_of(str_t path)
{
  uint64_t at = 0;
  if (str_find_any(path, STR_LIT(".:"), 0, &at)) {
    path.len = at;
  }
  return path;
}

static str_t
skin_token(allocator_t alloc, str_t mod_id, str_t base)
{
  static const char alphabet[] = "abcdefghijklmnopqrstuvwxyz234567";

  uint64_t hash = 0;
  temp_t   tmp  = temp_begin_conflict(alloc);
  {
    hash = skin_name_hash(str_fmt(tmp.alloc, "%.*s/%.*s", STR_ARG(mod_id), STR_ARG(base)));
  }
  temp_end(tmp);

  char token[SKIN_TOKEN_LENGTH];
  token[0] = 'S';
  for (int i = 1; i < SKIN_TOKEN_LENGTH; ++i) {
    token[i] = alphabet[hash & 31];
    hash >>= 5;
  }
  return str_copy(alloc, str_make(token, SKIN_TOKEN_LENGTH));
}

static str_t
skin_renamed_path(allocator_t alloc, str_t token, str_t path)
{
  str_t rest = str_slice(path, SKIN_GAME_ROOT.len - 1, path.len);
  return str_fmt(alloc, "%.*s%.*s%.*s", STR_ARG(SKIN_GAME_PREFIX), STR_ARG(token), STR_ARG(rest));
}

static uint32_t
package_field(const skin_package_t *pkg, int field)
{
  return read_u32(pkg->data + field);
}

static uint64_t
package_export_count(const skin_package_t *pkg)
{
  return (package_field(pkg, SUMMARY_BUNDLES) - package_field(pkg, SUMMARY_EXPORTS)) / EXPORT_ENTRY_SIZE;
}

static uint8_t *
package_export(const skin_package_t *pkg, uint64_t index)
{
  return pkg->data + package_field(pkg, SUMMARY_EXPORTS) + index * EXPORT_ENTRY_SIZE;
}

static bool
package_check(const skin_package_t *pkg)
{
  if (pkg->size < PACKAGE_SUMMARY_SIZE) {
    return false;
  }

  for (int field = SUMMARY_NAMES; field <= SUMMARY_GRAPH; field += 4) {
    if (package_field(pkg, field) > pkg->size) {
      return false;
    }
  }

  uint64_t names_end = (uint64_t)package_field(pkg, SUMMARY_NAMES) + package_field(pkg, SUMMARY_NAMES_SIZE);
  uint64_t graph_end = (uint64_t)package_field(pkg, SUMMARY_GRAPH) + package_field(pkg, SUMMARY_GRAPH_SIZE);
  bool     ordered   = package_field(pkg, SUMMARY_IMPORTS) <= package_field(pkg, SUMMARY_EXPORTS) &&
                       package_field(pkg, SUMMARY_EXPORTS) <= package_field(pkg, SUMMARY_BUNDLES);
  return names_end <= pkg->size && graph_end <= pkg->size && ordered;
}

/* each name is a big-endian header (high bit: UTF-16, the rest: length) and its characters */
static bool
package_read_names(allocator_t alloc, const skin_package_t *pkg, package_names_t *out)
{
  uint64_t offset      = package_field(pkg, SUMMARY_NAMES);
  uint64_t end         = offset + package_field(pkg, SUMMARY_NAMES_SIZE);
  uint32_t hashes_size = package_field(pkg, SUMMARY_HASHES_SIZE);

  out->count   = hashes_size >= 8 ? (hashes_size - 8) / 8 : 0;
  out->names   = ALLOCATOR_ALLOC_ARRAY_ZERO(alloc, str_t, out->count);
  out->offsets = ALLOCATOR_ALLOC_ARRAY_ZERO(alloc, uint64_t, out->count);

  for (uint32_t i = 0; i < out->count; ++i) {
    if (offset + 2 > end) {
      return false;
    }

    uint32_t header = (uint32_t)read_uint_be(pkg->data + offset, 2);
    bool     wide   = (header & 0x8000) != 0;
    uint32_t len    = header & 0x7FFF;
    offset += 2;

    out->offsets[i] = offset;
    out->names[i]   = wide ? STR_NULL : str_make(pkg->data + offset, len);
    offset += wide ? (uint64_t)len * 2 : len;
  }
  return offset == end;
}

/* the path of an export as FPackageObjectIndex takes it: the package, then each outer and the name */
static str_t
package_export_path(allocator_t alloc, const skin_package_t *pkg, str_t package_name, const package_names_t *names,
                    uint64_t index, int depth)
{
  if (index >= package_export_count(pkg) || depth > MAX_EXPORT_DEPTH) {
    return STR_NULL;
  }

  const uint8_t *e      = package_export(pkg, index);
  uint32_t       name   = read_u32(e + EXPORT_NAME) & MAPPED_NAME_MASK;
  uint32_t       number = read_u32(e + EXPORT_NAME_NUMBER);
  uint64_t       outer  = read_u64(e + EXPORT_OUTER);
  if (name >= names->count) {
    return STR_NULL;
  }

  str_t object = names->names[name];
  if (number > 0) {
    object = str_fmt(alloc, "%.*s_%u", STR_ARG(object), number - 1);
  }

  str_t parent = package_name;
  if (outer != OBJECT_INDEX_NULL) {
    parent = package_export_path(alloc, pkg, package_name, names, outer, depth + 1);
  }

  if (str_is_empty(parent)) {
    return STR_NULL;
  }
  return str_fmt(alloc, "%.*s/%.*s", STR_ARG(parent), STR_ARG(object));
}

static skin_package_t *
job_find_package(skin_job_t *job, str_t name)
{
  for (int i = 0; i < job->package_count; ++i) {
    if (str_equal(job->packages[i].name, name, STR_CMP_IGNORE_CASE)) {
      return &job->packages[i];
    }
  }
  return NULL;
}

static uint64_t
job_map_id(skin_job_t *job, uint64_t id)
{
  for (int i = 0; i < job->package_count; ++i) {
    if (job->packages[i].renamed && job->packages[i].old_id == id) {
      return job->packages[i].new_id;
    }
  }
  return id;
}

static uint64_t
job_map_object(skin_job_t *job, uint64_t index)
{
  for (int i = 0; i < job->object_count; ++i) {
    if (job->objects[i].from == index) {
      return job->objects[i].to;
    }
  }
  return index;
}

static void
job_add_object(skin_job_t *job, uint64_t from, uint64_t to)
{
  if (job->object_count == job->object_cap) {
    int          cap  = job->object_cap ? job->object_cap * 2 : 256;
    hash_pair_t *grow = ALLOCATOR_ALLOC_ARRAY(job->alloc, hash_pair_t, cap);
    if (job->objects) {
      memcpy(grow, job->objects, sizeof(*grow) * job->object_count);
    }
    job->objects    = grow;
    job->object_cap = cap;
  }
  job->objects[job->object_count++] = (hash_pair_t){from, to};
}

static bool
job_should_rename(skin_job_t *job, str_t name)
{
  if (!str_has_prefix(name, SKIN_GAME_ROOT, STR_CMP_IGNORE_CASE)) {
    return false;
  }

  skin_package_t *pkg = job_find_package(job, skin_package_of(name));
  return pkg && pkg->renamed;
}

static bool
job_decompress_block(skin_job_t *job, const toc_block_t *block, uint8_t *dst)
{
  const uint8_t *src = job->cas.data + block->offset;
  if (block->method == 0) {
    memcpy(dst, src, block->uncompressed);
    return true;
  }

  str_t method = toc_method_name(&job->toc, block->method);
  if (!str_equal(method, STR_LIT("Oodle"), STR_CMP_IGNORE_CASE) || !g_oodle_decompress) {
    LOG_WARN("skins: unsupported compression '%.*s'", STR_ARG(method));
    return false;
  }

  int64_t size = g_oodle_decompress(src, block->compressed, dst, block->uncompressed, 1, 0, 0, NULL, 0, NULL, NULL, NULL, 0, 3);
  return size == (int64_t)block->uncompressed;
}

static bool
job_read_chunk(skin_job_t *job, uint32_t entry, uint8_t **out, uint64_t *out_size)
{
  toc_t   *toc = &job->toc;
  uint64_t offset, length;
  toc_chunk_range(toc, entry, &offset, &length);

  uint8_t *data = ALLOCATOR_ALLOC_ARRAY(job->alloc, uint8_t, length);
  uint64_t done = 0;
  for (uint64_t k = offset / toc->block_size; done < length; ++k) {
    if (k >= toc->block_count) {
      return false;
    }

    toc_block_t *block = &toc->blocks[k];
    bool         fits  = block->offset + block->compressed <= job->cas.len && done + block->uncompressed <= length;
    if (!fits || !job_decompress_block(job, block, data + done)) {
      return false;
    }
    done += block->uncompressed;
  }

  *out      = data;
  *out_size = length;
  return true;
}

static bool
job_collect_objects(skin_job_t *job, skin_package_t *pkg)
{
  bool   ok  = false;
  temp_t tmp = temp_begin_conflict(job->alloc);
  {
    package_names_t names = {0};
    ok                    = package_read_names(tmp.alloc, pkg, &names);

    uint64_t count = package_export_count(pkg);
    for (uint64_t i = 0; ok && i < count; ++i) {
      str_t from = package_export_path(tmp.alloc, pkg, pkg->name, &names, i, 0);
      str_t to   = package_export_path(tmp.alloc, pkg, pkg->new_name, &names, i, 0);
      ok         = !str_is_empty(from) && !str_is_empty(to);
      if (ok) {
        job_add_object(job, skin_path_hash(from, true), skin_path_hash(to, true));
      }
    }
  }
  temp_end(tmp);
  return ok;
}

static bool
job_rename_names(skin_job_t *job, skin_package_t *pkg)
{
  bool   ok  = false;
  temp_t tmp = temp_begin_conflict(job->alloc);
  {
    package_names_t names = {0};
    ok                    = package_read_names(tmp.alloc, pkg, &names);

    uint8_t *hashes = pkg->data + package_field(pkg, SUMMARY_HASHES) + 8;
    for (uint32_t i = 0; ok && i < names.count; ++i) {
      if (str_is_empty(names.names[i]) || !job_should_rename(job, names.names[i])) {
        continue;
      }

      uint8_t *text = pkg->data + names.offsets[i];
      memcpy(text + SKIN_GAME_PREFIX.len, job->token.data, SKIN_TOKEN_LENGTH);
      write_u64(hashes + (uint64_t)i * 8, skin_name_hash(str_make(text, names.names[i].len)));
      pkg->changed = true;
    }
  }
  temp_end(tmp);
  return ok;
}

static void
job_map_object_at(skin_job_t *job, skin_package_t *pkg, uint8_t *at)
{
  uint64_t index = read_u64(at);
  uint64_t moved = job_map_object(job, index);
  if (moved != index) {
    write_u64(at, moved);
    pkg->changed = true;
  }
}

/* the graph lists the packages this one imports, each with its arcs */
static bool
job_rename_graph(skin_job_t *job, skin_package_t *pkg)
{
  uint32_t size = package_field(pkg, SUMMARY_GRAPH_SIZE);
  if (size < 4) {
    return size == 0;
  }

  uint8_t *graph = pkg->data + package_field(pkg, SUMMARY_GRAPH);
  uint32_t count = read_u32(graph);
  uint64_t at    = 4;
  for (uint32_t i = 0; i < count; ++i) {
    if (at + GRAPH_PACKAGE_SIZE > size) {
      return false;
    }

    uint64_t id    = read_u64(graph + at);
    uint64_t moved = job_map_id(job, id);
    if (moved != id) {
      write_u64(graph + at, moved);
      pkg->changed = true;
    }

    uint32_t arcs = read_u32(graph + at + 8);
    at += GRAPH_PACKAGE_SIZE + (uint64_t)arcs * GRAPH_ARC_SIZE;
  }
  return at == size;
}

static bool
job_patch_package(skin_job_t *job, skin_package_t *pkg)
{
  if (!job_rename_names(job, pkg)) {
    return false;
  }

  uint8_t *imports = pkg->data + package_field(pkg, SUMMARY_IMPORTS);
  uint8_t *exports = pkg->data + package_field(pkg, SUMMARY_EXPORTS);
  for (uint8_t *at = imports; at + 8 <= exports; at += 8) {
    job_map_object_at(job, pkg, at);
  }

  uint64_t count = package_export_count(pkg);
  for (uint64_t i = 0; i < count; ++i) {
    job_map_object_at(job, pkg, package_export(pkg, i) + EXPORT_GLOBAL_INDEX);
  }

  return job_rename_graph(job, pkg);
}

static void
job_map_ids(skin_job_t *job, uint8_t *ids, uint32_t count)
{
  for (uint32_t i = 0; i < count; ++i) {
    uint8_t *id = ids + (uint64_t)i * 8;
    write_u64(id, job_map_id(job, read_u64(id)));
  }
}

/* FContainerHeader: the container ID, names, name hashes, package IDs, then a store entry per package */
static bool
job_patch_container_header(skin_job_t *job, uint8_t *data, uint64_t size, uint64_t container_id)
{
  if (size < 16) {
    return false;
  }
  write_u64(data, container_id);

  uint64_t at = 12;
  for (int skip = 0; skip < 2; ++skip) {
    if (at + 4 > size) {
      return false;
    }
    at += 4 + (uint64_t)read_u32(data + at);
  }

  if (at + 4 > size) {
    return false;
  }

  uint32_t package_count = read_u32(data + at);
  at += 4;
  if (at + (uint64_t)package_count * 8 + 4 > size) {
    return false;
  }

  job_map_ids(job, data + at, package_count);
  at += (uint64_t)package_count * 8;

  uint32_t store_size = read_u32(data + at);
  uint8_t *store      = data + at + 4;
  if (at + 4 + store_size > size || (uint64_t)package_count * STORE_ENTRY_SIZE > store_size) {
    return false;
  }

  for (uint32_t i = 0; i < package_count; ++i) {
    uint64_t view   = (uint64_t)i * STORE_ENTRY_SIZE + STORE_ENTRY_IMPORTS;
    uint32_t count  = read_u32(store + view);
    uint64_t offset = view + read_u32(store + view + 4);
    if (count > 0 && offset + (uint64_t)count * 8 > store_size) {
      return false;
    }
    job_map_ids(job, store + offset, count);
  }
  return true;
}

static str_t
job_rename_index(skin_job_t *job, toc_index_t *ix, str_t index)
{
  str_t    content = STR_LIT("/Content/");
  uint64_t at      = 0;
  if (str_find(ix->mount, STR_LIT("/Content/Hibiki/"), STR_CMP_IGNORE_CASE, &at)) {
    str_t out = str_copy(job->alloc, index);
    memcpy(out.data + ix->mount_offset + at + content.len, job->token.data, SKIN_TOKEN_LENGTH);
    return out;
  }

  int folder = index_find_game_folder(ix);
  if (folder < 0) {
    return index;
  }

  /* the token is added to the end of the string table and the folder points at it */
  uint64_t size    = index.len + 4 + SKIN_TOKEN_LENGTH + 1;
  uint8_t *out     = ALLOCATOR_ALLOC_ARRAY_ZERO(job->alloc, uint8_t, size);
  uint64_t dirs_at = (uint64_t)(ix->dirs - index.data);
  memcpy(out, index.data, index.len);
  write_u32(out + dirs_at + (uint64_t)folder * INDEX_DIR_SIZE + INDEX_DIR_NAME, ix->string_count);
  write_u32(out + ix->strings_offset, ix->string_count + 1);
  write_u32(out + index.len, SKIN_TOKEN_LENGTH + 1);
  memcpy(out + index.len + 4, job->token.data, SKIN_TOKEN_LENGTH);
  return str_make(out, size);
}

static bool
skin_oodle_init(void)
{
  if (g_oodle_decompress) {
    return true;
  }

  void           *target = NULL;
  sigscan_entry_t entry  = SIG_ENTRY_DIRECT(target, SKIN_OODLE_PATTERN);
  entry.name             = "OodleLZ_Decompress";

  sigscan_err_t rc = sigscan_scan_entry(globals.user_spans, globals.num_user_spans, globals.user_module_base, &entry);
  if (rc != SIG_ERR_OK || !target) {
    LOG_WARN("skins: the game's decompressor was not found");
    return false;
  }

  g_oodle_decompress = (oodle_decompress_fn_t)target;
  return true;
}

static bool
job_patch_packages(skin_job_t *job)
{
  for (int i = 0; i < job->package_count; ++i) {
    skin_package_t *pkg = &job->packages[i];
    if (!job_read_chunk(job, pkg->entry, &pkg->data, &pkg->size) || !package_check(pkg)) {
      LOG_WARN("skins: could not read the package '%.*s'", STR_ARG(pkg->name));
      return false;
    }
  }

  for (int i = 0; i < job->package_count; ++i) {
    skin_package_t *pkg = &job->packages[i];
    if (pkg->renamed && !job_collect_objects(job, pkg)) {
      LOG_WARN("skins: could not read the exports of '%.*s'", STR_ARG(pkg->name));
      return false;
    }
  }

  for (int i = 0; i < job->package_count; ++i) {
    skin_package_t *pkg = &job->packages[i];
    if (!job_patch_package(job, pkg)) {
      LOG_WARN("skins: could not rename the references of '%.*s'", STR_ARG(pkg->name));
      return false;
    }
  }
  return true;
}

static uint8_t **
job_patch_chunks(skin_job_t *job, uint64_t container_id)
{
  toc_t    *toc     = &job->toc;
  uint8_t **changed = ALLOCATOR_ALLOC_ARRAY_ZERO(job->alloc, uint8_t *, toc->entry_count);
  for (int i = 0; i < job->package_count; ++i) {
    if (job->packages[i].changed) {
      changed[job->packages[i].entry] = job->packages[i].data;
    }
  }

  for (uint32_t e = 0; e < toc->entry_count; ++e) {
    uint8_t *id   = toc_chunk_id(toc, e);
    uint8_t  type = toc_chunk_type(toc, e);
    if (type == CHUNK_CONTAINER_HEADER) {
      uint8_t *data;
      uint64_t size;
      if (!job_read_chunk(job, e, &data, &size) || !job_patch_container_header(job, data, size, container_id)) {
        LOG_WARN("skins: could not read the container header");
        return NULL;
      }
      changed[e] = data;
      write_u64(id, container_id);
    } else if (type == CHUNK_EXPORT_BUNDLE || type == CHUNK_BULK || type == CHUNK_OPTIONAL_BULK || type == CHUNK_MAPPED_BULK) {
      write_u64(id, job_map_id(job, read_u64(id)));
    }
  }
  return changed;
}

/* blocks of changed chunks are written uncompressed, the others are copied as they are */
static str_t
job_build_cas(skin_job_t *job, uint8_t **changed)
{
  toc_t    *toc        = &job->toc;
  uint8_t **block_data = ALLOCATOR_ALLOC_ARRAY_ZERO(job->alloc, uint8_t *, toc->block_count);
  for (uint32_t e = 0; e < toc->entry_count; ++e) {
    if (!changed[e]) {
      continue;
    }

    uint64_t offset, length;
    toc_chunk_range(toc, e, &offset, &length);

    uint64_t done = 0;
    for (uint64_t k = offset / toc->block_size; done < length && k < toc->block_count; ++k) {
      block_data[k] = changed[e] + done;
      done += toc->blocks[k].uncompressed;
    }
  }

  uint64_t size = 0;
  for (uint32_t k = 0; k < toc->block_count; ++k) {
    toc_block_t *block = &toc->blocks[k];
    size += (block_data[k] ? block->uncompressed : block->compressed) + TOC_BLOCK_ALIGNMENT;
  }

  uint8_t *cas    = ALLOCATOR_ALLOC_ARRAY_ZERO(job->alloc, uint8_t, size);
  uint64_t cursor = 0;
  for (uint32_t k = 0; k < toc->block_count; ++k) {
    toc_block_t *block = &toc->blocks[k];
    if (block_data[k]) {
      memcpy(cas + cursor, block_data[k], block->uncompressed);
      block->compressed = block->uncompressed;
      block->method     = 0;
    } else {
      memcpy(cas + cursor, job->cas.data + block->offset, block->compressed);
    }

    block->offset = cursor;
    cursor        = ALIGN_UP(cursor + block->compressed, TOC_BLOCK_ALIGNMENT);
  }
  return str_make(cas, cursor);
}

static uint8_t *
toc_write(uint8_t *at, const void *data, uint64_t size)
{
  memcpy(at, data, size);
  return at + size;
}

static str_t
job_build_toc(skin_job_t *job, toc_index_t *ix, uint64_t container_id)
{
  toc_t   *toc          = &job->toc;
  str_t    index        = job_rename_index(job, ix, toc->index);
  uint64_t ids_size     = (uint64_t)toc->entry_count * TOC_CHUNK_ID_SIZE;
  uint64_t offsets_size = (uint64_t)toc->entry_count * TOC_OFFSET_LEN_SIZE;
  uint64_t blocks_size  = (uint64_t)toc->block_count * TOC_BLOCK_ENTRY_SIZE;
  uint64_t size         = TOC_HEADER_SIZE + ids_size + offsets_size + blocks_size + toc->methods.len + index.len + toc->metas.len;

  write_u64(toc->header + TOC_OFFSET_CONTAINER_ID, container_id);
  write_u32(toc->header + TOC_OFFSET_INDEX_SIZE, (uint32_t)index.len);

  uint8_t *out = ALLOCATOR_ALLOC_ARRAY_ZERO(job->alloc, uint8_t, size);
  uint8_t *at  = out;
  at           = toc_write(at, toc->header, TOC_HEADER_SIZE);
  at           = toc_write(at, toc->ids, ids_size);
  at           = toc_write(at, toc->offsets, offsets_size);

  for (uint32_t k = 0; k < toc->block_count; ++k) {
    toc_block_t *block = &toc->blocks[k];
    write_uint_le(at, block->offset, 5);
    write_uint_le(at + 5, block->compressed, 3);
    write_uint_le(at + 8, block->uncompressed, 3);
    at[11] = block->method;
    at += TOC_BLOCK_ENTRY_SIZE;
  }

  at = toc_write(at, toc->methods.data, toc->methods.len);
  at = toc_write(at, index.data, index.len);
  at = toc_write(at, toc->metas.data, toc->metas.len);
  return str_make(out, size);
}

static bool
job_convert(skin_job_t *job, toc_index_t *ix, str_t utoc_out, str_t ucas_out, uint64_t container_id)
{
  if (!skin_oodle_init() || !job_patch_packages(job)) {
    return false;
  }

  uint8_t **changed = job_patch_chunks(job, container_id);
  if (!changed) {
    return false;
  }

  str_t cas = job_build_cas(job, changed);
  str_t toc = job_build_toc(job, ix, container_id);
  return file_write(cas, ucas_out) && file_write(toc, utoc_out);
}

static void
job_add_packages(skin_job_t *job, toc_index_t *ix)
{
  job->packages = ALLOCATOR_ALLOC_ARRAY_ZERO(job->alloc, skin_package_t, ix->list_count);
  for (int i = 0; i < ix->list_count; ++i) {
    str_t name  = index_package_name(job->alloc, ix->list[i].path);
    int   entry = ix->list[i].entry;
    bool  valid = entry >= 0 && (uint32_t)entry < job->toc.entry_count;
    if (str_is_empty(name) || !valid || toc_chunk_type(&job->toc, entry) != CHUNK_EXPORT_BUNDLE) {
      continue;
    }

    skin_package_t *pkg = &job->packages[job->package_count++];
    pkg->name           = name;
    pkg->entry          = entry;
    pkg->renamed        = str_has_prefix(name, SKIN_GAME_ROOT, STR_CMP_IGNORE_CASE);
    pkg->new_name       = pkg->renamed ? skin_renamed_path(job->alloc, job->token, name) : name;
    pkg->old_id         = skin_path_hash(name, false);
    pkg->new_id         = skin_path_hash(pkg->new_name, false);
  }
}

bool
skin_prepare(allocator_t alloc, str_t mod_id, str_t utoc_path, str_t cache_dir, skin_t *out)
{
  *out = (skin_t){0};

  bool   ok   = false;
  temp_t tmp  = temp_begin_conflict(alloc);
  str_t  base = path_trim_ext(path_base(utoc_path));
  str_t  stem = path_trim_ext(utoc_path);

  skin_job_t  job      = {.alloc = tmp.alloc, .token = skin_token(alloc, mod_id, base)};
  toc_index_t ix       = {0};
  str_t       toc_data = file_read_all(utoc_path, tmp.alloc);
  if (str_is_empty(toc_data) || !toc_parse(tmp.alloc, toc_data, &job.toc) || !index_parse(tmp.alloc, job.toc.index, &ix)) {
    LOG_WARN("skins: could not read '%.*s'", STR_ARG(utoc_path));
    goto done;
  }

  job_add_packages(&job, &ix);

  out->token    = job.token;
  out->packages = ALLOCATOR_ALLOC_ARRAY_ZERO(alloc, str_t, job.package_count);
  for (int i = 0; i < job.package_count; ++i) {
    if (job.packages[i].renamed) {
      out->packages[out->package_count++] = str_copy(alloc, job.packages[i].name);
    }
  }

  if (!dir_create_recursive(cache_dir)) {
    LOG_WARN("skins: could not create '%.*s'", STR_ARG(cache_dir));
    goto done;
  }

  str_t cache_stem = path_join(tmp.alloc, cache_dir, base);
  str_t utoc_out   = str_concat(tmp.alloc, cache_stem, STR_LIT(".utoc"));
  str_t ucas_out   = str_concat(tmp.alloc, cache_stem, STR_LIT(".ucas"));
  str_t pak_out    = str_concat(tmp.alloc, cache_stem, STR_LIT(".pak"));
  str_t stamp_path = str_concat(tmp.alloc, cache_stem, STR_LIT(".stamp"));
  str_t ucas_in    = str_concat(tmp.alloc, stem, STR_LIT(".ucas"));
  str_t pak_in     = str_concat(tmp.alloc, stem, STR_LIT(".pak"));

  uint64_t toc_hash  = city_hash64(toc_data.data, toc_data.len);
  uint64_t ucas_size = file_size(ucas_in);
  str_t    stamp     = str_fmt(tmp.alloc, "overdub skin %d %.*s %016llx %llu", SKIN_CACHE_VERSION, STR_ARG(job.token),
                               toc_hash, ucas_size);
  str_t    old_stamp = file_read_all(stamp_path, tmp.alloc);
  bool     fresh     = str_equal(stamp, old_stamp, 0) && file_exists(utoc_out) && file_exists(ucas_out);

  if (!fresh) {
    job.cas = file_read_all(ucas_in, tmp.alloc);
    if (str_is_empty(job.cas)) {
      LOG_WARN("skins: could not read '%.*s'", STR_ARG(ucas_in));
      goto done;
    }

    uint64_t container_id = skin_name_hash(str_fmt(tmp.alloc, "%.*s/%.*s", STR_ARG(job.token), STR_ARG(base)));
    file_delete(stamp_path);
    if (!job_convert(&job, &ix, utoc_out, ucas_out, container_id) || !file_write(stamp, stamp_path)) {
      LOG_WARN("skins: could not write the renamed copy of '%.*s'", STR_ARG(utoc_path));
      goto done;
    }
    LOG_INFO("skins: '%.*s' is mounted as /Game/%.*s/ (%d packages)", STR_ARG(base), STR_ARG(job.token), out->package_count);
  }

  bool has_pak = file_exists(pak_in);
  if (has_pak && !file_copy(pak_out, pak_in)) {
    LOG_WARN("skins: could not copy '%.*s'", STR_ARG(pak_in));
    goto done;
  }

  out->mount_path = str_copy(alloc, has_pak ? pak_out : utoc_out);
  ok              = true;

done:
  temp_end(tmp);
  return ok;
}

str_t
skin_rename(allocator_t alloc, const skin_t *skin, str_t path)
{
  str_t package = skin_package_of(path);
  for (int i = 0; i < skin->package_count; ++i) {
    if (str_equal(skin->packages[i], package, STR_CMP_IGNORE_CASE)) {
      return skin_renamed_path(alloc, skin->token, path);
    }
  }
  return STR_NULL;
}

typedef struct skin_materials_s {
  bool           tried;
  bool           ready;
  uobject_t     *library;
  ufunc_t       *create;
  uclass_t      *instance_class;
  fprop_t       *parent;
  fprop_array_t *texture_params;
  fprop_t       *param_info;
  fprop_t       *param_name;
  fprop_t       *param_value;
  ufunc_t       *set_texture;
} skin_materials_t;

static skin_materials_t g_skin_materials;

static fprop_t *
skin_struct_prop(fprop_t *owner, str_t name)
{
  if (!owner || unreal_fprop_get_kind(owner) != UNREAL_PROP_KIND_STRUCT) {
    return NULL;
  }
  return unreal_ustruct_find_prop((ustruct_t *)((fprop_struct_t *)owner)->script_struct, name);
}

static uobject_t *
skin_object_at(fprop_t *prop, void *container)
{
  return unreal_fprop_get_referenced_object(prop, unreal_fprop_value_in_container(prop, container, 0));
}

static bool
skin_materials_init(void)
{
  skin_materials_t *m = &g_skin_materials;
  if (m->tried) {
    return m->ready;
  }
  m->tried = true;

  uclass_t *library = unreal_uclass_find(STR_LIT("KismetMaterialLibrary"), false, true);
  uclass_t *dynamic = unreal_uclass_find(STR_LIT("MaterialInstanceDynamic"), false, true);
  m->instance_class = unreal_uclass_find(STR_LIT("MaterialInstance"), false, true);
  if (!library || !library->cdo || !dynamic || !m->instance_class) {
    LOG_WARN("skins: the material classes were not found, skin textures on game materials stay as they are");
    return false;
  }

  m->library        = library->cdo;
  m->create         = unreal_ustruct_find_func((ustruct_t *)library, STR_LIT("CreateDynamicMaterialInstance"));
  m->set_texture    = unreal_ustruct_find_func((ustruct_t *)dynamic, STR_LIT("SetTextureParameterValue"));
  m->parent         = unreal_ustruct_find_prop((ustruct_t *)m->instance_class, STR_LIT("Parent"));
  m->texture_params = (fprop_array_t *)unreal_ustruct_find_prop((ustruct_t *)m->instance_class,
                                                                STR_LIT("TextureParameterValues"));

  bool is_array = m->texture_params && unreal_fprop_get_kind(&m->texture_params->base) == UNREAL_PROP_KIND_ARRAY;
  if (is_array) {
    m->param_info  = skin_struct_prop(m->texture_params->inner, STR_LIT("ParameterInfo"));
    m->param_value = skin_struct_prop(m->texture_params->inner, STR_LIT("ParameterValue"));
    m->param_name  = skin_struct_prop(m->param_info, STR_LIT("Name"));
  }

  m->ready = m->create && m->set_texture && m->parent && m->param_info && m->param_value && m->param_name;
  if (!m->ready) {
    LOG_WARN("skins: the material classes have changed, skin textures on game materials stay as they are");
  }
  return m->ready;
}

static bool
skin_call_set_object(ufunc_t *func, void *params, str_t name, uobject_t *object)
{
  fprop_t *prop = unreal_ustruct_find_prop((ustruct_t *)func, name);
  if (!prop) {
    return false;
  }

  void *value = unreal_fprop_value_in_container(prop, params, 0);
  return unreal_fprop_set_object((fprop_obj_base_t *)prop, value, object);
}

static uobject_t *
skin_create_instance(uobject_t *parent, allocator_t scratch)
{
  skin_materials_t *m      = &g_skin_materials;
  void             *params = allocator_alloc_zero(scratch, m->create->params_size, 16);
  if (!skin_call_set_object(m->create, params, STR_LIT("Parent"), parent)) {
    return NULL;
  }

  unreal_process_event(m->library, m->create, params);
  fprop_t *ret = unreal_ustruct_find_prop((ustruct_t *)m->create, STR_LIT("ReturnValue"));
  return ret ? skin_object_at(ret, params) : NULL;
}

static bool
skin_set_texture(uobject_t *instance, fname_t name, uobject_t *texture, allocator_t scratch)
{
  skin_materials_t *m      = &g_skin_materials;
  void             *params = allocator_alloc_zero(scratch, m->set_texture->params_size, 16);
  fprop_t          *pname  = unreal_ustruct_find_prop((ustruct_t *)m->set_texture, STR_LIT("ParameterName"));
  if (!pname || !unreal_fprop_write_name(pname, unreal_fprop_value_in_container(pname, params, 0), name)) {
    return false;
  }

  if (!skin_call_set_object(m->set_texture, params, STR_LIT("Value"), texture)) {
    return false;
  }

  unreal_process_event(instance, m->set_texture, params);
  return true;
}

static uobject_t *
skin_texture(const skin_t *skins, int skin_count, uobject_t *texture, allocator_t scratch)
{
  str_t path = unreal_uobject_push_ue_path_name(texture, scratch);
  for (int i = 0; i < skin_count; ++i) {
    str_t renamed = skin_rename(scratch, &skins[i], path);
    if (!str_is_empty(renamed)) {
      return unreal_static_load_object(texture->cls, NULL, renamed, STR_NULL, 0, NULL, true, NULL);
    }
  }
  return NULL;
}

typedef struct skin_param_s {
  fname_t    name;
  uobject_t *texture;
} skin_param_t;

static fname_t
skin_param_name(void *value)
{
  skin_materials_t *m    = &g_skin_materials;
  void             *info = unreal_fprop_value_in_container(m->param_info, value, 0);
  fname_t           name = {0};
  unreal_fprop_read_name(m->param_name, unreal_fprop_value_in_container(m->param_name, info, 0), &name);
  return name;
}

static bool
skin_param_seen(const skin_param_t *found, int count, fname_t name)
{
  for (int i = 0; i < count; ++i) {
    if (unreal_fname_equal(found[i].name, name, false)) {
      return true;
    }
  }
  return false;
}

static uobject_t *
skin_fix_material(const skin_t *skins, int skin_count, uobject_t *material, allocator_t scratch)
{
  skin_materials_t *m        = &g_skin_materials;
  skin_param_t      found[64];
  int               count    = 0;
  bool              replaced = false;

  /* a parameter set nearer in the parent chain hides the same one further up */
  uobject_t *at = material;
  while (at && unreal_uobject_is_a(at, m->instance_class) && count < COUNTOF(found)) {
    void   *values = unreal_fprop_value_in_container(&m->texture_params->base, at, 0);
    int32_t num    = unreal_array_num(values, m->texture_params);
    for (int32_t i = 0; i < num && count < COUNTOF(found); ++i) {
      void   *value = unreal_array_get(values, m->texture_params, i);
      fname_t name  = skin_param_name(value);
      if (skin_param_seen(found, count, name)) {
        continue;
      }

      uobject_t *texture = skin_object_at(m->param_value, value);
      uobject_t *skin    = texture ? skin_texture(skins, skin_count, texture, scratch) : NULL;
      found[count++]     = (skin_param_t){name, skin};
      replaced           = replaced || skin;
    }
    at = skin_object_at(m->parent, at);
  }

  if (!replaced) {
    return NULL;
  }

  uobject_t *instance = skin_create_instance(material, scratch);
  if (!instance) {
    LOG_WARN("skins: could not create a material instance");
    return NULL;
  }

  for (int i = 0; i < count; ++i) {
    if (found[i].texture) {
      skin_set_texture(instance, found[i].name, found[i].texture, scratch);
    }
  }
  unreal_uobject_add_to_root(instance);
  return instance;
}

bool
skin_fix_materials(const skin_t *skins, int skin_count, uobject_t *mesh)
{
  if (skin_count == 0 || !mesh || !skin_materials_init()) {
    return false;
  }

  fprop_array_t *materials = (fprop_array_t *)unreal_ustruct_find_prop((ustruct_t *)mesh->cls, STR_LIT("Materials"));
  fprop_t       *slot_prop = materials ? skin_struct_prop(materials->inner, STR_LIT("MaterialInterface")) : NULL;
  if (!slot_prop) {
    return false;
  }

  bool    fixed = false;
  temp_t  tmp   = temp_begin();
  str_t   name  = unreal_uobject_push_ue_path_name(mesh, tmp.alloc);
  void   *slots = unreal_fprop_value_in_container(&materials->base, mesh, 0);
  int32_t num   = unreal_array_num(slots, materials);
  for (int32_t i = 0; i < num; ++i) {
    void      *slot     = unreal_array_get(slots, materials, i);
    void      *value    = unreal_fprop_value_in_container(slot_prop, slot, 0);
    uobject_t *material = unreal_fprop_get_referenced_object(slot_prop, value);
    uobject_t *instance = material ? skin_fix_material(skins, skin_count, material, tmp.alloc) : NULL;
    if (instance && unreal_fprop_set_object((fprop_obj_base_t *)slot_prop, value, instance)) {
      fixed = true;
      LOG_INFO("skins: material slot %d of '%.*s' uses the skin's textures", i, STR_ARG(name));
    }
  }
  temp_end(tmp);

  /* the costume tables hold the mesh by a soft reference; unloaded and loaded again, it would lose its new materials */
  if (fixed) {
    unreal_uobject_add_to_root(mesh);
  }
  return fixed;
}
