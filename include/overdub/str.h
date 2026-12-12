#ifndef OVERDUB_STR_H
#define OVERDUB_STR_H

#include "abi.h"

MOD_EXTERN_C_BEGIN

/* Public ABI */

/* UTF-8 string */
typedef struct str_s str_t;
struct str_s {
  uint8_t *data;
  uint64_t len;
};

/* UTF-16 string */
typedef struct str16_s str16_t;
struct str16_s {
  uint16_t *data;
  uint64_t  len;
};


/* Helpers */

#ifndef OVERDUB_NO_HELPERS

#include "types.h"
#include "allocator.h"

#define STR_CLIT(C) {.data = (uint8_t *)(ENSURE_STR_LIT(C)), .len = (sizeof(C) - 1)}
#ifdef __cplusplus
#  define STR_LIT(lit) str_t STR_CLIT(lit)
#  define STR_NULL     str_t{}
#else
#  define STR_LIT(C) (str_t) STR_CLIT(C)
#  define STR_NULL   (str_t){0}
#endif

#define STR_FMT    "%.*s"
#define STR_ARG(S) (int)(S).len, (S).data

#define STR_BOOL(V)  ((V) ? STR_LIT("true") : STR_LIT("false"))

typedef uint32_t str_cmp_flags_t;
enum {
  STR_CMP_IGNORE_CASE    = (1u << 0),
  STR_CMP_IGNORE_SLASHES = (1u << 1),
};

typedef struct str_node_s str_node_t;
struct str_node_s {
  struct str_node_s *next;
  str_t              str;
};

typedef struct str_list_s str_list_t;
struct str_list_s {
  str_node_t *first;
  str_node_t *last;
  uint64_t    count;
  uint64_t    total_bytes;
};

typedef struct str_array_s str_array_t;
struct str_array_s {
  uint64_t count;
  str_t   *items;
};

static inline bool
str_is_empty(str_t s)
{
  return (!s.data || s.len == 0);
}

static inline bool
str16_is_empty(str16_t s)
{
  return (!s.data || s.len == 0);
}

static inline uint8_t
ascii_is_space(uint8_t c)
{
  return c == ' ' || c == '\r' || c == '\t' || c == '\f' || c == '\v' || c == '\n';
}

static inline uint8_t
ascii_to_upper(uint8_t c)
{
  return (c >= 'a' && c <= 'z') ? ('A' + (c - 'a')) : c;
}

static inline uint8_t
ascii_to_lower(uint8_t c)
{
  return (c >= 'A' && c <= 'Z') ? ('a' + (c - 'A')) : c;
}

static inline uint8_t
ascii_is_num(uint8_t c)
{
  return c >= '0' && c <= '9';
}

static inline uint8_t
ascii_is_alpha_lower(uint8_t c)
{
  return c >= 'a' && c <= 'z';
}

static inline uint8_t
ascii_is_alpha_upper(uint8_t c)
{
  return c >= 'A' && c <= 'Z';
}

static inline uint8_t
ascii_is_alpha(uint8_t c)
{
  return ascii_is_alpha_lower(c) || ascii_is_alpha_upper(c);
}

static inline uint8_t
ascii_to_forward_slash(uint8_t c)
{
  return (c == '\\' ? '/' : c);
}

static inline uint16_t
utf16_ascii_to_lower(uint16_t c)
{
  return (c >= 'A' && c <= 'Z') ? (uint16_t)('a' + (c - 'A')) : c;
}

static inline uint16_t
utf16_ascii_to_upper(uint16_t c)
{
  return (c >= 'a' && c <= 'z') ? (uint16_t)(c - ('a' - 'A')) : c;
}

static inline uint8_t
nibble_to_hex(uint8_t d)
{
  char c = 0;

  if (d < 10) {
    c = d + '0';
  } else {
    c = d - 10 + 'A';
  }

  return c;
}

static inline int
hex_to_nibble(uint8_t c)
{
  if (c >= '0' && c <= '9') {
    return c - '0';
  } else if (c >= 'A' && c <= 'F') {
    return c - 'A' + 10;
  } else if (c >= 'a' && c <= 'f') {
    return c - 'a' + 10;
  }
  return -1;
}

static inline int
ascii_compare(uint8_t a, uint8_t b, str_cmp_flags_t flags)
{
  if (flags & STR_CMP_IGNORE_SLASHES) {
    a = ascii_to_forward_slash(a);
    b = ascii_to_forward_slash(b);
  }

  if (flags & STR_CMP_IGNORE_CASE) {
    a = ascii_to_lower(a);
    b = ascii_to_lower(b);
  }

  return (int)a - (int)b;
}

/* length calculation */
MOD_API uint64_t
str_calc_cstr_len(const char *cstr);
MOD_API uint64_t
str_calc_cstr_len_with_cap(const char *s, uint64_t cap);
MOD_API uint64_t
str_calc_wstr_len(const wchar_t *wstr);
MOD_API uint64_t
str_calc_wstr_len_with_cap(const wchar_t *s, uint64_t cap);

/* creation */
MOD_API str_t
str_make(void *data, uint64_t size);
MOD_API str_t
str_from_cstr(const char *cstr);
MOD_API str_t
str_from_cstr_with_cap(const char *cstr, uint64_t cap);
MOD_API str16_t
str16_make(uint16_t *data, uint64_t size);
MOD_API str16_t
str16_from_wstr(const wchar_t *wstr);
MOD_API str16_t
str16_from_wstr_with_cap(const wchar_t *wstr, uint64_t cap);
MOD_API str_t
str_slice(str_t str, uint64_t start_idx, uint64_t end_idx);

/* comparison/search */
MOD_API bool
str_has_prefix(str_t s, str_t prefix, str_cmp_flags_t flags);
MOD_API bool
str_has_suffix(str_t s, str_t suffix, str_cmp_flags_t flags);
MOD_API int
str_compare(str_t a, str_t b, str_cmp_flags_t flags);
MOD_API int
str_compare_natural(str_t a, str_t b, str_cmp_flags_t flags);
MOD_API bool
str_equal(str_t a, str_t b, str_cmp_flags_t flags);
MOD_API bool
str_equal_icase(str_t a, str_t b);
MOD_API bool
str_find(str_t s, str_t sub, str_cmp_flags_t flags, uint64_t *idx);
MOD_API bool
str_rfind(str_t s, str_t sub, str_cmp_flags_t flags, uint64_t *idx);
MOD_API bool
str_find_any(str_t s, str_t charset, str_cmp_flags_t flags, uint64_t *idx);
MOD_API bool
str_rfind_any(str_t s, str_t charset, str_cmp_flags_t flags, uint64_t *idx);
MOD_API bool
str_has_char(str_t s, char c, str_cmp_flags_t flags);

/* allocation */
MOD_API str_t
str_copy(allocator_t a, str_t str);
MOD_API uint64_t
str_write_vfmt(void *buf, uint64_t cap, const char *fmt, va_list args);
MOD_API uint64_t
str_write_fmt(void *buf, uint64_t cap, const char *fmt, ...) ATTR_FORMAT(3, 4);
MOD_API str_t
str_vfmt(allocator_t a, const char *fmt, va_list args);
MOD_API str_t
str_fmt(allocator_t a, const char *fmt, ...) ATTR_FORMAT(2, 3);
MOD_API str_t
str_fill_byte(allocator_t a, uint64_t size, uint8_t byte);
MOD_API str_t
str_concat(allocator_t a, str_t head, str_t tail);
MOD_API str_t
str_hex(allocator_t a, void *data, uint64_t size, str_t delim);
MOD_API str_t
str_alloc(allocator_t a, uint64_t len);
MOD_API str_t
str_resize(allocator_t a, str_t str, uint64_t new_len);
MOD_API void
str_free(allocator_t a, str_t str);
MOD_API bool
str_replace(allocator_t a, str_t *dst, str_t src);

/* string list/array */
MOD_API str_list_t
str_list_copy(allocator_t a, str_list_t src);
MOD_API void
str_list_push_node(str_list_t *list, str_node_t *n);
MOD_API void
str_list_push_node_front(str_list_t *list, str_node_t *n);
MOD_API void
str_list_push_str(allocator_t a, str_list_t *list, str_t str);
MOD_API void
str_list_push_str_copy(allocator_t a, str_list_t *list, str_t str);
MOD_API void
str_list_push_str_fmt(allocator_t a, str_list_t *list, const char *fmt, ...) ATTR_FORMAT(3, 4);
MOD_API void
str_list_push_str_front(allocator_t a, str_list_t *list, str_t str);
MOD_API void
str_list_push_str_fmt_front(allocator_t a, str_list_t *list, const char *fmt, ...) ATTR_FORMAT(3, 4);
MOD_API bool
str_list_contains(str_list_t list, str_t s, str_cmp_flags_t flags);
MOD_API void
str_list_concat_inplace(str_list_t *dst, str_list_t *src);
MOD_API str_list_t
str_split(allocator_t a, str_t str, uint64_t split_count, str_t *splits);
MOD_API str_list_t
str_split_lines(allocator_t a, str_t str);
MOD_API str_t
str_list_join(allocator_t a, str_list_t list, str_t pre, str_t sep, str_t post);
MOD_API str_t
str_list_join_lines(allocator_t a, str_list_t list);

MOD_API str_array_t
str_array_make(str_t *items, int count);
MOD_API str_array_t
str_array_copy(allocator_t a, str_array_t array);
MOD_API str_array_t
str_array_copy_from_list(allocator_t a, str_list_t list);
MOD_API str_array_t
str_array_from_list(allocator_t a, str_list_t list);
MOD_API bool
str_array_contains(str_array_t array, str_t s, str_cmp_flags_t flags);
MOD_API bool
str_array_find(str_array_t array, str_t s, str_cmp_flags_t flags, uint64_t *idx);

/* UTF-8 <-> UTF-16 conversions */
MOD_API str_t
str_from_str16(allocator_t a, str16_t in);
MOD_API str16_t
str16_from_str(allocator_t a, str_t in);

MOD_API uint64_t
str16_utf8_len(str16_t in);
MOD_API uint64_t
str16_write_utf8(uint8_t *buf, uint64_t max_len, str16_t in);

/* C-string conversion */
MOD_API char *
str_to_cstr(allocator_t a, str_t s);
MOD_API wchar_t *
str16_to_wstr(allocator_t a, str16_t s);

MOD_API uint64_t
str_write_cstr(str_t s, char *buf, uint64_t cap);
MOD_API uint64_t
str_write_data(str_t s, char *buf, uint64_t cap);

/* mutations */
MOD_API str_t
str_to_upper(allocator_t a, str_t str);
MOD_API str_t
str_to_lower(allocator_t a, str_t str);

/* trimming */
MOD_API str_t
str_trim_leading(str_t str, str_t charset, str_cmp_flags_t flags);
MOD_API str_t
str_trim_trailing(str_t str, str_t charset, str_cmp_flags_t flags);
MOD_API str_t
str_trim(str_t str, str_t charset, str_cmp_flags_t flags);
MOD_API str_t
str_trim_leading_space(str_t str);
MOD_API str_t
str_trim_trailing_space(str_t str);
MOD_API str_t
str_trim_space(str_t str);
MOD_API str_t
str_trim_prefix(str_t str, str_t prefix, str_cmp_flags_t flags);
MOD_API str_t
str_trim_suffix(str_t str, str_t suffix, str_cmp_flags_t flags);
MOD_API str_t
str_trim_everything_before(str_t str, str_t charset, str_cmp_flags_t flags);
MOD_API str_t
str_trim_everything_after(str_t str, str_t charset, str_cmp_flags_t flags);

/* parsing */
MOD_API bool
str_parse_s64(str_t str, int64_t *value);
MOD_API bool
str_parse_int(str_t str, int *value);
MOD_API bool
str_parse_u32(str_t str, uint32_t *value);
MOD_API bool
str_parse_u16(str_t str, uint16_t *value);
MOD_API bool
str_parse_u8(str_t str, uint8_t *value);
MOD_API bool
str_parse_float(str_t str, float *value);
MOD_API bool
str_parse_bool(str_t s, bool default_val);

#endif /* OVERDUB_NO_HELPERS */

MOD_EXTERN_C_END

#endif /* OVERDUB_STR_H */

